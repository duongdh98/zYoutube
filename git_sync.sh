#!/usr/bin/env bash
# ============================================================
#  git_sync.sh - Sync all local branches with GitHub
#  (for Git Bash / Linux / macOS, same as git_sync.bat)
#
#    ./git_sync.sh          Pull branches with updates, push branches with new commits
#    ./git_sync.sh check    Show status only, no pull / push
#    Add "nopause" to exit without waiting for a key (Windows).
#
#  This script NEVER commits your changes, force-pushes or deletes files.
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
    # On Windows a double-clicked window closes by itself, so wait for a key
    case "$(uname -s)" in
        MINGW*|MSYS*|CYGWIN*)
            if [ -z "$nopause" ] && [ -t 0 ]; then
                read -r -n 1 -p "Press any key to close..." _
                echo
            fi
            ;;
    esac
    [ "$warn" -eq 0 ]
    exit $?
}

stop() {
    echo "[ERROR] $1"
    [ -n "$2" ] && echo "      $2"
    warn=1
    finish
}

push_branch() {   # $1 local branch, $2 GitHub branch, $3 commit count
    echo "[PUSH]    $1: $3 new commit(s)"
    if git push --quiet origin "refs/heads/$1:refs/heads/$2"; then
        pushed=$((pushed + 1))
    else
        echo "[ERROR]   $1: push failed, see the message above."
        warn=$((warn + 1))
    fi
}

pull_branch() {   # $1 local branch, $2 GitHub ref, $3 commit count
    echo "[PULL]    $1: $3 new commit(s)"
    if [ "$1" = "$cur" ]; then
        git merge --ff-only --quiet "$2"
    else
        git fetch --quiet . "$2:refs/heads/$1"
    fi
    if [ $? -eq 0 ]; then
        pulled=$((pulled + 1))
    else
        echo "[ERROR]   $1: pull failed, see the message above. Your files were not changed."
        warn=$((warn + 1))
    fi
}

sync_branch() {   # $1 local branch
    local br="$1" up rb counts behind ahead
    up="$(git for-each-ref --format='%(upstream)' "refs/heads/$br")"

    if [ -z "$up" ]; then
        echo "[SKIP]    $br: not on GitHub yet. To publish it: git push -u origin $br"
        warn=$((warn + 1))
        return
    fi
    rb="${up#refs/remotes/origin/}"
    if [ "$rb" = "$up" ]; then
        echo "[SKIP]    $br: does not track a branch on origin"
        warn=$((warn + 1))
        return
    fi
    if ! git show-ref --verify --quiet "$up"; then
        echo "[SKIP]    $br: its GitHub branch no longer exists"
        warn=$((warn + 1))
        return
    fi

    counts="$(git rev-list --left-right --count "$up...refs/heads/$br")"
    if [ -z "$counts" ]; then
        echo "[ERROR]   $br: could not be compared with GitHub"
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
        echo "[NEW]     $br: to pull: $behind, to push: $ahead"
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

    # Both sides have new commits: merge before pushing
    if [ "$br" != "$cur" ]; then
        echo "[REVIEW]  $br: both sides have new commits, a merge is needed."
        echo "          Run: git switch $br   then run this script again."
        warn=$((warn + 1))
        return
    fi
    if [ "$tracked" -gt 0 ]; then
        echo "[REVIEW]  $br: a merge is needed but you have uncommitted changes. Commit, then run again."
        warn=$((warn + 1))
        return
    fi
    echo "[MERGE]   $br: $behind new on GitHub, $ahead new locally"
    if ! git merge --no-edit --quiet "$up"; then
        git merge --abort >/dev/null 2>&1
        echo "[CONFLICT] $br: could not merge automatically, previous state restored. Merge it manually."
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

    cd "$(dirname "$0")" || stop "Could not open the script folder."
    command -v git >/dev/null 2>&1 || stop "git was not found in PATH."
    git rev-parse --is-inside-work-tree >/dev/null 2>&1 || stop "This folder is not a git repository: $PWD"

    # Stop if a merge / rebase is unfinished (even with an empty MERGE_HEAD)
    for f in MERGE_HEAD CHERRY_PICK_HEAD REVERT_HEAD rebase-merge rebase-apply; do
        if [ -e "$(git rev-parse --git-path "$f")" ]; then
            stop "An operation is still in progress: $f" "Finish or abort it first, for example: git merge --abort"
        fi
    done

    echo "Fetching from GitHub..."
    git fetch origin || stop "Could not fetch from GitHub. Nothing was changed."

    cur="$(git symbolic-ref --quiet --short HEAD)"
    dirty="$(git status --porcelain | wc -l | tr -d ' ')"
    tracked="$(git status --porcelain --untracked-files=no | wc -l | tr -d ' ')"

    echo
    [ -n "$check" ] && echo "*** CHECK ONLY: nothing will be pulled or pushed ***"
    echo "Current branch: $cur"
    echo "------------------------------------------------------------"
    for br in $(git for-each-ref --format='%(refname:lstrip=2)' refs/heads); do
        sync_branch "$br"
    done
    echo "------------------------------------------------------------"
    echo "Pulled: $pulled   Pushed: $pushed   Up to date: $same   Needs attention: $warn"

    if [ "$dirty" -gt 0 ]; then
        echo
        echo "[NOTE] Branch $cur has $dirty UNCOMMITTED changes, not pushed:"
        git status --short
        echo "To push them, commit first, then run this script again."
    fi
    finish
}

# Bash reads all functions before running, so a pull may safely overwrite this file.
main "$@"; exit $?
