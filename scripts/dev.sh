#!/usr/bin/env bash
# scripts/dev.sh check|test|build [package …]: runs velt's command for each package (all when none
# is named) at the same time, at most $JOBS (3) at once, each for at most
# $LIMIT (90) seconds, and prints what failed: the failed tests, then the end of the output ($LINES_SHOWN, 60).
# Exit 1 if any did.
set -uo pipefail
cd "$(dirname "$0")/.."; source scripts/env.sh
cmd=$1; shift
names=("$@")
if [ ${#names[@]} = 0 ]; then
  while read -r n; do names+=("$n"); done < <(sed -n 's/^  name: "\(.*\)",/\1/p' packages/*/package.velt apps/*/package.velt)
fi
out=$(mktemp -d); trap 'rm -rf "$out"' EXIT
export out cmd
printf '%s\n' "${names[@]}" | xargs -P "${JOBS:-3}" -I{} bash -c \
  's=$SECONDS; if scripts/limit.pl "${LIMIT:-90}" velt $cmd -p {} > "$out/{}" 2>&1; then echo "ok   $cmd {} $((SECONDS-s))s"; else echo "FAIL $cmd {} $((SECONDS-s))s"; touch "$out/failed"; fi'
if [ -e "$out/failed" ]; then
  for f in "$out"/*; do grep -qE 'error|FAIL|panic|limit:' "$f" 2>/dev/null && { echo "== ${f##*/}"; awk '/^FAILED/ { on = 1 } /^(ok|running|skipped|test result)/ { on = 0 } on' "$f" | cut -c1-300 | head -60; tail -n "${LINES_SHOWN:-60}" "$f"; }; done
  exit 1
fi
# What was left out, and why ("skipped (why) test"): it must not count as passed.
for f in "$out"/*; do
  result=$(grep "test result" "$f" | tail -1) || continue
  left=$(sed -n 's/^skipped[ :]*(\([^)]*\)).*/\1/p' "$f" | sort | uniq -c | sed 's/^ *\([0-9]*\) \(.*\)/; \1 LEFT OUT: \2/' | tr -d '\n')
  echo "${f##*/}: ${result#test result: }$left"
done
