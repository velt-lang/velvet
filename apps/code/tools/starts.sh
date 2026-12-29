#!/usr/bin/env bash
# tools/starts.sh <the built code editor>: it starts with nothing named, with one folder, with two, with a file, finds what is meant and
# shows the file; and with nothing named again, what was open last. With --starts it says that where its window would come, and ends. The
# tests don't run a program's `main`: this does. It needs nothing but the program.
set -uo pipefail
program=$(cd "$(dirname "$1")" && pwd)/$(basename "$1")
top=$(mktemp -d "${TMPDIR:-/tmp}/velvet-code-starts.XXXXXX") && cd "$top" || exit 1
trap 'rm -rf "$top"' EXIT
mkdir -p one two/in; : > two/in/a.velt
bad=0
starts() { # <the ends of the lines it is to say, with a space between> [what is named …]
  local want=$1 said code=0 i=0 line; shift
  said=$(perl -e 'alarm 60; exec @ARGV or exit 127' "$program" "$@" --starts 2>&1) || code=$?
  said=$(tr -d '\r' <<< "$said" | tr '\\' /)
  local ends=($want)
  while read -r line; do
    [[ $i -lt ${#ends[@]} && $line == *"${ends[$i]}" ]] || code="$code, and not as meant"
    [[ $line == opened:* || $line == shown: || -e ${line#shown:} ]] || code="$code, and that isn't there"
    i=$((i + 1))
  done <<< "$said"
  if [ "$code" = 0 ] && [ $i = ${#ends[@]} ]; then return; fi
  echo "started with '$*' (exit $code): $said"; bad=1
}
export VELVET_SETTINGS=none
starts "opened:0 shown:"
starts "/one opened:1 shown:" one
# (Named as a whole: as its own system writes it, with a drive on Windows.)
starts "/one opened:1 shown:" "$(cd one && { pwd -W 2> /dev/null || pwd; })"
starts "/one /two opened:2 shown:" one two
starts "/two/in/a.velt opened:1 /two/in/a.velt" two/in/a.velt
# (In a folder of settings of this script's own: never the user's.)
export VELVET_SETTINGS=$top/settings
starts "opened:0 shown:"
starts "/one /two opened:2 shown:" one two
starts "/two/in/a.velt opened:1 /two/in/a.velt" two/in/a.velt
starts "/one /two opened:2 shown:"
exit $bad
