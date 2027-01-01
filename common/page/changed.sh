#!/usr/bin/env bash
# common/page/changed.sh [app …]: the common apps in a server's page that something else changed: a translator, an extension, a proxy (run.mjs, CHANGES).
# Each kind before the page's script is there (`changed`) and after its first step (`later`); the page has to end as the steps say every time.
# Needs what scripts/quick.sh web makes (target/common/apps.js, server.program, node). $BROWSER: the Chromium to use. Two minutes.
# What is red by design stands in docs/framework/red.txt ("web | page changed: <kind> <way>"): it has to be red, and is said when it no longer is.
set -uo pipefail
cd "$(dirname "$0")/../.."; source scripts/env.sh
work=$PWD/target/common; export COMMON_NODE=$work/node
[ -e "$work/apps.js" ] && [ -x "$work/server.program" ] || { echo "changed.sh: run scripts/quick.sh web first: it makes the page's script and the server's program"; exit 2; }
# (What only makes sense before the script: after it, a text that was translated or an element that was added is simply another page.)
first="wrapped replaced translated marked added script bare spaced"; after="wrapped replaced following marked script bare"
bad=0
for way in changed later; do
  kinds=$first; [ $way = changed ] || kinds=$after
  for kind in $kinds; do
    out=$(CHANGE=$kind SERVER=$work/server.program MODES=$way node common/page/run.mjs "$work/apps.js" "$@" 2>&1); code=$?
    said=$(tail -n 1 <<< "$out")
    if grep -q "^web | page changed: $kind $way |" docs/framework/red.txt; then
      if [ $code = 0 ]; then echo "RED  $kind $way: $said: it is green now, so its line goes out of docs/framework/red.txt"; bad=1
      else echo "red  $kind $way: $said (as docs/framework/red.txt says)"; fi
    elif [ $code = 0 ]; then echo "ok   $kind $way: $said"
    else echo "RED  $kind $way: $said"; grep -A6 '^RED ' <<< "$out" | head -n 21 | cut -c1-200 | sed 's/^/     /'; bad=1; fi
  done
done
exit $bad
