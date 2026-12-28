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
    *wrong.velt) wanted="Object.is equality" ;;
  esac
  if ! grep -Fq "$wanted" <<<"$output"; then
    echo "self-test: $1 did not contain expected '$wanted'" >&2
    failed=1
  fi
}

expect_success "$root/good.velt"
expect_failure "$root/fail.velt"
expect_failure "$root/panic.velt"
LIMIT=5 expect_failure "$root/no-end.velt"
VELVET_NO_WASM=1 expect_failure "$root/good.velt"
expect_failure "$root/wrong.velt"

echo "web self-test: $run cases"
exit "$failed"
