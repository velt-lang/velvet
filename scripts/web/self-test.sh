#!/usr/bin/env bash
# Exercise the browser runner's success, failure, panic, deadline and missing-file paths.
set -u
here=$(cd "$(dirname "$0")/../.." && pwd)
runner="$here/scripts/web-test.sh"
root="$here/scripts/web/self-test"
run=0
failed=0

expect_success() {
  run=$((run + 1))
  started=$SECONDS
  "$runner" "$1" || { echo "self-test: expected success: $1" >&2; failed=1; }
  echo "self-test: $1 took $((SECONDS - started))s"
}

expect_failure() {
  run=$((run + 1))
  started=$SECONDS
  output=$("$runner" "$1" 2>&1) && { echo "$output"; echo "self-test: expected failure: $1" >&2; failed=1; return; }
  echo "$output"
  echo "self-test: $1 took $((SECONDS - started))s"
  case "$1" in
    *fail.velt) wanted="intentional check failure" ;;
    *panic.velt) wanted="panic: index out of bounds" ;;
    *no-end.velt) wanted="deadline waiting for Velt program" ;;
    *good.velt) wanted="no wasm" ;;
    *leaves-page.velt|*follows-link.velt) wanted="a test left the page" ;;
    *async-wrong.velt) wanted="async intentional failure" ;;
    *wrong.velt) wanted="Object.is equality" ;;
    *exit-zero.velt) wanted="no test result" ;;
  esac
  if ! grep -Fq "$wanted" <<<"$output"; then
    echo "self-test: $1 did not contain expected '$wanted'" >&2
    failed=1
  fi
}

expect_success "$root/good.velt"
# The compiler's own velt_web.mjs is taken, whatever lies elsewhere.
VELT_WEB_GLUE=$root/good.velt expect_success "$root/good.velt"
expect_failure "$root/fail.velt"
expect_failure "$root/panic.velt"
LIMIT=5 expect_failure "$root/no-end.velt"
# One that goes back out of the page, or on to another of the same place, is told at once, with what it had said before.
for leaves in leaves-page follows-link; do
  started=$SECONDS
  expect_failure "$root/$leaves.velt"
  if ! grep -Fq "said before it left" <<<"$output" || [ $((SECONDS - started)) -ge 30 ]; then echo "self-test: what was said before the page was left isn't told, or too late" >&2; failed=1; fi
done
# A browser that answers nothing holds nobody up, also when the page is to be left. (perl's alarm: macOS has no `timeout`.)
for leave in 0 1; do
  run=$((run + 1))
  output=$(VELVET_WEB_LEAVE=$leave perl -e 'alarm 60; exec @ARGV' node "$here/scripts/web/test.mjs" "$here/apps/web/page" "$root/silent-browser.mjs" 3 2>&1)
  status=$?
  if [ "$status" != 1 ] || ! grep -Fq "deadline waiting for the browser's answer" <<<"$output"; then
    echo "self-test: a silent browser gave $status: $output" >&2
    failed=1
  fi
done
# One that goes without an answer is told of at once, and nobody waits for it to the deadline.
run=$((run + 1)); started=$SECONDS
output=$(SILENT_BROWSER_GOES=1 perl -e 'alarm 60; exec @ARGV' node "$here/scripts/web/test.mjs" "$here/apps/web/page" "$root/silent-browser.mjs" 50 2>&1)
status=$?
if [ "$status" != 1 ] || ! grep -Fq "the browser has gone" <<<"$output" || [ $((SECONDS - started)) -ge 30 ]; then
  echo "self-test: a browser that went gave $status after $((SECONDS - started))s: $output" >&2
  failed=1
fi
VELVET_NO_WASM=1 expect_failure "$root/good.velt"
expect_failure "$root/wrong.velt"
expect_failure "$root/async-wrong.velt"
VELVET_TEST_RESULT=1 expect_failure "$root/exit-zero.velt"

fixture_output=$(WEB_PACKAGE_TEST_ROOT="$root/package" WEB_LEFT_OUT="$root/fixture-left-out.txt" "$here/scripts/web-package-test.sh" fixture 2>&1) && {
  echo "$fixture_output"
  echo "self-test: fixture classifier unexpectedly passed" >&2
  failed=1
} || {
  echo "$fixture_output"
  grep -Fq "listed left out but ran" <<<"$fixture_output" || { echo "self-test: listed case was not rejected" >&2; failed=1; }
  grep -Fq "no test result" <<<"$fixture_output" || { echo "self-test: unlisted compile error was not rejected" >&2; failed=1; }
}
run=$((run + 1))

echo "web self-test: $run cases"
exit "$failed"
