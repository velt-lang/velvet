#!/usr/bin/env bash
# scripts/web/gpu-size.sh: what a page pays for velvet/gpu with one shader (packages/gpu/tests/page): its module, with gzip, and no more than MOST bytes of it.
# What an app doesn't use isn't in its page, but for what something that it does use might call: so one line can bring all that reads regular expressions.
set -euo pipefail
MOST=175000
here=$(cd "$(dirname "$0")/../.." && pwd)
source "$here/scripts/env.sh"
built=$here/target/gpu-size
cd "$here/packages/gpu"
velt build --release --host velvet/wasm tests/page/main.velt -o "$built"
size=$(gzip -9 -c "$built/program.wasm" | wc -c | tr -d ' ')
echo "a page with one shader: $size bytes with gzip, $MOST at most"
[ "$size" -le "$MOST" ]
