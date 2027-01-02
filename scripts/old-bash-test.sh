#!/usr/bin/env bash
# scripts/old-bash-test.sh [file]: what old-bash.sh refuses in a script and what it lets be. `file`: another old-bash.sh to look at.
set -uo pipefail
cd "$(dirname "$0")/.."; check=$PWD/scripts/old-bash.sh
[ $# = 0 ] || check=$(cd "$(dirname "$1")" && pwd)/${1##*/}
work=$(mktemp -d) || exit 1; trap 'rm -rf "$work"' EXIT
bad=0
# <name> <the line it names, '' for nothing at all> <the script's text>
is() {
  printf '%s\n' "$3" > "$work/a.sh"
  "$check" "$work/a.sh" > "$work/out.log" 2>&1; local got=$?
  if { [ -z "$2" ] && [ $got = 0 ] && [ ! -s "$work/out.log" ]; } || { [ -n "$2" ] && [ $got = 1 ] && [ "$(wc -l < "$work/out.log")" -eq 2 ] && grep -qF "a.sh:$2:" "$work/out.log"; }; then echo "ok   $1"
  else echo "FAIL $1: exit $got"; cat "$work/out.log"; bad=1; fi
}
is "a name in capitals is refused" 2 $'v=$1\necho "${v^^}"'
is "its first letter alone too" 1 'echo "${1^}"'
is "a name in small letters" 1 'if [[ ${an,,} == claude ]]; then :; fi'
is "of an array's parts" 1 'echo "${names[@],,}"'
is "a table by names" 2 $'set -e\n  declare -A new'
is "with another letter before it" 1 'declare -gA new'
is "lines read into an array" 1 'mapfile -t lines < file'
is "by its other name" 1 'cat file | readarray lines'
is "a comma put in for spaces is let be" '' 'MODES=${modes// /,} run "${a[@]}" "${b:-x,y}"'
is "an array and a word that holds the name are let be" '' $'declare -a list\nmy_mapfile=1'
is "a comment may name them" '' $'# (No ${1^^}: a Mac has bash 3.2 alone.)\n  # declare -A'
exit $bad
