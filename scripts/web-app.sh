#!/usr/bin/env bash
# scripts/web-app.sh <an app's folder> [port]: builds the app for a browser, as `velt build --release --host velvet-web` does it, makes the folder
# target/velt/<app>-page of it, with all that a server has to give and nothing else, says how large it is, and serves it to this machine alone,
# until Control-C. VELVET_WEB_SERVE=0: builds only.
# (A page may use the graphics card only at https or on this machine's own address. The first build of an app takes minutes.)
set -euo pipefail
[ $# = 1 ] || [ $# = 2 ] || { echo "usage: scripts/web-app.sh <an app's folder> [port]" >&2; exit 2; }
here=$(cd "$(dirname "$0")/.." && pwd)
app=$(cd "$1" && pwd)
port=${2:-8080}
[ -f "$app/package.velt" ] || { echo "web-app: no package.velt in $app" >&2; exit 2; }
export VELT_TOOLCHAIN=${VELT_TOOLCHAIN:-velvet}
[ -e "$here/apps/package.local.velt" ] || source "$here/scripts/env.sh"
name=$(sed -n 's/^  name: "\(.*\)",.*/\1/p' "$app/package.velt")
host=${VELVET_WEB_HOST:-velvet-web}
built=$app/target/velt/$name-${host#velvet-} out=$app/target/velt/$name-page
cd "$app"
from=$SECONDS
velt build --release --host "$host" -o "$built"
node "$here/scripts/web/page-folder.mjs" "$app" "$built" "$out"
size() { wc -c < "$1" | tr -d ' '; }
echo "$name: $(size "$out/program.wasm") bytes, $(gzip -9 -c "$out/program.wasm" | wc -c | tr -d ' ') with gzip, built in $((SECONDS - from)) s"
echo "$out"
[ "${VELVET_WEB_SERVE:-1}" = 1 ] || exit 0
exec node "$here/scripts/web/serve.mjs" "$out" "$port"
