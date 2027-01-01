#!/usr/bin/env bash
# scripts/shelf-window-walk.sh: builds apps/shelf's server and a walk through apps/shelf-window, and runs the one over the other (shelf-window-walk.mjs). The window
# is never shown, so it takes no screen; it takes a graphics adapter, for which one in software (lavapipe) will do.
set -uo pipefail
cd "$(dirname "$0")/.." || exit 1
source scripts/env.sh
root=$PWD; mkdir -p target/common
(cd apps/shelf && "$root/scripts/limit.pl" "${LIMIT:-400}" velt build -o "$root/target/common/shelf.program") &
server=$!
(cd apps/shelf-window && "$root/scripts/limit.pl" "${LIMIT:-900}" velt build tools/walk.velt -o "$root/target/common/shelf-window-walk.program"); walk=$?
wait "$server" && [ "$walk" = 0 ] || exit 1
scripts/limit.pl 180 node scripts/shelf-window-walk.mjs "$root/target/common/shelf.program" "$root/target/common/shelf-window-walk.program"
