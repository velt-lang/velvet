#!/usr/bin/env bash
# scripts/web/build-page-test.sh: what build-page.sh takes away before it builds, with a made-up velt that only says what it was asked and what it found.
set -uo pipefail
cd "$(dirname "$0")/../.."
work=$(mktemp -d) || exit 1; trap 'rm -rf "$work"' EXIT
bad=0
mkdir "$work/bin" "$work/page" "$work/page/program.cgu7.o.d"
printf '#!/bin/sh\necho "$*"\nls "%s"\n' "$work/page" > "$work/bin/velt"; chmod +x "$work/bin/velt"
for name in program.cgu1.o program.cgu36.o program.cgu.o program.cgu1x.o program.cgu2.o.txt mine.cgu1.o program.o index.html; do : > "$work/page/$name"; done
said=$(PATH="$work/bin:$PATH" scripts/web/build-page.sh "$work/page" src/main.velt) || { echo "FAIL it ended with $?"; bad=1; }
want="build --release --host velvet/wasm src/main.velt -o $work/page
index.html mine.cgu1.o program.cgu.o program.cgu1x.o program.cgu2.o.txt program.cgu7.o.d program.o"
[ "$(head -n 1 <<< "$said")
$(tail -n +2 <<< "$said" | LC_ALL=C sort | tr '\n' ' ' | sed 's/ $//')" = "$want" ] || { echo "FAIL it says"; echo "$said"; bad=1; }
said=$(PATH="$work/bin:$PATH" scripts/web/build-page.sh "$work/new" 2>&1 | head -n 1)
[ "$said" = "build --release --host velvet/wasm -o $work/new" ] || { echo "FAIL into a folder that isn't there: $said"; bad=1; }
[ $bad != 0 ] || echo "ok   only a build's own parts go"
exit $bad
