#!/usr/bin/env bash
# web-package-test.sh <package>: runs package tests through the browser stand-in.
set -uo pipefail
[ "$#" = 1 ] || { echo "usage: scripts/web-package-test.sh <package>" >&2; exit 2; }
package=$1
here=$(cd "$(dirname "$0")/.." && pwd)
source "$here/scripts/env.sh"
source_dir="${WEB_PACKAGE_TEST_ROOT:-$here/packages}/$package"
[ -d "$source_dir/tests" ] || { echo "web-package-test: no tests for $package" >&2; exit 2; }
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
mkdir -p "$tmp/packages" "$tmp/scripts/web"
cp -R "$source_dir" "$tmp/packages/$package"
cp "$here/scripts/web/test.velt" "$tmp/scripts/web/test.velt"
passed=0
failed=0
left=0
left_file="${WEB_LEFT_OUT:-$here/scripts/web/left-out.txt}"
listed_reason() {
  awk -F'|' -v wanted="$1" '{ key = $1; sub(/^[[:space:]]+/, "", key); sub(/[[:space:]]+$/, "", key); if (key == wanted) { sub(/^[[:space:]]+/, "", $2); sub(/[[:space:]]+$/, "", $2); print $2; exit } }' "$left_file" 2>/dev/null
}
for source in "$tmp/packages/$package/tests/"*.test.velt; do
  name=${source##*/}
  listed=$(listed_reason "packages/$package/tests/$name")
  rewritten="$source.rewritten"
  sed 's|"velt/test"|"../../../scripts/web/test"|' "$source" > "$rewritten"
  mv "$rewritten" "$source"
  printf '\nimport { run } from "../../../scripts/web/test";\n\nasync function main() {\n  await run();\n}\n\nmain();\n' >> "$source"
  output=$(VELVET_TEST_RESULT=1 BROWSER="${BROWSER:-}" "$here/scripts/web-test.sh" "$source" 2>&1)
  status=$?
  echo "$output"
  if [ "$status" = 0 ]; then
    if [ -n "$listed" ]; then
      echo "FAIL $name: listed left out but ran"
      failed=$((failed + 1))
      continue
    fi
    result=$(grep -E 'test result: ' <<<"$output" | tail -1)
    if [ -z "$result" ]; then
      echo "FAIL $name: no test result"
      failed=$((failed + 1))
    else
      passed=$((passed + $(sed -n 's/.*test result: \([0-9][0-9]*\) passed; .*/\1/p' <<<"$result")))
      failed=$((failed + $(sed -n 's/.*test result: [0-9][0-9]* passed; \([0-9][0-9]*\) failed.*/\1/p' <<<"$result")))
    fi
  else
    if [ -n "$listed" ]; then
      echo "LEFT OUT $name: $listed"
      left=$((left + 1))
    else
      echo "FAIL $name: no test result"
      failed=$((failed + 1))
    fi
  fi
done
echo "web package $package: $passed passed; $failed failed; $left left out"
[ "$failed" = 0 ]
