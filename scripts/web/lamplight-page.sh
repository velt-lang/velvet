#!/usr/bin/env bash
# scripts/web/lamplight-page.sh [folder for pictures]: builds Lamplight for a browser, as it would be handed out, and has it played there by fingers
# (lamplight-steps.mjs) and at a desk (lamplight-desk-steps.mjs). The one game among our pages: a program without a field for text, with sound, a level out of its files, and its own controls for a
# touch screen. The build takes minutes, so this is no quick check: scripts/check.sh --full has it, with WEB=1. $BROWSER: which one.
set -euo pipefail
here=$(cd "$(dirname "$0")/../.." && pwd)
cd "$here"; source scripts/env.sh
built=$here/apps/game/target/velt/lamplight
# (What an older build has left there would be refused.)
rm -rf "$built-web"
VELVET_WEB_SERVE=0 VELVET_COMPILER_MEMORY="${VELVET_COMPILER_MEMORY:-8}" scripts/limit.pl "${LIMIT_BUILD:-3000}" scripts/web-app.sh apps/game
LIMIT=${LIMIT_PLAY:-60} scripts/limit.pl 400 node scripts/web/app-test.mjs "$built-page" scripts/web/lamplight-steps.mjs ${1:+"$1"}
LIMIT=${LIMIT_PLAY:-60} scripts/limit.pl 400 node scripts/web/app-test.mjs "$built-page" scripts/web/lamplight-desk-steps.mjs ${1:+"$1"}
