#!/usr/bin/env bash
# scripts/starts.sh <the built code editor>: it starts with nothing named, with one folder, with two, with a file, and finds what is meant.
# With VELVET_CODE_STARTS it says that where its window would come, and ends. The tests don't run a program's `main`: this does.
set -uo pipefail
program=$(cd "$(dirname "$1")" && pwd)/$(basename "$1")
cd "$(dirname "$0")/.."; source scripts/env.sh
export VELVET_CODE_STARTS=1 VELVET_SETTINGS=none
bad=0
starts() { # <the ends of the paths it is to say, with a space between> [what is named …]
  local want=$1 said code=0 i=0 line; shift
  said=$(scripts/limit.pl 60 "$program" "$@" 2>&1) || code=$?
  said=$(tr -d '\r' <<< "$said" | tr '\\' /)
  local ends=($want)
  while read -r line; do
    [[ $i -lt ${#ends[@]} && $line == *"${ends[$i]}" ]] || code="$code, and not as meant"
    i=$((i + 1))
  done <<< "$said"
  if [ "$code" = 0 ] && [ $i = ${#ends[@]} ]; then return; fi
  echo "started with '$*' (exit $code): $said"; bad=1
}
starts /apps/code/src
starts /apps apps
starts "/apps /packages" apps packages
starts /apps/code/src/main.velt apps/code/src/main.velt
exit $bad
