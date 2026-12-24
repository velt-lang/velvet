#!/usr/bin/env bash
# scripts/tune.sh [build]: starts the gallery with tools beside it that change its values: a press chooses something, a drag at
# a name in the panel is seen at once, and when it is let go the value stands in apps/gallery/src. Undo by Command or Control
# and Z; F2 hides the tools. build: only builds it, into apps/tune/target.
# It is built from a copy of the gallery's files with a mark on each tag, made here anew each time.
set -euo pipefail
cd "$(dirname "$0")/.."; source scripts/env.sh
(cd packages/tune && velt run tools/mark.velt -- ../../apps/gallery/src ../../apps/tune/target/pages)
cd apps/tune
if [ "${1:-}" = build ]; then velt build --release --backend cranelift; else velt run --release --backend cranelift; fi
