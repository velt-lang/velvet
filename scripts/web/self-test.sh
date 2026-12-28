#!/usr/bin/env bash
# Exercise the browser runner's success, failure, panic, deadline and missing-file paths.
set -u
here=$(cd "$(dirname "$0")/.." && pwd)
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
  "$runner" "$1" && { echo "self-test: expected failure: $1" >&2; failed=1; }
}

expect_success "$root/good.velt"
expect_failure "$root/fail.velt"
expect_failure "$root/panic.velt"
LIMIT=5 expect_failure "$root/no-end.velt"
expect_failure "$root/missing.velt"

echo "web self-test: $run cases"
exit "$failed"
