#!/usr/bin/env bash
# common/leaving/check.sh [rounds] [readers of each kind]: builds the server of main.velt and sends it readers that leave (run.mjs), on one worker and on four.
# Needs Velt's own packages beside the compiler (scripts/framework-toolchain.sh). Two minutes.
# That it can fail: with `this.out.leave();` taken out of `Parts.return` (packages/web-ssr/src/render.velt) the runs "heard by the body" are red, with a third of
# the loads still under way; the runs by the request's sign stay green, as that way is enough by itself.
set -uo pipefail
cd "$(dirname "$0")/../.." || exit 1
source scripts/env.sh
read -r package server <<< "$(sed -n 's/^server //p' common/targets.txt)"
work=$PWD/target/common/leaving; mkdir -p "$work"
node common/run/gather.mjs "$package" "$server" "$work" leaving/main.velt || exit 1
root=$PWD
(cd "$work" && "$root/scripts/limit.pl" "${LIMIT:-240}" velt build -o "$work.program") > "$work.log" 2>&1 || { tail -n 30 "$work.log"; exit 1; }
bad=0
# (Each way in which a page hears that its reader has gone, by itself: main.velt.)
for hears in sign body; do
  for workers in 1 4; do
    echo "on $workers, heard by the ${hears/sign/request\'s sign}:"
    LEAVING_HEARS=$hears VELT_THREADS=$workers node common/leaving/run.mjs "$work.program" "$@" | sed 's/^/  /'
    [ "${PIPESTATUS[0]}" = 0 ] || bad=1
  done
done
exit $bad
