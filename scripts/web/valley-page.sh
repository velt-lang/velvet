#!/usr/bin/env bash
# scripts/web/valley-page.sh [folder for pictures]: builds the valley for a browser, as it would be handed out, and has its round of disc golf played there
# by a mouse (valley-steps.mjs): the longest game among our pages, and the one that says whether a disc flies there as it does in a window. Minutes to
# build, and minutes to play on a card in software: no quick check. $BROWSER: which one.
set -euo pipefail
here=$(cd "$(dirname "$0")/../.." && pwd)
cd "$here"; source scripts/env.sh
built=$here/apps/valley/target/velt/valley
# (What an older build has left there would be refused.)
rm -rf "$built-web"
VELVET_WEB_SERVE=0 VELVET_COMPILER_MEMORY="${VELVET_COMPILER_MEMORY:-10}" scripts/limit.pl "${LIMIT_BUILD:-3000}" scripts/web-app.sh apps/valley
LIMIT=${LIMIT_PLAY:-240} scripts/limit.pl 1800 node scripts/web/app-test.mjs "$built-page" scripts/web/valley-steps.mjs ${1:+"$1"}
