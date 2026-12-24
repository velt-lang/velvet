#!/usr/bin/env bash
# packages/layout/cases/make.sh [from,to | grid,from,to]: lays out cases.html in a browser and keeps the boxes it gives in
# ../tests/cases.txt. With two numbers it prints those trees by chance instead (after "grid," those of grids and flexboxes), and keeps nothing.
# $BROWSER: a Chromium one. It runs without a window, in a profile of its own that is deleted after.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd); keep=$here/../tests/cases.txt
for b in "Google Chrome" "Microsoft Edge" "Chromium"; do
  [ -n "${BROWSER:-}" ] || { [ -x "/Applications/$b.app/Contents/MacOS/$b" ] && BROWSER="/Applications/$b.app/Contents/MacOS/$b"; }
done
[ -n "${BROWSER:-}" ] || { echo "cases: no Chromium browser; set BROWSER" >&2; exit 1; }
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
"$here/../../../scripts/limit.pl" "${LIMIT:-60}" "$BROWSER" --headless=new --user-data-dir="$tmp/profile" --no-first-run \
  --disable-gpu --dump-dom "file://$here/cases.html${1:+#$1}" > "$tmp/page" 2> "$tmp/log" || { tail -5 "$tmp/log" >&2; exit 1; }
sed -n '/<pre id="out">/,/<\/pre>/p' "$tmp/page" | sed 's/.*<pre id="out">//; s/<\/pre>.*//' | sed '/^$/d' > "$tmp/boxes"
grep -q "^#" "$tmp/boxes" || { echo "cases: the page gave no boxes" >&2; exit 1; }
if [ $# = 0 ]; then mv "$tmp/boxes" "$keep"; grep -c '^#' "$keep"; else cat "$tmp/boxes"; fi
