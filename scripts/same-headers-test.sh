#!/usr/bin/env bash
# scripts/same-headers-test.sh: same-headers.sh tells of either header that differs or is gone.
set -uo pipefail
here=$(cd "$(dirname "$0")" && pwd)
tmp=$(mktemp -d) || exit 1; trap 'rm -rf "$tmp"' EXIT
gpu=packages/gpu/native
fresh() { rm -rf "$tmp/packages"; mkdir -p "$tmp/$gpu"; cp -R "$here/../$gpu/include" "$here/../$gpu/wgpu-native" "$tmp/$gpu/"; }
told() { ! "$here/same-headers.sh" "$tmp" > /dev/null 2>&1; }
fresh; if told; then echo "same-headers-test: told of headers that are the same"; exit 1; fi
for header in include/webgpu/webgpu.h wgpu-native/ffi/wgpu.h; do
  fresh; echo "// more" >> "$tmp/$gpu/$header"; told || { echo "same-headers-test: silent on another $header"; exit 1; }
  fresh; rm "$tmp/$gpu/$header"; told || { echo "same-headers-test: silent on a missing $header"; exit 1; }
done
