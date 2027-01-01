#!/usr/bin/env bash
# common/run/one-program.sh [app …]: every page in one program. All common apps are built into one server's program; each app that calls a server's
# function also into a program by itself, and into one that has every app but it. A page has to be written the same by the program of all as by
# itself, and as without each of those apps (common/run/one-program.mjs compares them).
# Without a name: the apps that import ./lines, where the server's functions are.
set -uo pipefail
cd "$(dirname "$0")/../.." || exit 1
source scripts/env.sh
target() { local v=${1^^}; [ -n "${!v:-}" ] && echo "${!v}" || sed -n "s/^$1 //p" common/targets.txt; }
read -r package server <<< "$(target server)"
root=$PWD
work=$PWD/target/common/one; mkdir -p "$work"
if [ $# -gt 0 ]; then names=("$@"); else mapfile -t names < <(grep -l 'from "./lines"' common/apps/*.tsx | sed 's|.*/||; s|\.tsx$||'); fi
# <folder's name> [the only apps it has] [the apps it hasn't]
program() {
  ONLY=${2:-} LEFT_OUT=${3:-} node common/run/gather.mjs "$package" "$server" "$work/$1" server/main.velt || return 1
  (cd "$work/$1" && "$root/scripts/limit.pl" "${LIMIT:-240}" velt build -o "$work/$1.program") > "$work/$1.txt" 2>&1 || { tail -n 20 "$work/$1.txt"; return 1; }
}
program all || exit 1
for name in "${names[@]}"; do program "only-$name" "$name" && program "without-$name" "" "$name" || exit 1; done
node common/run/one-program.mjs "$work" "${names[@]}"
