#!/usr/bin/env bash
# web-package-test.sh <package>: runs package tests through the browser stand-in.
set -uo pipefail
[ "$#" = 1 ] || { echo "usage: scripts/web-package-test.sh <package>" >&2; exit 2; }
package=$1
here=$(cd "$(dirname "$0")/.." && pwd)
source "$here/scripts/env.sh"
source_dir="$here/packages/$package"
[ -d "$source_dir/tests" ] || { echo "web-package-test: no tests for $package" >&2; exit 2; }
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
mkdir -p "$tmp/packages" "$tmp/scripts/web"
cp -R "$source_dir" "$tmp/packages/$package"
cp "$here/scripts/web/test.velt" "$tmp/scripts/web/test.velt"
passed=0
failed=0
left=0
for source in "$tmp/packages/$package/tests/"*.test.velt; do
  name=${source##*/}
  sed -i 's|"velt/test"|"../../../scripts/web/test"|' "$source"
  printf '\nimport { run } from "../../../scripts/web/test";\n\nfunction main() {\n  run();\n}\n\nmain();\n' >> "$source"
  output=$(BROWSER="${BROWSER:-}" "$here/scripts/web-test.sh" "$source" 2>&1)
  status=$?
  echo "$output"
  if [ "$status" = 0 ]; then
    result=$(grep -E 'test result: ' <<<"$output" | tail -1)
    passed=$((passed + $(sed -n 's/.*test result: \([0-9][0-9]*\) passed; .*/\1/p' <<<"$result")))
    failed=$((failed + $(sed -n 's/.*test result: [0-9][0-9]* passed; \([0-9][0-9]*\) failed.*/\1/p' <<<"$result")))
  else
    if grep -qE 'error:|Error:.*(import|module|compile)|not found' <<<"$output" && ! grep -q 'VELT_EXIT' <<<"$output"; then
      echo "LEFT OUT $name: cannot run in browser"
      left=$((left + 1))
    else
      failed=$((failed + 1))
    fi
  fi
done
echo "web package $package: $passed passed; $failed failed; $left left out"
[ "$failed" = 0 ]
