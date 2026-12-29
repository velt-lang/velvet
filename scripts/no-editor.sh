#!/usr/bin/env bash
# scripts/no-editor.sh [<program that has it> <program> …]: that no app which is given to people lets an editor change its values while
# it runs. That end of the connection (packages/tune/src/live/app-end.velt) belongs to the runtime for development alone. Without
# programs: that nobody else imports it. With them: also that a text which only it has is in the first, or else this tells nothing, and
# in none of the others. What can't be looked at counts as having it.
set -uo pipefail
cd "$(dirname "$0")/.."
bad=0
# told <what it says when something is found> <git grep's arguments …>
told() {
  local what=$1 found; shift
  found=$(git grep --untracked -nE "$@"); local code=$?
  if [ $code = 0 ]; then echo "$what"; echo "$found"; bad=1
  elif [ $code != 1 ]; then echo "the sources can't be searched: git grep ended with $code"; bad=1; fi
}
told "the app's end of live editing is imported by" 'live/app-end["'\'']' -- 'apps/*.velt' 'packages/*.velt' \
  ':!apps/tune/*' ':!packages/tune/src/*' ':!packages/tune/bench/*' ':!packages/tune/tests/*'
told "and in its own package by" '/app-end["'\'']' -- 'packages/tune/src/*.velt'
# What a number that somebody holds is asked for by comes into the copy of an app that is live, and into no app's own files.
told "a number that the editor holds is asked for by" 'live/hand["'\'']' -- 'apps/*.velt' 'packages/*.velt' \
  ':!packages/tune/src/live/*' ':!packages/tune/tests/*'
[ $# != 0 ] || exit $bad

mark="this editor didn't start the app"
# Whether program $1, on Windows with .exe behind it, has the text: 0 it has, 1 it hasn't, 2 nobody knows.
has() {
  local file=$1
  [ -f "$file" ] || file=$1.exe
  [ -s "$file" ] || { echo "$1 isn't there"; return 2; }
  LC_ALL=C grep -qaF "$mark" "$file"; local code=$?
  [ $code -le 1 ] || { echo "$file can't be searched: grep ended with $code"; return 2; }
  return $code
}
has "$1" || { echo "$1 has the app's end and doesn't show it: its text is another by now, so this tells nothing"; exit 1; }
shift
for program in "$@"; do
  has "$program"; code=$?
  if [ $code = 0 ]; then echo "$program lets an editor in"; bad=1; elif [ $code != 1 ]; then bad=1; fi
done
exit $bad
