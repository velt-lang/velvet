#!/usr/bin/env bash
# scripts/web/castle-walk.sh [page | real | made | fingers | lost] …: makes the page of apps/castle and walks through it in Chromium: as somebody who looks and
# throws a ball, the fall itself, that nothing is made later on, with fingers, and with a graphics card that goes; without a name all five, and the fall a second
# time without the headers that threads need. $PAGE: a folder that is made already. Some fifteen minutes with a card in software.
set -euo pipefail
here=$(cd "$(dirname "$0")/../.." && pwd)
page=${PAGE:-}
if [ -z "$page" ]; then said=$("$here/scripts/web/castle-page.sh"); echo "$said"; page=${said##*$'\n'}; fi
walk() { LIMIT=${LIMIT:-300} node "$here/scripts/web/app-test.mjs" "$page" "$here/scripts/web/castle-$1-steps.mjs"; }
if [ $# -gt 0 ]; then for w in "$@"; do VELVET_WEB_THREADS=1 walk "$w"; done; exit; fi
for w in page real made fingers lost; do VELVET_WEB_THREADS=1 walk "$w"; done
VELVET_WEB_THREADS=0 walk real
