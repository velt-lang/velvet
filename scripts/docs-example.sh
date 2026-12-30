#!/usr/bin/env bash
# scripts/docs-example.sh [page]: the example that docs/epics/E8-3d.md begins with is the one that lamplight's tests compile and run
# (apps/game/tests/example.velt), letter by letter but for that file's comments. `page`: another one to look at.
set -euo pipefail
cd "$(dirname "$0")/.."
page=${1:-docs/epics/E8-3d.md} file=apps/game/tests/example.velt
first() { awk '/^```/ { if (on) exit; on = /^```tsx/; next } on' "$1" | tr -d '\r'; }
[ -n "$(first "$page")" ] || { echo "docs-example: no example in $page" >&2; exit 1; }
diff <(first "$page") <(grep -v '^//' "$file" | tr -d '\r')
