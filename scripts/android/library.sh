#!/usr/bin/env bash
# scripts/android/library.sh <NDK> <what graphics.sh made> <folder> [<app.c> or <folder of archives>]: lib<app>.so for each processor that graphics.sh made, in
# <folder>/<Android's name of the processor>: Velvet's C for Android, and behind it an app in C that has the functions of
# packages/platform/native/phone/velt.h: packages/platform/tests/android/picture.c without one. An app of Velt's is a folder instead, with an
# archive lib<app>.a in it for each processor (<folder>/arm64-v8a/libhello.a), which needs a coming Velt; the C of velvet/text and velvet/files is
# linked with it then, and FreeType and HarfBuzz of $TEXT, the folder that text.sh made.
# NO_CARD=1: with the gpu package's "none", which draws nothing, to try the host where an emulator has no Vulkan that works.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
[ $# = 3 ] || [ $# = 4 ] || { echo "usage: library.sh <NDK> <folder of graphics.sh> <folder> [<app.c> or <folder of archives>]" >&2; exit 2; }
root=$(cd "$here/../.." && pwd)
ndk=$1 wgpu=$2 out=$3 app=${4:-$root/packages/platform/tests/android/picture.c}
gpu=$root/packages/gpu/native platform=$root/packages/platform/native
text=$root/packages/text/native files=$root/packages/files/native
with=("$text"/*.c "$text"/android/*.c "$text"/linux/{shape,raster,colour,marks}.c -DVTEXT_LIBS_OWN -I"$text/linux/include"
  "$files"/common/*.c "$files"/posix/file.c)
tools=$(echo "$ndk"/toolchains/llvm/prebuilt/*/bin)
for pair in aarch64-linux-android:arm64-v8a x86_64-linux-android:x86_64; do
  target=${pair%:*} name=${pair#*:}
  [ -f "$wgpu/$target/libwgpu_native.a" ] || continue
  if [ -d "$app" ]; then
    [ -d "$app/$name" ] || continue
    program=("$app/$name"/lib*.a "${with[@]}"); so=$(basename "${program[0]}" .a).so
    program+=("${TEXT:?the folder that text.sh made}/$target"/lib{harfbuzz,freetype}.a)
  else program=("$app"); so=lib$(basename "$app" .c).so; fi
  mkdir -p "$out/$name"
  more=(-Wl,--as-needed)
  [ -z "${NO_CARD:-}" ] || more+=(-DNO_CARD)
  [ "$name" != x86_64 ] || more+=("$root/packages/platform/tests/android/emulator.c" -Wl,--wrap=dlsym)
  # (The lists of the two packages' package.velt, with Android's files in the place of Linux's.)
  "$tools/${target}29-clang" -shared -fPIC -std=gnu11 -O2 -g -Wall -Wextra -Werror -fvisibility=hidden -ffile-prefix-map="$root"=/velvet \
    "${program[@]}" "${more[@]}" "$platform"/android/*.c "$platform"/common/*.c "$platform"/phone/*.c "$platform"/*.c "$platform/linux/file.c" \
    "$gpu"/android/vulkan.c "$gpu"/phone/handle.c "$gpu"/{wgpu,limits,layouts,states,passes,idle,reads,window_format,wgsl}.c "$gpu"/none/*.c \
    "$wgpu/$target/libwgpu_native.a" \
    -landroid -llog -lmediandk -ldl -lm -Wl,-z,max-page-size=16384 -Wl,--gc-sections -Wl,--exclude-libs,ALL -Wl,--no-undefined \
    -Wl,-soname,"$so" -o "$out/$name/$so"
done
