#!/usr/bin/env bash
# scripts/android/text.sh <NDK> <folder>: FreeType and HarfBuzz for Android, from their makers' releases, as an app may not open the system's:
# <folder>/<target>/libfreetype.a and libharfbuzz.a. It takes cmake and curl. What they can read beyond fonts (zlib, PNG, brotli) is left out, but for
# the PNG pictures of emoji, for which FreeType needs libpng: not there yet.
set -euo pipefail
ndk=$(cd "$1" && pwd); mkdir -p "$2"; out=$(cd "$2" && pwd)
take() { # <address> <sum>
  local file=$out/${1##*/}
  [ -f "$file" ] || curl -fsSL -o "$file" "$1"
  echo "$2  $file" | sha256sum -c --quiet
  tar -C "$out" -xf "$file"
}
take https://download.savannah.gnu.org/releases/freetype/freetype-2.13.3.tar.xz 0550350666d427c74daeb85d5ac7bb353acba5f76956395995311a9c6f063289
take https://github.com/harfbuzz/harfbuzz/releases/download/10.4.0/harfbuzz-10.4.0.tar.xz 480b6d25014169300669aa1fc39fb356c142d5028324ea52b3a27648b9beaad8
bin=$(echo "$ndk"/toolchains/llvm/prebuilt/*/bin)
for pair in aarch64-linux-android:arm64-v8a x86_64-linux-android:x86_64; do
  target=${pair%:*} name=${pair#*:}
  mkdir -p "$out/$target"
  cmake -S "$out/freetype-2.13.3" -B "$out/$target/freetype" -DCMAKE_TOOLCHAIN_FILE="$ndk/build/cmake/android.toolchain.cmake" -DANDROID_ABI="$name" \
    -DANDROID_PLATFORM=android-29 -DCMAKE_BUILD_TYPE=Release -DFT_DISABLE_ZLIB=ON -DFT_DISABLE_BZIP2=ON -DFT_DISABLE_PNG=ON -DFT_DISABLE_HARFBUZZ=ON \
    -DFT_DISABLE_BROTLI=ON > "$out/$target/freetype.log"
  cmake --build "$out/$target/freetype" -j "${JOBS:-4}" >> "$out/$target/freetype.log"
  cp "$out/$target/freetype/libfreetype.a" "$out/$target/"
  # (One file with all of it, without what C++ needs at run time. And without locks: velvet/text lets one thread in at a time.)
  "$bin/${target}29-clang++" -O2 -fPIC -fno-exceptions -fno-rtti -fno-threadsafe-statics -DHB_NO_MT -ffile-prefix-map="$out"=/text -c "$out/harfbuzz-10.4.0/src/harfbuzz.cc" \
    -o "$out/$target/harfbuzz.o"
  "$bin/llvm-ar" rcs "$out/$target/libharfbuzz.a" "$out/$target/harfbuzz.o"
done
ls -l "$out"/*/*.a
