#!/usr/bin/env bash
# scripts/android/text.sh <NDK> <folder>: FreeType, HarfBuzz and libpng for Android, from their makers' releases, as an app may not open the system's:
# one <folder>/<target>/libtext.a for each of the two processors (ONLY=aarch64-linux-android: for that one). Of FreeType only what the system's
# fonts need: TrueType and CFF outlines, and pictures in PNG, which are its emoji. zlib is the system's (-lz).
set -euo pipefail
[ $# = 2 ] && [ -d "$1/toolchains/llvm/prebuilt" ] || { echo "usage: text.sh <the NDK's folder> <folder for what is made>" >&2; exit 2; }
ndk=$(cd "$1" && pwd); mkdir -p "$2"; out=$(cd "$2" && pwd)
take() { # <address> <sum>
  local file=$out/${1##*/}
  [ -f "$file" ] || curl -fsSL -o "$file" "$1"
  echo "$2  $file" | shasum -a 256 -c - > /dev/null || { echo "text.sh: $file isn't what it was" >&2; exit 1; }
  tar -C "$out" -xf "$file"
}
take https://download.savannah.gnu.org/releases/freetype/freetype-2.13.3.tar.xz 0550350666d427c74daeb85d5ac7bb353acba5f76956395995311a9c6f063289
take https://github.com/harfbuzz/harfbuzz/releases/download/10.4.0/harfbuzz-10.4.0.tar.xz 480b6d25014169300669aa1fc39fb356c142d5028324ea52b3a27648b9beaad8
take https://download.sourceforge.net/libpng/libpng-1.6.44.tar.xz 60c4da1d5b7f0aa8d158da48e8f8afa9773c1c8baa5d21974df61f1886b8ce8e
ft=$out/freetype-2.13.3/src png=$out/libpng-1.6.44 hb=$out/harfbuzz-10.4.0/src
cp "$png/scripts/pnglibconf.h.prebuilt" "$png/pnglibconf.h"
mkdir -p "$out/config"
# Its modules: in place of FreeType's own list, which has every kind of font there ever was.
for m in "Driver_ClassRec, tt_driver_class" "Driver_ClassRec, cff_driver_class" "Module_Class, psaux_module_class" "Module_Class, psnames_module_class" \
  "Module_Class, pshinter_module_class" "Module_Class, sfnt_module_class" "Renderer_Class, ft_smooth_renderer_class"; do
  echo "FT_USE_MODULE( FT_$m )"
done > "$out/config/modules.h"
bin=$(echo "$ndk"/toolchains/llvm/prebuilt/*/bin)
for target in ${ONLY:-aarch64-linux-android x86_64-linux-android}; do
  made=$out/$target; mkdir -p "$made"
  flags=(-O2 -fPIC -fvisibility=hidden -ffile-prefix-map="$out"=/text -c)
  # (The NEON parts of libpng are left out: its C does the same.)
  (cd "$made" && "$bin/${target}29-clang" "${flags[@]}" -DPNG_ARM_NEON_OPT=0 "$png"/png{,error,get,mem,pread,read,rio,rtran,rutil,set,trans}.c \
    "$png"/png{wio,write,wtran,wutil}.c)
  (cd "$made" && "$bin/${target}29-clang" "${flags[@]}" -DFT2_BUILD_LIBRARY -DFT_CONFIG_MODULES_H='<modules.h>' -DFT_CONFIG_OPTION_USE_PNG \
    -DFT_CONFIG_OPTION_SYSTEM_ZLIB -I"$out/config" -I"$ft/../include" -I"$png" \
    "$ft"/base/ft{system,init,debug,base,bbox,bitmap,glyph,mm,synth,stroke}.c "$ft"/{truetype/truetype,sfnt/sfnt,cff/cff,smooth/smooth}.c \
    "$ft"/{psaux/psaux,psnames/psnames,pshinter/pshinter,gzip/ftgzip,lzw/ftlzw}.c)
  # (One file with all of it, without what C++ needs at run time. And without locks: velvet/text lets one thread in at a time.)
  (cd "$made" && "$bin/${target}29-clang++" "${flags[@]}" -fno-exceptions -fno-rtti -fno-threadsafe-statics -DHB_NO_MT "$hb/harfbuzz.cc")
  "$bin/llvm-ar" rcs "$made/libtext.a" "$made"/*.o
  ls -l "$made/libtext.a"
done
