#!/usr/bin/env bash
# parked/android/picture/library.sh <NDK> <what ../library.sh made> <folder>: libpicture.so for each target that is there, in
# <folder>/<Android's name of the processor>: the host, our packages/gpu/native, its Android part and the picture.
# TRY=1: with tries/fonts.c, which writes into the log as the app begins. NO_CARD=1: with the gpu package's "none", which draws nothing,
# to try the host where an emulator has no Vulkan that works.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
[ $# = 3 ] || { echo "usage: picture/library.sh <NDK> <folder of library.sh> <folder>" >&2; exit 2; }
ndk=$1 wgpu=$2 out=$3
native=$here/../../../packages/gpu/native platform=$here/../../../packages/platform/native
tools=$(echo "$ndk"/toolchains/llvm/prebuilt/*/bin)
for pair in aarch64-linux-android:arm64-v8a x86_64-linux-android:x86_64; do
  target=${pair%:*} name=${pair#*:}
  [ -f "$wgpu/$target/libwgpu_native.a" ] || continue
  mkdir -p "$out/$name"
  more=(-Wl,--as-needed)
  [ -z "${TRY:-}" ] || more+=(-DIN_APP "$here/../tries/fonts.c")
  [ -z "${NO_CARD:-}" ] || more+=(-DNO_CARD)
  [ "$name" != x86_64 ] || more+=("$here/../gpu/emulator.c" -Wl,--wrap=dlsym)
  # (The lists of packages/gpu/package.velt and packages/platform/package.velt, with Android's files in the place of Linux's.)
  "$tools/${target}29-clang" -shared -fPIC -std=gnu11 -O2 -g -Wall -Wextra -Werror -fvisibility=hidden -ffile-prefix-map="$here/../../.."=/velvet \
    "$here/../host"/{host,system}.c "$here/picture.c" "$here/../gpu/vulkan.c" "${more[@]}" \
    "$platform"/common/*.c "$platform"/phone/*.c "$platform"/*.c "$platform/linux/file.c" \
    "$native"/{wgpu,limits,layouts,states,passes,idle,reads,wgsl}.c "$native/phone/handle.c" "$native"/none/*.c "$wgpu/$target/libwgpu_native.a" \
    -landroid -llog -lmediandk -ldl -lm -Wl,-z,max-page-size=16384 -Wl,--gc-sections -Wl,--exclude-libs,ALL -Wl,--no-undefined \
    -Wl,-soname,libpicture.so -o "$out/$name/libpicture.so"
done
