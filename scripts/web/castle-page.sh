#!/usr/bin/env bash
# scripts/web/castle-page.sh: the page of apps/castle, with both programs: the castle's own, and in the folder `fall` beside it castle-fall's, which lets the stones fall. Says
# the page's folder last. To look at it: node scripts/web/serve.mjs <that folder> 8080 --threads
# (scripts/web-app.sh apps/castle alone makes the page without the second one, which then says that it isn't there.)
set -euo pipefail
here=$(cd "$(dirname "$0")/../.." && pwd)
# (Once for both: each would else take the compiler that it finds, and they are to be of the same one.)
source "$here/scripts/env.sh"
said=$(VELVET_WEB_SERVE=0 "$here/scripts/web-app.sh" "$here/apps/castle")
echo "$said"
out=${said##*$'\n'}
app=$here/apps/castle-fall built=$here/apps/castle-fall/target/velt/castle-fall-web
cd "$app"
mkdir -p "$built"
# (velvet/wasm is for programs of one thread.)
velt build src/beside.velt --release --target wasm32-unknown-unknown --threads -o "$built/program.wasm"
mkdir -p "$out/fall"
cp "$built/program.wasm" "$built/velt_web.mjs" "$built/velt_threads.mjs" "$app/src/worker.mjs" "$app/src/host.mjs" "$app/src/fall.mjs" "$out/fall/"
echo "castle-fall: $(wc -c < "$out/fall/program.wasm" | tr -d ' ') bytes, $(gzip -9 -c "$out/fall/program.wasm" | wc -c | tr -d ' ') with gzip"
echo "$out"
