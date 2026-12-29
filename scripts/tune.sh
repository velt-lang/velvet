#!/usr/bin/env bash
# scripts/tune.sh [build|test]: starts the gallery with tools beside it that change its values: a press chooses something, a drag at
# a name in the panel is seen at once, and when it is let go the value stands in apps/gallery/src. Undo by Command or Control
# and Z; F2 hides the tools. It is for the mouse: a finger works the gallery itself. build: only builds it, into apps/tune/target.
# test: drags on every page of the gallery and looks for each move in the next picture, drops every piece into every page, adds every
# value to every tag that can have it, types each text half, empty and odd, and lets the compiler check what that wrote; it writes in a copy.
# Under "Add" there are components to drag into the page: packages/tune/pieces.
# It is built from a copy of the gallery's files with a mark on each tag, made here anew each time.
set -euo pipefail
cd "$(dirname "$0")/.."; source scripts/env.sh
mark() { (cd packages/tune && velt run tools/mark.velt -- "$1" "../../apps/tune/target/$2"); }
mark ../../apps/gallery/src pages
mark pieces pieces
# (What the code editor builds: src/live.velt. It makes this copy itself; here it is for the check of all types.)
mark ../../apps/gallery/src live
cd apps/tune
case "${1:-}" in
  build) velt build --release --backend cranelift ;;
  test)
    velt test tests/moves.velt
    velt test tests/drops.velt
    velt test tests/adds.velt
    velt test tests/texts.velt
    # It prints each unsafe place of the packages below: only what it says of a fault is wanted.
    velt check target/dropped/gallery.velt > target/dropped/check.txt 2>&1 || { grep -A3 error target/dropped/check.txt; exit 1; }
    velt check target/added/gallery.velt > target/added/check.txt 2>&1 || { grep -A3 error target/added/check.txt; exit 1; }
    echo "The compiler takes the gallery with all of the pieces in it, and with every value that can be added." ;;
  *) velt run --release --backend cranelift ;;
esac
