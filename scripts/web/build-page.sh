#!/usr/bin/env bash
# scripts/web/build-page.sh <folder> [main.velt]: `velt build --release --host velvet/wasm` of the app that it is started in, into a folder that may have been built
# into before. A large program leaves its parts there, program.cgu1.o and so on, and Velt then takes the folder for somebody else's: they go first.
# They alone, so whatever isn't a build's still stops it.
set -euo pipefail
[ $# = 1 ] || [ $# = 2 ] || { echo "usage: scripts/web/build-page.sh <folder> [main.velt]" >&2; exit 2; }
out=$1; shift
if [ -d "$out" ]; then
  for part in "$out"/program.cgu*.o; do
    number=${part##*/program.cgu}; number=${number%.o}
    case $number in '' | *[!0-9]*) ;; *) rm -f -- "$part" ;; esac
  done
fi
exec velt build --release --host velvet/wasm ${1+"$1"} -o "$out"
