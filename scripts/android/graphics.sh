#!/usr/bin/env bash
# scripts/android/graphics.sh <NDK> <folder>: wgpu-native for Android, for a phone (arm64) and for an emulator (x86_64), from the source
# that the gpu package has: packages/gpu/native/wgpu-native, so the same version and patch as on the desktops. It takes rustup and the
# NDK (r28 or later). Rust and all it loads go into the folder: the machine's own Rust stays as it is. JOBS (4) at a time.
# ONLY=aarch64-linux-android makes one of the two. Comes out: <folder>/<target>/libwgpu_native.a, and .so to look at by itself.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
[ $# = 2 ] && [ -d "$1/toolchains/llvm/prebuilt" ] || { echo "usage: graphics.sh <the NDK's folder> <folder for what is made>" >&2; exit 2; }
ndk=$(cd "$1" && pwd)
mkdir -p "$2"; out=$(cd "$2" && pwd)
crate=$here/../../packages/gpu/native/wgpu-native
crate=$(cd "$crate" && pwd)
lowest=29 # Android 10
tools=$(echo "$ndk"/toolchains/llvm/prebuilt/*/bin)
RUSTUP_TOOLCHAIN=$(sed -n 's/^channel = "\(.*\)"/\1/p' "$crate/rust-toolchain.toml")
export RUSTUP_TOOLCHAIN RUSTUP_HOME=$out/rustup CARGO_HOME=$out/cargo CARGO_TARGET_DIR=$out/target
unset RUSTFLAGS CARGO_BUILD_TARGET
rustup toolchain install "$RUSTUP_TOOLCHAIN" --profile minimal --no-self-update
# Nothing of the machine is to be in the library: not the folders it was made in.
# Memory pages of 16 KB: the NDK links so by itself since r28, and here it is said all the same.
s=$'\x1f'
remap="--remap-path-prefix=$CARGO_HOME=/cargo$s--remap-path-prefix=$RUSTUP_HOME=/rustup$s--remap-path-prefix=$crate=/wgpu-native$s--remap-path-prefix=$out=/build"
export CARGO_ENCODED_RUSTFLAGS="$remap$s-Clink-arg=-Wl,-z,max-page-size=16384$s-Clink-arg=-Wl,-soname,libwgpu_native.so"
for target in ${ONLY:-aarch64-linux-android x86_64-linux-android}; do
  rustup target add "$target"
  upper=$(echo "$target" | tr 'a-z-' 'A-Z_')
  export "CARGO_TARGET_${upper}_LINKER=$tools/$target$lowest-clang"
  # (bindgen reads the two headers with the machine's libclang, which has to be told where Android's C library lies.)
  export BINDGEN_EXTRA_CLANG_ARGS="--target=$target$lowest --sysroot=$tools/../sysroot"
  (cd "$crate" && cargo build --release --locked -j "${JOBS:-4}" --target "$target")
  mkdir -p "$out/$target"
  cp "$out/target/$target/release/"libwgpu_native.{a,so} "$out/$target/"
  for made in "$out/$target/"libwgpu_native.{a,so}; do
    ! LC_ALL=C grep -aqF -e "$out" -e "$crate" -e "$HOME/" "$made" || { echo "graphics.sh: $made names a folder of this machine" >&2; exit 1; }
  done
  for align in $("$tools/llvm-readelf" -lW "$out/$target/libwgpu_native.so" | awk '$1 == "LOAD" { print $NF }'); do
    [ $((align)) -ge 16384 ] || { echo "graphics.sh: laid out for pages of $((align)) bytes, not of 16 KB" >&2; exit 1; }
  done
  ls -l "$out/$target"
done
