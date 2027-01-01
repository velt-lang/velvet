#!/usr/bin/env bash
# common/run/one-program.sh [app …]: every page in one program. All common apps are built into one server's program; each app that calls a server's
# function also into a program by itself, and into one that has every app but it. A page has to be written the same by the program of all as by
# itself, and as without each of those apps (common/run/one-program.mjs compares them). Then the release build: see below.
# Without a name: the apps that import ./lines, where the server's functions are.
# No quick step: five debug builds and one release build, a minute on a cloud machine whose compiler has built the packages before, several the first time.
set -uo pipefail
cd "$(dirname "$0")/../.." || exit 1
source scripts/env.sh
target() { local v; v=$(printf %s "$1" | tr a-z A-Z); [ -n "${!v:-}" ] && echo "${!v}" || sed -n "s/^$1 //p" common/targets.txt; }
read -r package server <<< "$(target server)"
root=$PWD
work=$PWD/target/common/one; mkdir -p "$work"
if [ $# -gt 0 ]; then names=("$@"); else names=(); while read -r name; do names+=("$name"); done < <(grep -l 'from "./lines"' common/apps/*.tsx | sed 's|.*/||; s|\.tsx$||'); fi
# <folder's name> [the only apps it has] [the apps it hasn't]
program() {
  ONLY=${2:-} LEFT_OUT=${3:-} node common/run/gather.mjs "$package" "$server" "$work/$1" server/main.velt || return 1
  (cd "$work/$1" && "$root/scripts/limit.pl" "${LIMIT:-240}" velt build -o "$work/$1.program") > "$work/$1.txt" 2>&1 || { tail -n 20 "$work/$1.txt"; return 1; }
}
program all || exit 1
for name in "${names[@]}"; do program "only-$name" "$name" && program "without-$name" "" "$name" || exit 1; done
bad=0
node common/run/one-program.mjs "$work" "${names[@]}" || bad=1
# The program that measures a server (common/bench/server.velt), built for release as it is measured, with the app `send` in it though its list
# leaves that out: each of its pages has to be the one written by hand, the shop's too, whose products come by useData.
WITH=send node common/run/gather.mjs "$package" "$server" "$work/bench" bench/server.velt || exit 1
(cd "$work/bench" && "$root/scripts/limit.pl" "${LIMIT_RELEASE:-1200}" velt build --release -o "$work/bench.program") > "$work/bench.txt" 2>&1 || { tail -n 20 "$work/bench.txt"; exit 1; }
for page in list small deep shop; do
  said=$("$root/scripts/limit.pl" 60 "$work/bench.program" "$page" same 1 2>&1)
  if [ "$said" = same ]; then echo "ok   the page \"$page\" for release among all: as by hand"
  else bad=1; echo "FAILED the page \"$page\" for release among all isn't the one by hand:"; cut -c1-400 <<< "$said" | sed 's/^/     /'; fi
done
exit $bad
