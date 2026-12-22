#!/usr/bin/env bash
# packages/gpu/bench/run.sh [rounds] [load] [way …]: builds and runs the frame pacing benchmark (mac/pacing.m).
# It opens one small window for about a second per way and round, and never takes the keyboard. mac/platform-drain.patch does in
# packages/platform what the ways with `drain` do here (not applied: see epic E2).
set -euo pipefail
cd "$(dirname "$0")"; source ../../../scripts/env.sh
out=$(mktemp -d); trap 'rm -rf "$out"' EXIT
clang -O2 -fobjc-arc -Wall -c mac/pacing.m -o "$out/pacing.o"
clang -O2 -c ../native/wgpu.c -o "$out/wgpu.o"
clang -O2 -c ../native/none.c -o "$out/none.o"
clang -O2 -c ../native/wgsl.c -o "$out/wgsl.o"
clang -O2 -c ../native/mac/metal.m -o "$out/metal.o"
clang "$out"/*.o -framework Cocoa -framework Metal -framework QuartzCore -o "$out/pacing"
uptime
../../../scripts/limit.pl "${LIMIT:-300}" "$out/pacing" "$@"
