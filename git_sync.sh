#!/usr/bin/env bash
# ============================================================
#  git_sync.sh - Dong bo tat ca nhanh local voi GitHub
#  (ban cho Git Bash / Linux / macOS, giong git_sync.bat)
#
#    ./git_sync.sh          Pull nhanh co ban moi, push nhanh co commit moi
#    ./git_sync.sh check    Chi xem trang thai, khong pull / push
#    Them "nopause" de khong dung lai cho bam phim (Windows).
#
#  Script KHONG tu commit, KHONG push --force, KHONG xoa file.
# ============================================================

check=""
nopause=""
cur=""
tracked=0
pulled=0
pushed=0
same=0
warn=0

finish() {
    echo
    # Tren Windows cua so se tu dong khi nhap dup, nen dung lai cho xem
    case "$(uname -s)" in
        MINGW*|MSYS*|CYGWIN*)
            if [ -z "$nopause" ] && [ -t 0 ]; then
                read -r -n 1 -p "Bam phim bat ky de dong..." _
                echo
            fi
            ;;
    esac
    [ "$warn" -eq 0 ]
    exit $?
}

stop() {
    echo "[LOI] $1"
    [ -n "$2" ] && echo "      $2"
    warn=1
    finish
}

push_branch() {   # $1 nhanh local, $2 nhanh tren GitHub, $3 so commit
    echo "[PUSH]    $1: $3 commit moi"
    if git push --quiet origin "refs/heads/$1:refs/heads/$2"; then
        pushed=$((pushed + 1))
    else
        echo "[LOI]     $1: push that bai, xem thong bao o tren."
        warn=$((warn + 1))
    fi
}

pull_branch() {   # $1 nhanh local, $2 ref tren GitHub, $3 so commit
    echo "[PULL]    $1: $3 commit moi"
    if [ "$1" = "$cur" ]; then
        git merge --ff-only --quiet "$2"
    else
        git fetch --quiet . "$2:refs/heads/$1"
    fi
    if [ $? -eq 0 ]; then
        pulled=$((pulled + 1))
    else
        echo "[LOI]     $1: khong pull duoc, xem thong bao o tren. File cua ban khong bi thay doi."
        warn=$((warn + 1))
    fi
}

sync_branch() {   # $1 nhanh local
    local br="$1" up rb counts behind ahead
    up="$(git for-each-ref --format='%(upstream)' "refs/heads/$br")"

    if [ -z "$up" ]; then
        echo "[BO QUA]  $br: chua co tren GitHub. Dua len: git push -u origin $br"
        warn=$((warn + 1))
        return
    fi
    rb="${up#refs/remotes/origin/}"
    if [ "$rb" = "$up" ]; then
        echo "[BO QUA]  $br: khong theo doi nhanh nao cua origin"
        warn=$((warn + 1))
        return
    fi
    if ! git show-ref --verify --quiet "$up"; then
        echo "[BO QUA]  $br: nhanh tren GitHub khong con ton tai"
        warn=$((warn + 1))
        return
    fi

    counts="$(git rev-list --left-right --count "$up...refs/heads/$br")"
    if [ -z "$counts" ]; then
        echo "[LOI]     $br: khong so sanh duoc voi GitHub"
        warn=$((warn + 1))
        return
    fi
    read -r behind ahead <<< "$counts"

    if [ "$behind" -eq 0 ] && [ "$ahead" -eq 0 ]; then
        echo "[OK]      $br"
        same=$((same + 1))
        return
    fi
    if [ -n "$check" ]; then
        echo "[CO MOI]  $br: can pull $behind commit, can push $ahead commit"
        return
    fi
    if [ "$behind" -eq 0 ]; then
        push_branch "$br" "$rb" "$ahead"
        return
    fi
    if [ "$ahead" -eq 0 ]; then
        pull_branch "$br" "$up" "$behind"
        return
    fi

    # Ca hai ben deu co commit moi: phai merge truoc khi push
    if [ "$br" != "$cur" ]; then
        echo "[CAN XEM] $br: ca hai ben deu co commit moi, can merge."
        echo "          Chay: git switch $br   roi chay lai file nay."
        warn=$((warn + 1))
        return
    fi
    if [ "$tracked" -gt 0 ]; then
        echo "[CAN XEM] $br: can merge nhung con thay doi chua commit. Hay commit roi chay lai."
        warn=$((warn + 1))
        return
    fi
    echo "[MERGE]   $br: GitHub co $behind commit moi, local co $ahead commit moi"
    if ! git merge --no-edit --quiet "$up"; then
        git merge --abort >/dev/null 2>&1
        echo "[CONFLICT] $br: khong tu merge duoc, da tra ve trang thai cu. Can merge bang tay."
        warn=$((warn + 1))
        return
    fi
    pulled=$((pulled + 1))
    push_branch "$br" "$rb" "$ahead"
}

main() {
    local arg f br dirty
    for arg in "$@"; do
        case "$arg" in
            check) check=1 ;;
            nopause) nopause=1 ;;
        esac
    done

    cd "$(dirname "$0")" || stop "Khong mo duoc thu muc chua script."
    command -v git >/dev/null 2>&1 || stop "Khong tim thay git trong PATH."
    git rev-parse --is-inside-work-tree >/dev/null 2>&1 || stop "Thu muc nay khong phai repo git: $PWD"

    # Dung lai neu dang merge / rebase do dang (ke ca MERGE_HEAD rong)
    for f in MERGE_HEAD CHERRY_PICK_HEAD REVERT_HEAD rebase-merge rebase-apply; do
        if [ -e "$(git rev-parse --git-path "$f")" ]; then
            stop "Repo dang do dang: $f" "Hay hoan tat hoac huy thao tac do, vi du: git merge --abort"
        fi
    done

    echo "Dang lay thong tin moi tu GitHub..."
    git fetch origin || stop "Khong ket noi duoc GitHub. Chua thay doi gi."

    cur="$(git symbolic-ref --quiet --short HEAD)"
    dirty="$(git status --porcelain | wc -l | tr -d ' ')"
    tracked="$(git status --porcelain --untracked-files=no | wc -l | tr -d ' ')"

    echo
    [ -n "$check" ] && echo "*** CHE DO CHI XEM: khong pull, khong push ***"
    echo "Nhanh dang mo: $cur"
    echo "------------------------------------------------------------"
    for br in $(git for-each-ref --format='%(refname:lstrip=2)' refs/heads); do
        sync_branch "$br"
    done
    echo "------------------------------------------------------------"
    echo "Da pull: $pulled   Da push: $pushed   Khong doi: $same   Can xem lai: $warn"

    if [ "$dirty" -gt 0 ]; then
        echo
        echo "[CHU Y] Nhanh $cur co $dirty muc CHUA COMMIT nen chua duoc push:"
        git status --short
        echo "Muon push thi commit truoc, roi chay lai file nay."
    fi
    finish
}

# Bash doc het cac ham truoc khi chay, nen pull co ghi de file nay cung khong sao.
main "$@"; exit $?
