#!/usr/bin/env bash
# scripts/web/router-page.sh [folder]: builds the small app of velvet/native/router's tests (packages/native-router/tests/page) for a browser, as
# `velt build --release --host velvet/wasm` does it, and makes a folder of it with what a server has to give (target/router-page). Its steps:
# node scripts/web/app-test.mjs target/router-page scripts/web/router-steps.mjs
set -euo pipefail
here=$(cd "$(dirname "$0")/../.." && pwd)
source "$here/scripts/env.sh"
out=${1:-$here/target/router-page}
built=$here/target/router-web
cd "$here/packages/native-router"
velt build --release --host velvet/wasm tests/page/main.velt -o "$built"
node "$here/scripts/web/page-folder.mjs" "$here/packages/native-router/tests/page" "$built" "$out"
echo "$out"
