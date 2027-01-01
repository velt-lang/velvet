#!/usr/bin/env bash
# common/attack/check.sh [seed] [so many random texts]: builds the program that writes a server's page for a text (main.velt), and has a browser read what it
# writes for each text of texts.mjs (run.mjs). Under a minute on four cores. $BROWSER: the Chromium to use.
# common/attack/check.sh --breaks [a part of the lines]: that it can fail, by each line of breaks.txt; a quarter of an hour.
set -uo pipefail
cd "$(dirname "$0")/../.."; source scripts/env.sh
root=$PWD; work=$root/target/common; mkdir -p "$work"
if [ "${1:-}" = --breaks ]; then exec node common/attack/breaks.mjs "$work" "${2:-}"; fi
(cd common/attack && "$root/scripts/limit.pl" "${LIMIT:-180}" velt build -o "$work/attack.program") > "$work/attack-build.log" 2>&1 || { tail -n 40 "$work/attack-build.log"; exit 1; }
node common/attack/run.mjs "$work/attack.program" "$@"
