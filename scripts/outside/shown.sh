#!/usr/bin/env bash
# scripts/outside/shown.sh <program> <folder>: starts the program on this screen, whose picture Xvfb keeps in the folder (-fbdir), and waits until a
# window with something in it is there. Ends the program then, and with 1 when it ended by itself or nothing was seen in $READY (60) seconds.
set -uo pipefail
"$1" & program=$!
trap 'kill "$program" 2> /dev/null; wait "$program" 2> /dev/null' EXIT
until=$((SECONDS + ${READY:-60}))
until perl "$(dirname "$0")/drawn.pl" "$2"/Xvfb_screen0; do
  kill -0 "$program" 2> /dev/null || { echo "shown: the program ended by itself" >&2; exit 1; }
  [ $SECONDS -lt $until ] || { echo "shown: no window" >&2; exit 1; }
  sleep 0.2
done
