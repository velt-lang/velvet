#!/usr/bin/env bash
# scripts/take-graphics.sh <checkout>: gives another checkout the graphics library that this one has built, so that it needn't build it
# again (docs/wgpu-native.md). Velt holds it against the sum of its sources there, and builds it when they are others.
set -euo pipefail
built=$(cd "$(dirname "$0")/.." && pwd)/packages/gpu/target to=$1/packages/gpu/target
[ -d "$built/velt-native" ] || exit 0
mkdir -p "$to"
# (Without what cargo keeps for its next build: 20 times as much.)
tar -C "$built" --exclude '*.cargo' -cf - velt-native | tar -C "$to" -xf -
