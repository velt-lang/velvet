#!/usr/bin/env bash
# scripts/no-editor-test.sh: what scripts/no-editor.sh lets through and what not, on sources and programs that are only made up. Then each
# of its checks is taken out in a copy, and this test must notice it.
set -uo pipefail
script=$(cd "$(dirname "$0")" && pwd)/no-editor.sh
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
mkdir -p "$work/scripts" "$work/tools" "$work/apps/one" "$work/packages/tune/src/live"
cd "$work" || exit 1
git init -q . || exit 1
echo 'import { joinEditor } from "./live/other";' > packages/tune/src/tune.velt
echo 'import { PORT } from "velvet-tune/live/messages";' > apps/one/main.velt
printf 'one\0this editor didn'\''t start the app\0two' > with
printf 'one\0two' > without
printf 'one\0two' > window.exe
: > empty
# A search that breaks down in the middle, as one does now and then.
printf '#!/bin/sh\nexit 2\n' > tools/grep; chmod 755 tools/grep
# is <exit code wanted> <a pattern of what it says> <what this is> <arguments …>, with $FIRST before the PATH
is() {
  local want=$1 says=$2 name=$3 out; shift 3
  out=$(PATH="${FIRST:-}$PATH" bash scripts/no-editor.sh "$@" 2>&1); local code=$?
  if [ $code = "$want" ] && command grep -qE "$says" <<< "$out"; then return 0; fi
  echo "FAIL $name: exit $code, wanted $want: $out"; return 1
}
all() {
  local bad=0
  is 0 '^$' "sources without it pass" || bad=1
  is 0 '^$' "programs without it pass" with without window || bad=1
  is 1 'without has the app' "nothing is told when the first doesn't show it" without without || bad=1
  is 1 'with lets an editor in' "a program with it is refused" with without with || bad=1
  is 1 "gone isn't there" "a program that isn't there is refused" with gone without || bad=1
  is 1 "empty isn't there" "an empty one is refused" with empty || bad=1
  FIRST="$work/tools:" is 1 "can't be searched" "a search that fails is no answer" with without || bad=1
  echo 'import { joinEditor } from "velvet-tune/live/app-end";' > apps/one/more.velt
  is 1 'apps/one/more.velt:1' "an app that imports it is told of" || bad=1
  rm apps/one/more.velt
  echo 'import { heldNumber } from "velvet-tune/live/hand";' > packages/tune/src/more.velt
  is 1 'tune/src/more.velt:1' "nothing but a live copy asks for a held number" || bad=1
  rm packages/tune/src/more.velt
  echo 'import { invitation } from "./live/app-end";' > packages/tune/src/more.velt
  is 1 'tune/src/more.velt:1' "so is tune's own runtime for all" || bad=1
  rm packages/tune/src/more.velt
  mv .git away
  is 1 "the sources can't be searched" "sources that can't be searched are no answer" || bad=1
  mv away .git
  return $bad
}
cp "$script" scripts/no-editor.sh
all || exit 1
echo "ok   what no-editor.sh lets through"
bad=0
# broken <what is taken out> <in its place>: the first that is there.
broken() {
  WAS=$1 NOW=$2 perl -0pe 's/\Q$ENV{WAS}\E/$ENV{NOW}/' "$script" > scripts/no-editor.sh
  if cmp -s "$script" scripts/no-editor.sh; then echo "FAIL there is no \"$1\" in no-editor.sh any more"; bad=1
  elif all > /dev/null; then echo "FAIL nobody notices \"$2\" in place of \"$1\""; bad=1
  else echo "ok   noticed: \"$2\" in place of \"$1\""; fi
}
broken 'elif [ $code != 1 ]; then echo "the sources' 'elif false; then echo "the sources'
broken "-- 'apps/*.velt'" "--"
broken "told \"and in its own package by\"" "true"
broken 'told "a number that the editor holds' 'true "'
broken '[ $code -le 1 ] ||' 'true ||'
broken 'elif [ $code != 1 ]; then bad=1; fi' 'fi'
broken '[ -s "$file" ]' '[ -f "$file" ]'
# (Git Bash on Windows finds window.exe as window by itself.)
[ -e window ] || broken '[ -f "$file" ] || file=$1.exe' ''
broken 'has "$1" || {' 'has "$1" || true || {'
broken 'echo "$program lets an editor in"; bad=1;' 'echo "$program lets an editor in";'
exit $bad
