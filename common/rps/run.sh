#!/usr/bin/env bash
# common/rps/run.sh [rounds] [ms]: requests a second of a page as an app has it (common/bench/shop.tsx), behind HTTP on one and on three cores: the framework, the same page by
# hand in Velt, and React's renderToString on Node. First it is checked that all give the same page. $SERVERS, $WORKERS, $CONNECTIONS, $WHERE: see below.
# $SHARED=1: the products are `shared`, as several threads read them. Needs Linux with 4 cores that do nothing else, clang, Node, npm, git; and $VELVET_TOOLCHAIN as everywhere.
set -euo pipefail
cd "$(dirname "$0")/../.."; source scripts/env.sh
root=$PWD; to=${WHERE:-$root/target/common/rps${SHARED:+-shared}}; mkdir -p "$to"
cp common/bench/shop* common/rps/*.velt "$to/"
if [ -n "${SHARED:-}" ]; then node common/rps/shared.mjs "$to"; fi
# The HTTP server, of the same Velt.
commit=$(velt --version | sed -n 's/.*(\([0-9a-f]*\) .*/\1/p')
if [ "$(cat "$to/http-server.of" 2> /dev/null)" != "$commit" ]; then
  rm -rf "$to/velt"; git clone -q --filter=blob:none --no-checkout https://github.com/velt-lang/velt "$to/velt"
  (cd "$to/velt" && git sparse-checkout set packages/http-server && git checkout -q "$commit"); echo "$commit" > "$to/http-server.of"
fi
cat > "$to/package.velt" <<END
import type { Package } from "velt/package";

export const pkg: Package = {
  name: "rps",
  version: "0.0.1",
  entry: "server.velt",
  dependencies: {
    "velt/net/http/server": { path: "./velt/packages/http-server" },
    "velvet/core": { path: "../../../packages/core" },
    "velvet/router": { path: "../../../packages/router" },
    "velvet/web": { path: "../../../packages/web" },
    "velvet/web/router": { path: "../../../packages/web-router" },
    "velvet/web/ssr": { path: "../../../packages/web-ssr" },
  },
  jsx: { importSource: "velvet/web" },
};
END
(cd "$to" && velt install > /dev/null && velt build --release server.velt -o shop && velt build --release hand.velt -o hand)
scripts/quick.sh tools; tools=$root/target/common/node/node_modules
if [ ! -d "$to/../react/node_modules/react-dom" ]; then
  mkdir -p "$to/../react"; echo '{"private":true}' > "$to/../react/package.json"; (cd "$to/../react" && npm install --silent react@19 react-dom@19)
fi
NODE_PATH=$to/../react/node_modules "$tools/.bin/esbuild" common/rps/react.jsx --bundle --minify --platform=node --format=esm --jsx=automatic '--define:process.env.NODE_ENV="production"' \
  '--banner:js=import{createRequire}from"node:module";const require=createRequire(import.meta.url);' --log-level=warning --outfile="$to/react.mjs"
clang -O2 -pthread -o "$to/load" common/rps/load.c -lm
node common/rps/same.mjs "$to"
echo "velt $commit, velvet $(git rev-parse --short=9 HEAD), node $(node --version)"
python3 common/rps/rows.py "$to" "${1:-5}" "${2:-2000}" "${CONNECTIONS:-64}" 0,1,2 / "${SERVERS:-shop,hand,react}" "${WORKERS:-1,3}"
