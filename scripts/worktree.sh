#!/usr/bin/env bash
# scripts/worktree.sh <task>: a worktree ../branches/<task> on a branch of that name from here, ready to
# build: the graphics library is this checkout's (copied), dependencies are installed.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd); d=$(dirname "$root")/branches/$1
git -C "$root" worktree add -q "$d" -b "$1"
"$root/scripts/take-graphics.sh" "$d"
cd "$d"; source scripts/env.sh; velt install >/dev/null
echo "$d"
