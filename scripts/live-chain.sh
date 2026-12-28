#!/usr/bin/env bash
# scripts/live-chain.sh <folder>: live values for once whole, from the command in the code editor to the end of the app, with the compiler
# that scripts/env.sh names: how long each step takes, and pictures of the editor and the app into that folder. No window is opened:
# both draw on the graphics card alone (apps/code/bench/chain.velt, apps/tune/tools/off-screen.velt). It is no test, and nothing runs it
# by itself: it builds the gallery twice. All of it happens in a copy of what is committed, which is gone at the end.
set -euo pipefail
out=$(mkdir -p "$1" && cd "$1" && pwd -P)
cd "$(dirname "$0")/.."; source scripts/env.sh; root=$VELVET_ROOT
tmp=${TMPDIR:-/tmp}; copy=$(cd "$(mktemp -d "${tmp%/}/live-chain.XXXXXX")" && pwd -P); trap 'rm -rf "$copy"' EXIT
# (Git Bash: its programs take C:/…, and others nothing else.)
if command -v cygpath > /dev/null; then copy=$(cygpath -m "$copy"); out=$(cygpath -m "$out"); fi
git archive HEAD | tar -C "$copy" -xf -; ln -s "$root/third_party" "$copy/third_party"
cp "$copy/apps/tune/tools/off-screen.velt" "$copy/apps/tune/src/live.velt"
rm -f "$out/app.txt" "$out/want"
(cd "$copy/apps/code" && "$root/scripts/limit.pl" 1200 velt build --release --backend cranelift bench/chain.velt -o "$copy/chain")
echo "$(git log -1 --format=%h), $(velt --version)"
LIVE_CHAIN=$out "$root/scripts/limit.pl" 2000 "$copy/chain" "$copy" "$out"
