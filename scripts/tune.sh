#!/usr/bin/env bash
# scripts/tune.sh [build|test]: starts the gallery with tools beside it that change its values: a press chooses something, a drag at
# a name in the panel is seen at once, and when it is let go the value stands in apps/gallery/src. Undo by Command or Control
# and Z; F2 hides the tools. It is for the mouse: a finger works the gallery itself. build: only builds it, into apps/tune/target.
# test: drags on every page of the gallery and looks for each move in the next picture; it writes in a copy.
# Under "Add" there are components to drag into the page: packages/tune/pieces.
# It is built from a copy of the gallery's files with a mark on each tag, made here anew each time.
set -euo pipefail
cd "$(dirname "$0")/.."; source scripts/env.sh
mark() { (cd packages/tune && velt run tools/mark.velt -- "$1" "../../apps/tune/target/$2"); }
mark ../../apps/gallery/src pages
mark pieces pieces
cd apps/tune
case "${1:-}" in
  build) velt build --release --backend cranelift ;;
  test) velt test tests/moves.velt ;;
  *) velt run --release --backend cranelift ;;
esac
