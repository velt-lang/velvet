#!/usr/bin/env bash
# scripts/surfaces.sh: runs only the tests that draw into a window's surface. The others leave them out where
# the system shows no window (a service's session on Windows, Linux without a display); so run this once where
# somebody is logged on. It opens one small window for a second or two, without a sound. Exit 1 if a test failed,
# was left out, or wasn't there. One may be left out: Linux can't tell how long a surface waits for a frame.
# gpu's need an X server on Linux, so with Wayland alone only hello's window is tried, and this ends with 1.
set -uo pipefail
cd "$(dirname "$0")/.."; source scripts/env.sh
unset VELVET_GPU # without a GPU they pass, and prove little
log=$(mktemp); trap 'rm -f "$log"' EXIT
bad=0; untold=0
waits="tests/loss.test.velt --filter never wait for a frame"
# wanted <how many> <package's folder> <velt test's arguments>
wanted() {
  local n=$1 dir=$2; shift 2
  (cd "$dir" && ../../scripts/limit.pl "${LIMIT:-300}" velt test "$@") > "$log" 2>&1 || bad=1
  # (Without its lists of what each program uses.)
  grep -v '^running' "$log" | grep . | cut -c1-200
  local passed; passed=$(grep -c '^ok ' "$log")
  if grep -qx 'skipped (nothing here can tell) never wait for a frame for ever' "$log" && [ "$*" = "$waits" ]; then
    untold=1 n=0
  fi
  [ "$passed" = "$n" ] || { echo "FAIL $dir $*: $passed of $n passed"; bad=1; }
}
wanted 11 packages/gpu tests/frames.test.velt
wanted 6 packages/gpu tests/loss.test.velt --filter 'surfaces > '
wanted 1 packages/gpu tests/loss.test.velt --filter 'never wait for a frame'
wanted 1 packages/gpu tests/loss.test.velt --filter 'show what is behind them'
wanted 1 apps/hello tests/hello.test.velt
if [ $bad = 0 ]; then
  [ $untold = 0 ] && echo "ok   all 20 tests that draw into a window's surface" ||
    echo "ok   19 tests that draw into a window's surface; 1 can't be told here: never wait for a frame for ever"
fi
exit $bad
