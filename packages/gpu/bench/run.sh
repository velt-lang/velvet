#!/usr/bin/env bash
# packages/gpu/bench/run.sh [rounds] [load] [way …]: builds and runs the frame pacing benchmark (mac/pacing.m).
# It opens one small window for about a second per way and round, and never takes the keyboard. mac/platform-drain.patch does in
# packages/platform what the ways with `drain` do here (not applied: see epic E2).
set -euo pipefail
cd "$(dirname "$0")"; source ../../../scripts/env.sh
(cd .. && velt native build > /dev/null)
graphics=$(cd .. && ls "$PWD"/target/velt-native/*/shared/libvelt_c_velvet.gpu__wgpu.dylib)
out=$(mktemp -d); trap 'rm -rf "$out"' EXIT
clang -O2 -fobjc-arc -Wall -c mac/pacing.m -o "$out/pacing.o"
for f in ../native/*.c ../native/none/*.c; do clang -O2 -c "$f" -o "$out/$(basename "$f" .c).o"; done
clang -O2 -c ../native/mac/metal.m -o "$out/metal.o"
clang "$out"/*.o "$graphics" -Wl,-rpath,"$(dirname "$graphics")" -framework Cocoa -framework Metal -framework QuartzCore -o "$out/pacing"
uptime
../../../scripts/limit.pl "${LIMIT:-300}" "$out/pacing" "$@"
