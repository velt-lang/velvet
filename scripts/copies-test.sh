#!/usr/bin/env bash
# scripts/copies-test.sh [file]: what copies.sh promises: it deletes nothing but what its own run made, and a break
# begins in a copy that is as the repo, whatever happened in it before. `file`: another copies.sh to look at.
set -uo pipefail
cd "$(dirname "$0")/.."; source "${1:-scripts/copies.sh}"
work; made=$WORK; bad=0
is() { if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1: \"$2\", not \"$3\""; bad=1; fi; }
refused() {
  if remove "$2" 2> /dev/null; then echo "FAIL $1: not refused"; bad=1; else echo "ok   $1"; fi
}
# A repo of three files.
ROOT=$made/repo; export ROOT JOBS=1
mkdir -p "$ROOT/packages/a/src" "$ROOT/third_party"
for f in one two three; do echo "$f" > "$ROOT/packages/a/src/$f"; done
one=packages/a/src/one

WORK=$made/not-its-own; mkdir -p "$WORK/there"
refused "a folder isn't deleted when the run's own has another name" "$WORK/there"
WORK=
refused "nor when there is none" "/there"
is "and it is still there" "$(ls "$made/not-its-own")" there
WORK=$made
refused "no path at all is refused" ""
refused "and one beside the run's folder" "$made-other"
refused "and one that leads out of it" "$made/../there"
refused "and the folder that it is in" "${made%/*}"

copy=$(take); echo broken > "$copy/repo/$one"; give "$copy" "$one"
touch "$copy/same"
copy=$(take); is "a break is gone from its copy" "$(cat "$copy/repo/$one")" one
is "which is used again" "$([ -e "$copy/same" ] && echo yes)" yes
echo written > "$copy/repo/packages/a/src/two"; give "$copy" "$one"
copy=$(take); is "what a test wrote over is as before" "$(cat "$copy/repo/packages/a/src/two")" two
echo more > "$copy/repo/packages/a/src/four"; give "$copy" "$one"
copy=$(take); is "what it added is gone" "$(ls "$copy/repo/packages/a/src" | tr '\n' ' ')" "one three two "
mkdir -p "$copy/repo/packages/a/target/velt/test/debug"
touch "$copy/repo/packages/a/target/velt/test/debug/all_test_1" "$copy/repo/packages/a/target/kept"; give "$copy" "$one"
copy=$(take); is "of what was built only the tests' programs go" "$(ls "$copy/repo/packages/a/target" "$copy/repo/packages/a/target/velt/test/debug" | grep -c 'kept\|_test_')" 1
give "$copy" "$one"
remove "$made"; is "the run's own folder goes at its end" "$([ -e "$made" ] && echo there)" ""
exit $bad
