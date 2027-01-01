#!/usr/bin/env bash
# common/attack/check.sh [seed] [so many random texts]: builds the program that writes a server's page for a text (main.velt), and has a browser read what it
# writes for each text of texts.mjs (run.mjs). Under a minute on four cores. $BROWSER: the Chromium to use.
# common/attack/check.sh --breaks [a part of the lines]: that it can fail, by each line of breaks.txt; a quarter of an hour.
set -uo pipefail
cd "$(dirname "$0")/../.."; source scripts/env.sh
root=$PWD; work=$root/target/common; mkdir -p "$work"
if [ "${1:-}" = --breaks ]; then exec node common/attack/breaks.mjs "$work" "${2:-}"; fi
(cd common/attack && "$root/scripts/limit.pl" "${LIMIT:-180}" velt build -o "$work/attack.program") > "$work/attack-build.log" 2>&1 || { tail -n 40 "$work/attack-build.log"; exit 1; }
node common/attack/run.mjs "$work/attack.program" "$@" || exit 1
# Once more under a policy that lets only scripts with the page's nonce run, with the texts that are always the same: every script of the server's has it and
# works, one of the document without it doesn't. (A run of its own: under such a policy a text that got out of its place wouldn't run, and nobody would see it.)
echo "under a policy with a nonce:"
ATTACK_NONCE=Tm9uY2VOb25jZQ== node common/attack/run.mjs "$work/attack.program" "${1:-7}" 0
