@echo off
rem ============================================================
rem  git_sync.bat - Sync all local branches with GitHub
rem
rem    git_sync.bat          Pull branches with updates, push branches with new commits
rem    git_sync.bat check    Show status only, no pull / push
rem    Add "nopause" to exit without waiting for a key.
rem
rem  This script NEVER commits your changes, force-pushes or deletes files.
rem ============================================================
setlocal EnableExtensions DisableDelayedExpansion

rem --- Run from a copy in TEMP, because a pull may overwrite this file ---
if not "%~1"=="__run" (
    copy /y "%~f0" "%TEMP%\git_sync_run.bat" >nul
    if errorlevel 1 (
        echo [ERROR] Could not create a copy in the TEMP folder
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
    echo [ERROR] git was not found in PATH.
    set "WARN=1"
    goto :finish
)
git rev-parse --is-inside-work-tree >nul 2>nul
if errorlevel 1 (
    echo [ERROR] This folder is not a git repository: %CD%
    set "WARN=1"
    goto :finish
)

rem --- Stop if a merge / rebase is unfinished (even with an empty MERGE_HEAD) ---
set "BUSY="
for %%F in (MERGE_HEAD CHERRY_PICK_HEAD REVERT_HEAD rebase-merge rebase-apply) do call :check_busy %%F
if defined BUSY (
    echo [ERROR] An operation is still in progress: %BUSY%
    echo       Finish or abort it first, for example: git merge --abort
    set "WARN=1"
    goto :finish
)

echo Fetching from GitHub...
git fetch origin
if errorlevel 1 (
    echo [ERROR] Could not fetch from GitHub. Nothing was changed.
    set "WARN=1"
    goto :finish
)

set "CUR="
for /f "delims=" %%B in ('git branch --show-current') do set "CUR=%%B"
for /f "delims=" %%L in ('git status --porcelain') do set /a DIRTY+=1
for /f "delims=" %%L in ('git status --porcelain --untracked-files^=no') do set /a TRACKED+=1

echo.
if defined CHECK echo *** CHECK ONLY: nothing will be pulled or pushed ***
echo Current branch: %CUR%
echo ------------------------------------------------------------
for /f "delims=" %%B in ('git for-each-ref "--format=%%(refname:lstrip=2)" refs/heads') do call :sync "%%B"
echo ------------------------------------------------------------
echo Pulled: %PULLED%   Pushed: %PUSHED%   Up to date: %SAME%   Needs attention: %WARN%

if %DIRTY% GTR 0 (
    echo.
    echo [NOTE] Branch %CUR% has %DIRTY% UNCOMMITTED changes, not pushed:
    git status --short
    echo To push them, commit first, then run this script again.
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
    echo [SKIP]    %BR%: not on GitHub yet. To publish it: git push -u origin %BR%
    set /a WARN+=1
    exit /b 0
)
set "RB=%UP:refs/remotes/origin/=%"
if "%RB%"=="%UP%" (
    echo [SKIP]    %BR%: does not track a branch on origin
    set /a WARN+=1
    exit /b 0
)
git show-ref --verify --quiet "%UP%"
if errorlevel 1 (
    echo [SKIP]    %BR%: its GitHub branch no longer exists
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
    echo [ERROR]   %BR%: could not be compared with GitHub
    set /a WARN+=1
    exit /b 0
)

if "%BEHIND%/%AHEAD%"=="0/0" (
    echo [OK]      %BR%
    set /a SAME+=1
    exit /b 0
)
if defined CHECK (
    echo [NEW]     %BR%: to pull: %BEHIND%, to push: %AHEAD%
    exit /b 0
)
if "%BEHIND%"=="0" goto :push
if "%AHEAD%"=="0" goto :pull
goto :diverged


:pull
echo [PULL]    %BR%: %BEHIND% new commit(s)
if "%BR%"=="%CUR%" (
    git merge --ff-only --quiet "%UP%"
) else (
    git fetch --quiet . "%UP%:refs/heads/%BR%"
)
if errorlevel 1 (
    echo [ERROR]   %BR%: pull failed, see the message above. Your files were not changed.
    set /a WARN+=1
    exit /b 0
)
set /a PULLED+=1
exit /b 0


:push
echo [PUSH]    %BR%: %AHEAD% new commit(s)
git push --quiet origin "refs/heads/%BR%:refs/heads/%RB%"
if errorlevel 1 (
    echo [ERROR]   %BR%: push failed, see the message above.
    set /a WARN+=1
    exit /b 0
)
set /a PUSHED+=1
exit /b 0


rem --- Both sides have new commits: merge before pushing ---
:diverged
if not "%BR%"=="%CUR%" (
    echo [REVIEW]  %BR%: both sides have new commits, a merge is needed.
    echo           Run: git switch %BR%   then run this script again.
    set /a WARN+=1
    exit /b 0
)
if %TRACKED% GTR 0 (
    echo [REVIEW]  %BR%: a merge is needed but you have uncommitted changes. Commit, then run again.
    set /a WARN+=1
    exit /b 0
)
echo [MERGE]   %BR%: %BEHIND% new on GitHub, %AHEAD% new locally
git merge --no-edit --quiet "%UP%"
if errorlevel 1 (
    git merge --abort >nul 2>nul
    echo [CONFLICT] %BR%: could not merge automatically, previous state restored. Merge it manually.
    set /a WARN+=1
    exit /b 0
)
set /a PULLED+=1
goto :push
