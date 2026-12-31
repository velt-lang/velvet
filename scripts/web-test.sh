#!/usr/bin/env bash
# scripts/web-test.sh <file.velt>: builds one Velt file and runs it in headless Chromium. VELVET_WEB_MODE: messages, or worker, for its program (runner.mjs).
set -euo pipefail
[ "$#" = 1 ] || { echo "usage: scripts/web-test.sh <file.velt>" >&2; exit 2; }
file=$1
[ -f "$file" ] || { echo "web-test: no such file: $file" >&2; exit 2; }
case "$file" in *.velt) ;; *) echo "web-test: expected a .velt file" >&2; exit 2 ;; esac
here=$(cd "$(dirname "$0")/.." && pwd)
source "$here/scripts/env.sh"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
if [ "${VELVET_WEB_MODE:-}" = worker ]; then
  velt build --release --threads --target wasm32-unknown-unknown-threads "$file" -o "$tmp/program.wasm"
else
  velt build --release --target wasm32-unknown-unknown "$file" -o "$tmp/program.wasm"
fi
if [ "${VELVET_NO_WASM:-0}" = 1 ]; then rm "$tmp/program.wasm"; fi
# (Never another than the compiler's own: they belong together, and a test with one of another version says nothing.)
[ -f "$tmp/velt_web.mjs" ] || { echo "web-test: the compiler wrote no velt_web.mjs beside the module" >&2; exit 2; }
cp "$here/apps/web/page/index.html" "$tmp/index.html"
cp "$here/apps/web/page/runner.mjs" "$tmp/runner.mjs"
cp "$here/packages/platform/src/web/"*.mjs "$here/packages/text/src/web/"*.mjs "$here/packages/core/src/web/"*.mjs \
  "$here/packages/files/src/web/"*.mjs "$here/packages/media/src/web/"*.mjs "$here/packages/sound/src/web/"*.mjs "$tmp/"
# ($VELVET_WEB_ASSETS: the folder of an app, whose files the page has.)
[ -z "${VELVET_WEB_ASSETS:-}" ] || node "$here/scripts/web/page-folder.mjs" "$VELVET_WEB_ASSETS" - "$tmp"
if [ "${VELVET_WEB_GPU:-0}" = 1 ]; then
  cp "${VELVET_WEB_GPU_FILE:-$here/packages/gpu/src/web/gpu.mjs}" "$tmp/gpu.mjs"
fi
node "$here/scripts/web/test.mjs" "$tmp" "${BROWSER:-}" "${LIMIT:-60}"
