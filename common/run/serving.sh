#!/usr/bin/env bash
# common/run/serving.sh: builds common/server/serving.velt, a server that listens and asks itself over HTTP, and runs it on one worker and on four.
set -uo pipefail
cd "$(dirname "$0")/../.." || exit 1
source scripts/env.sh
# (No ${1^^}: a Mac has bash 3.2 alone.)
target() { local v; v=$(printf %s "$1" | tr a-z A-Z); [ -n "${!v:-}" ] && echo "${!v}" || sed -n "s/^$1 //p" common/targets.txt; }
read -r package server <<< "$(target server)"
work=$PWD/target/common/serving; mkdir -p "$work"
node common/run/gather.mjs "$package" "$server" "$work" server/serving.velt || exit 1
root=$PWD
(cd "$work" && "$root/scripts/limit.pl" "${LIMIT:-240}" velt build -o "$work.program") || exit 1
bad=0
for workers in 1 4; do
  echo "on $workers:"
  VELT_THREADS=$workers scripts/limit.pl 60 "$work.program" | sed 's/^/  /'
  [ "${PIPESTATUS[0]}" = 0 ] || bad=1
done
exit $bad
