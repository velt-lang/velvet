#!/usr/bin/env bash
# scripts/android/library.sh <NDK> <what graphics.sh made> <folder> [<app.c> or <folder of archives>]: lib<app>.so for each processor that graphics.sh made, in
# <folder>/<Android's name of the processor>: Velvet's C for Android, and behind it an app in C that has the functions of
# packages/platform/native/phone/velt.h: packages/platform/tests/android/picture.c without one. An app of Velt's is a folder instead, with an
# archive lib<app>.a in it for each processor (<folder>/arm64-v8a/libhello.a), which needs a coming Velt; the C of velvet/text and velvet/files is
# linked with it then, and FreeType and HarfBuzz of $TEXT, the folder that text.sh made.
# NO_CARD=1: with the gpu package's "none", which draws nothing, to try the host where an emulator has no Vulkan that works, of
# either processor.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
[ $# = 3 ] || [ $# = 4 ] || { echo "usage: library.sh <NDK> <folder of graphics.sh> <folder> [<app.c> or <folder of archives>]" >&2; exit 2; }
root=$(cd "$here/../.." && pwd)
ndk=$1 wgpu=$2 out=$3 app=${4:-$root/packages/platform/tests/android/picture.c}
gpu=$root/packages/gpu/native platform=$root/packages/platform/native
text=$root/packages/text/native files=$root/packages/files/native
with=("$text"/*.c "$text"/android/*.c "$text"/linux/{faces,shape,raster,colour,marks}.c -DVTEXT_LIBS_OWN -I"$text/linux/include"
  "$files"/common/*.c "$files"/posix/file.c "$files"/android/*.c)
tools=$(echo "$ndk"/toolchains/llvm/prebuilt/*/bin)
for pair in aarch64-linux-android:arm64-v8a x86_64-linux-android:x86_64; do
  target=${pair%:*} name=${pair#*:}
  [ -f "$wgpu/$target/libwgpu_native.a" ] || continue
  if [ -d "$app" ]; then
    [ -d "$app/$name" ] || continue
    archives=("$app/$name"/lib*.a)
    # (Two would be two apps: the second one's .apk would hold the first.)
    [ ${#archives[@]} = 1 ] && [ -f "${archives[0]}" ] || { echo "library.sh: $app/$name must hold one lib<app>.a, and has: ${archives[*]}" >&2; exit 1; }
    program=("${archives[0]}" "${with[@]}"); so=$(basename "${program[0]}" .a).so
    program+=("${TEXT:?the folder that text.sh made}/$target"/libtext.a -lz)
  else program=("$app"); so=lib$(basename "$app" .c).so; fi
  mkdir -p "$out/$name"
  more=(-Wl,--as-needed)
  [ -z "${NO_CARD:-}" ] || more+=(-DNO_CARD)
  # (The emulator's file: for its x86_64, and wherever there is to be no card, as it is the one that says so to the app and brings
  # what the app prints into the log.)
  [ "$name" != x86_64 ] && [ -z "${NO_CARD:-}" ] || more+=("$root/packages/platform/tests/android/emulator.c" -Wl,--wrap=dlsym)
  # (The lists of the two packages' package.velt, with Android's files in the place of Linux's.)
  ours=("$platform"/android/*.c "$platform"/common/*.c "$platform"/phone/*.c "$platform"/*.c "$platform/linux/file.c"
    "$gpu"/android/vulkan.c "$gpu"/phone/handle.c "$gpu"/{wgpu,limits,layouts,states,passes,idle,reads,window_format,wgsl}.c "$gpu"/none/*.c)
  graphics=("$wgpu/$target/libwgpu_native.a")
  # (What Velt has built by itself is in the app's archive.)
  case " ${VELT_DOES:-} " in *" c "*) [ -d "$app" ] || { echo "library.sh: VELT_DOES with c is for an app of Velt's, a folder of archives, and not for $app" >&2; exit 2; }; ours=() program=("${archives[0]}" "$TEXT/$target/libtext.a" -lz) ;; esac
  case " ${VELT_DOES:-} " in *" crate "*) graphics=() ;; esac
  echo '{ global: JNI_OnLoad; local: *; };' > "$out/seen"
  "$tools/${target}29-clang" -shared -fPIC -std=gnu11 -O2 -g -Wall -Wextra -Werror -fvisibility=hidden -ffile-prefix-map="$root"=/velvet \
    "${program[@]}" "${more[@]}" ${ours[@]+"${ours[@]}"} ${graphics[@]+"${graphics[@]}"} \
    -landroid -laaudio -llog -lmediandk -ldl -lm -Wl,-z,max-page-size=16384 -Wl,--gc-sections -Wl,-u,JNI_OnLoad -Wl,--version-script="$out/seen" \
    -Wl,--no-undefined -Wl,-soname,"$so" -o "$out/$name/$so"
done
