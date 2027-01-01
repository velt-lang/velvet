#!/usr/bin/env bash
# parked/ios/library.sh <new folder>: our own build of wgpu-native for the iPhone, for the simulator and for a device: the same
# version, commit and small-blocks.patch as scripts/wgpu-native/build.sh makes for Linux and Windows. It takes rustup and Xcode.
# Rust and all it loads go into the folder: the machine's own Rust stays as it is. JOBS (4) at a time.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
[ $# = 1 ] && [ ! -e "$1" ] || { echo "usage: library.sh <a folder that isn't there yet>" >&2; exit 2; }
version=v29.0.1.1 commit=6aed50955d934ac36049ba8d002034841633ae02
headers=673658bc2bd70ec39fc55ebe6bb0173cf6d0a603
mkdir -p "$1"; out=$(cd "$1" && pwd)
export RUSTUP_HOME=$out/rustup CARGO_HOME=$out/cargo CARGO_TARGET_DIR=$out/target
export RUSTUP_TOOLCHAIN=1.93.1 WGPU_NATIVE_VERSION=$version IPHONEOS_DEPLOYMENT_TARGET=17.0
unset RUSTFLAGS CARGO_BUILD_TARGET
# What strips symbols may leave the table of their names at an odd multiple of 4, and iOS 27 refuses to load that. As linked, it is right,
# and -S has the linker leave out where the object files lay.
export CARGO_PROFILE_RELEASE_STRIP=none
# Nothing of the machine is to be in the library: not the folders it was made in, and its own name is one that an app gives it.
s=$'\x1f'
export CARGO_ENCODED_RUSTFLAGS="--remap-path-prefix=$CARGO_HOME=/cargo$s--remap-path-prefix=$RUSTUP_HOME=/rustup$s--remap-path-prefix=$out=/build$s-Clink-arg=-Wl,-install_name,@rpath/libwgpu_native.dylib$s-Clink-arg=-Wl,-S"
source=$out/source
git -c advice.detachedHead=false clone -q --depth 1 --branch $version https://github.com/gfx-rs/wgpu-native "$source"
cd "$source"
git submodule update -q --init --depth 1 ffi/webgpu-headers
[ "$(git rev-parse HEAD)" = $commit ] || { echo "library.sh: $version isn't $commit any more" >&2; exit 1; }
[ "$(git -C ffi/webgpu-headers rev-parse HEAD)" = $headers ] || { echo "library.sh: other headers than $headers" >&2; exit 1; }
git apply "$here/../../scripts/wgpu-native/small-blocks.patch"
rustup toolchain install $RUSTUP_TOOLCHAIN --profile minimal --no-self-update
rustup target add aarch64-apple-ios-sim aarch64-apple-ios
for target in aarch64-apple-ios-sim aarch64-apple-ios; do
  cargo build --release --locked -j "${JOBS:-4}" --target $target
  ls -l "$out/target/$target/release/"libwgpu_native.*
  for made in "$out/target/$target/release/"libwgpu_native.{a,dylib}; do
    ! LC_ALL=C grep -aqF -e "$out" -e "$HOME" "$made" || { echo "library.sh: $made names a folder of this machine" >&2; exit 1; }
  done
  names=$(xcrun otool -l "$out/target/$target/release/libwgpu_native.dylib" | awk '$1 == "stroff" { print $2 }')
  [ $((names % 8)) = 0 ] || { echo "library.sh: iOS will not load it: its names begin at $names" >&2; exit 1; }
  xcrun otool -D "$out/target/$target/release/libwgpu_native.dylib"
  xcrun vtool -show-build "$out/target/$target/release/libwgpu_native.dylib"
done
du -sh "$out" "$RUSTUP_HOME" "$CARGO_HOME"
