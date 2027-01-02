#!/usr/bin/env bash
# scripts/docs-example-test.sh: docs-example.sh lets the page be as it is, and notices another example and none.
set -uo pipefail
cd "$(dirname "$0")/.."; work=$(mktemp -d) || exit 1; trap 'rm -rf "$work"' EXIT
page=docs/epics/E8-3d.md bad=0
is() { if scripts/docs-example.sh "$work/page.md" > "$work/said" 2>&1; then got=0; else got=1; fi
  if [ $got = "$2" ]; then echo "ok   $1"; else echo "FAIL $1"; cat "$work/said"; bad=1; fi; }
cp "$page" "$work/page.md"; is "the page as it is" 0
sed 's/clip="wave"/clip="nod"/' "$page" > "$work/page.md"; is "another word in the example is noticed" 1
grep -v '^```' "$page" > "$work/page.md"; is "a page without an example is noticed" 1
exit $bad
