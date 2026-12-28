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
  "$runner" "$1" || { echo "self-test: expected success: $1" >&2; failed=1; }
}

expect_failure() {
  run=$((run + 1))
  output=$("$runner" "$1" 2>&1) && { echo "$output"; echo "self-test: expected failure: $1" >&2; failed=1; return; }
  echo "$output"
  case "$1" in
    *fail.velt) grep -Fq "intentional check failure" <<<"$output" || failed=1 ;;
    *panic.velt) grep -Fq "intentional panic" <<<"$output" || failed=1 ;;
    *no-end.velt) grep -Fq "deadline waiting for Velt program" <<<"$output" || failed=1 ;;
    *no-wasm.velt) grep -Fq "no wasm" <<<"$output" || failed=1 ;;
  esac
}

expect_success "$root/good.velt"
expect_failure "$root/fail.velt"
expect_failure "$root/panic.velt"
LIMIT=5 expect_failure "$root/no-end.velt"
VELVET_NO_WASM=1 expect_failure "$root/good.velt"

echo "web self-test: $run cases"
exit "$failed"
