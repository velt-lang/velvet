#!/usr/bin/env bash
# Builds and runs the S2 benchmark: run.sh [rounds]
set -euo pipefail
cd "$(dirname "$0")"; source ../../../scripts/env.sh
out=$(mktemp -d); trap 'rm -rf "$out"' EXIT
clang -O2 -fobjc-arc -c bench.m -o "$out/bench.o" -Wno-unused-parameter
for f in wgpu none wgsl; do clang -O2 -c "../../../packages/gpu/native/$f.c" -o "$out/$f.o"; done
clang -O2 -c ../../../packages/gpu/native/mac/metal.m -o "$out/metal.o"
clang "$out/bench.o" "$out/wgpu.o" "$out/none.o" "$out/wgsl.o" "$out/metal.o" -framework Cocoa -framework Metal -framework QuartzCore -o "$out/bench"
for ((r = 0; r < ${1:-2}; r++)); do
  for m in "wgpu 1" "metal 1" "wgpu 2" "metal 2"; do "$out/bench" $m || true; done
done
uptime
