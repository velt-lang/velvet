#!/usr/bin/env bash
# scripts/same-headers.sh [root]: that our C reads wgpu-native by the very headers that the crate beside it is built with. With others it
# would read its structs wrongly, and nothing would say so.
cd "${1:-$(dirname "$0")/..}/packages/gpu/native" || exit 2
bad=0
cmp include/webgpu/webgpu.h wgpu-native/ffi/webgpu-headers/webgpu.h || bad=1
cmp include/webgpu/wgpu.h wgpu-native/ffi/wgpu.h || bad=1
exit $bad
