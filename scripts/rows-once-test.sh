#!/usr/bin/env bash
# scripts/rows-once-test.sh [file]: what rows-once.pl refuses, lets be and takes out, in a small repository of its own.
# `file`: another rows-once.pl to look at.
set -uo pipefail
cd "$(dirname "$0")/.."; check=$PWD/scripts/rows-once.pl
[ $# = 0 ] || check=$(cd "$(dirname "$1")" && pwd)/${1##*/}
work=$(mktemp -d) || exit 1; trap 'rm -rf "$work"' EXIT
cd "$work" && mkdir -p packages/kit/target common scripts/web || exit 1
bad=0
# <name> <the line it names, '' for nothing at all> <file> <its text>
is() {
  printf '%s\n' "$4" > "$3"
  perl "$check" . > out.log 2>&1; local got=$?
  if { [ -z "$2" ] && [ $got = 0 ] && [ ! -s out.log ]; } || { [ -n "$2" ] && [ $got = 1 ] && [ "$(wc -l < out.log)" -eq 1 ] && grep -qF "$3:$2: " out.log; }; then echo "ok   $1"
  else echo "FAIL $1: exit $got"; cat out.log; bad=1; fi
  rm "$3"
}
is "a row that stands twice is refused" 4 packages/kit/mutations.txt $'# a\na | b | c\n\na | b | c'
is "one with a blank at its end" 2 packages/kit/mutations.txt $'a | b |\na | b | '
is "in the common apps' breaks" 2 common/breaks.txt $'a | b | c\na | b | c'
is "in a list with a longer name" 2 scripts/web/gpu-mutations.txt $'a | b | c\na | b | c'
is "the same text made into something else is let be" '' packages/kit/mutations.txt $'a | b | c\na | b | d'
is "the same break for another test is let be" '' packages/kit/mutations.txt $'a | b | c | t\na | b | c | u'
is "comments and empty lines are let be" '' packages/kit/mutations.txt $'# a\n\n# a\n\na | b | c'
is "what was built is let be" '' packages/kit/target/mutations.txt $'a | b | c\na | b | c'
printf '# a\na | b | c\n\nd | e |\na | b | c\n# a\n' > common/breaks.txt
perl "$check" --mend . > out.log 2>&1
if [ "$(cat common/breaks.txt)" = $'# a\na | b | c\n\nd | e |\n# a' ] && [ ! -s out.log ]; then echo "ok   --mend takes the later one out, and nothing else"; else echo "FAIL --mend"; cat out.log common/breaks.txt; bad=1; fi
exit $bad
