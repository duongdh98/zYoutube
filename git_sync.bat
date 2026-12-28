@echo off
rem ============================================================
rem  git_sync.bat - Dong bo tat ca nhanh local voi GitHub
rem
rem    git_sync.bat          Pull nhanh co ban moi, push nhanh co commit moi
rem    git_sync.bat check    Chi xem trang thai, khong pull / push
rem    Them "nopause" de khong dung lai cho bam phim.
rem
rem  Script KHONG tu commit, KHONG push --force, KHONG xoa file.
rem ============================================================
setlocal EnableExtensions DisableDelayedExpansion

rem --- Chay tu ban sao trong TEMP, vi pull co the ghi de chinh file nay ---
if not "%~1"=="__run" (
    copy /y "%~f0" "%TEMP%\git_sync_run.bat" >nul
    if errorlevel 1 (
        echo [LOI] Khong tao duoc ban sao trong thu muc TEMP
        pause
        exit /b 1
    )
    "%TEMP%\git_sync_run.bat" __run "%~dp0." %*
)
cd /d "%~2"
if errorlevel 1 exit /b 1

set "CHECK="
set "NOPAUSE="
for %%A in (%*) do (
    if /i "%%~A"=="check" set "CHECK=1"
    if /i "%%~A"=="nopause" set "NOPAUSE=1"
)
set /a PULLED=0, PUSHED=0, SAME=0, WARN=0, DIRTY=0, TRACKED=0

where git >nul 2>nul
if errorlevel 1 (
    echo [LOI] Khong tim thay git trong PATH.
    set "WARN=1"
    goto :finish
)
git rev-parse --is-inside-work-tree >nul 2>nul
if errorlevel 1 (
    echo [LOI] Thu muc nay khong phai repo git: %CD%
    set "WARN=1"
    goto :finish
)

rem --- Dung lai neu dang merge / rebase do dang (ke ca MERGE_HEAD rong) ---
set "BUSY="
for %%F in (MERGE_HEAD CHERRY_PICK_HEAD REVERT_HEAD rebase-merge rebase-apply) do call :check_busy %%F
if defined BUSY (
    echo [LOI] Repo dang do dang: %BUSY%
    echo       Hay hoan tat hoac huy thao tac do, vi du: git merge --abort
    set "WARN=1"
    goto :finish
)

echo Dang lay thong tin moi tu GitHub...
git fetch origin
if errorlevel 1 (
    echo [LOI] Khong ket noi duoc GitHub. Chua thay doi gi.
    set "WARN=1"
    goto :finish
)

set "CUR="
for /f "delims=" %%B in ('git branch --show-current') do set "CUR=%%B"
for /f "delims=" %%L in ('git status --porcelain') do set /a DIRTY+=1
for /f "delims=" %%L in ('git status --porcelain --untracked-files^=no') do set /a TRACKED+=1

echo.
if defined CHECK echo *** CHE DO CHI XEM: khong pull, khong push ***
echo Nhanh dang mo: %CUR%
echo ------------------------------------------------------------
for /f "delims=" %%B in ('git for-each-ref "--format=%%(refname:lstrip=2)" refs/heads') do call :sync "%%B"
echo ------------------------------------------------------------
echo Da pull: %PULLED%   Da push: %PUSHED%   Khong doi: %SAME%   Can xem lai: %WARN%

if %DIRTY% GTR 0 (
    echo.
    echo [CHU Y] Nhanh %CUR% co %DIRTY% muc CHUA COMMIT nen chua duoc push:
    git status --short
    echo Muon push thi commit truoc, roi chay lai file nay.
)

:finish
echo.
if not defined NOPAUSE pause
if %WARN% GTR 0 exit /b 1
exit /b 0


rem ============================================================
:check_busy
for /f "delims=" %%P in ('git rev-parse --git-path %1') do if exist "%%P" set "BUSY=%1"
exit /b 0


rem ============================================================
:sync
set "BR=%~1"
set "UP="
for /f "delims=" %%U in ('git for-each-ref "--format=%%(upstream)" "refs/heads/%BR%"') do set "UP=%%U"

if not defined UP (
    echo [BO QUA]  %BR%: chua co tren GitHub. Dua len: git push -u origin %BR%
    set /a WARN+=1
    exit /b 0
)
set "RB=%UP:refs/remotes/origin/=%"
if "%RB%"=="%UP%" (
    echo [BO QUA]  %BR%: khong theo doi nhanh nao cua origin
    set /a WARN+=1
    exit /b 0
)
git show-ref --verify --quiet "%UP%"
if errorlevel 1 (
    echo [BO QUA]  %BR%: nhanh tren GitHub khong con ton tai
    set /a WARN+=1
    exit /b 0
)

set "BEHIND="
set "AHEAD="
for /f "tokens=1,2" %%X in ('git rev-list --left-right --count "%UP%...refs/heads/%BR%"') do (
    set "BEHIND=%%X"
    set "AHEAD=%%Y"
)
if not defined AHEAD (
    echo [LOI]     %BR%: khong so sanh duoc voi GitHub
    set /a WARN+=1
    exit /b 0
)

if "%BEHIND%/%AHEAD%"=="0/0" (
    echo [OK]      %BR%
    set /a SAME+=1
    exit /b 0
)
if defined CHECK (
    echo [CO MOI]  %BR%: can pull %BEHIND% commit, can push %AHEAD% commit
    exit /b 0
)
if "%BEHIND%"=="0" goto :push
if "%AHEAD%"=="0" goto :pull
goto :diverged


:pull
echo [PULL]    %BR%: %BEHIND% commit moi
if "%BR%"=="%CUR%" (
    git merge --ff-only --quiet "%UP%"
) else (
    git fetch --quiet . "%UP%:refs/heads/%BR%"
)
if errorlevel 1 (
    echo [LOI]     %BR%: khong pull duoc, xem thong bao o tren. File cua ban khong bi thay doi.
    set /a WARN+=1
    exit /b 0
)
set /a PULLED+=1
exit /b 0


:push
echo [PUSH]    %BR%: %AHEAD% commit moi
git push --quiet origin "refs/heads/%BR%:refs/heads/%RB%"
if errorlevel 1 (
    echo [LOI]     %BR%: push that bai, xem thong bao o tren.
    set /a WARN+=1
    exit /b 0
)
set /a PUSHED+=1
exit /b 0


rem --- Ca hai ben deu co commit moi: phai merge truoc khi push ---
:diverged
if not "%BR%"=="%CUR%" (
    echo [CAN XEM] %BR%: ca hai ben deu co commit moi, can merge.
    echo           Chay: git switch %BR%   roi chay lai file nay.
    set /a WARN+=1
    exit /b 0
)
if %TRACKED% GTR 0 (
    echo [CAN XEM] %BR%: can merge nhung con thay doi chua commit. Hay commit roi chay lai.
    set /a WARN+=1
    exit /b 0
)
echo [MERGE]   %BR%: GitHub co %BEHIND% commit moi, local co %AHEAD% commit moi
git merge --no-edit --quiet "%UP%"
if errorlevel 1 (
    git merge --abort >nul 2>nul
    echo [CONFLICT] %BR%: khong tu merge duoc, da tra ve trang thai cu. Can merge bang tay.
    set /a WARN+=1
    exit /b 0
)
set /a PULLED+=1
goto :push
