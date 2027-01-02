#!/usr/bin/env bash
# castle-light: tools/page.sh: the page with the castle that falls by itself: both programs, castle-fall's in the folder `fall` of the page's. Says the page's
# folder last. (scripts/web-app.sh apps/castle-light alone makes the page without it: there only
# the address with `#laid` has stones that fall.)
set -euo pipefail
here=$(cd "$(dirname "$0")/../../.." && pwd)
said=$(VELVET_WEB_SERVE=0 "$here/scripts/web-app.sh" "$here/apps/castle-light")
echo "$said"
out=${said##*$'\n'}
app=$here/apps/castle-fall built=$here/apps/castle-fall/target/velt/castle-fall-web
cd "$app"
mkdir -p "$built"
# (velvet/wasm is for programs of one thread.)
velt build --release --target wasm32-unknown-unknown --threads -o "$built/program.wasm"
mkdir -p "$out/fall"
cp "$built/program.wasm" "$built/velt_web.mjs" "$built/velt_threads.mjs" "$app/src/worker.mjs" "$app/src/host.mjs" "$app/src/fall.mjs" "$out/fall/"
echo "castle-fall: $(wc -c < "$out/fall/program.wasm" | tr -d ' ') bytes, $(gzip -9 -c "$out/fall/program.wasm" | wc -c | tr -d ' ') with gzip"
echo "$out"
