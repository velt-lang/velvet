#!/usr/bin/env bash
# Makes the wgpu-native that Linux and Windows get from scripts/fetch-native.sh: its makers' release v29.0.1.1 and their own later
# change that lets a program choose small blocks of memory (small-blocks.patch). Why, and until when: docs/wgpu-native.md.
#   scripts/wgpu-native/build.sh <new folder>     about 1 GB while it builds; the archive and its sum are there in the end
# No check and no normal build runs this: only who makes a new archive. JOBS (8) at a time.
# Windows: it takes Git Bash, rustup, Visual Studio's build tools, and libclang.dll (its folder in LIBCLANG_PATH).
# Linux: a library asks for the C library of the system it is made on, and this one must run where glibc is 2.28, as the published
# one does. On a newer system it is made in the image that its makers use, with docker or podman; where neither runs, with
# cargo-zigbuild (it takes rustup, `cargo install --locked cargo-zigbuild`, Zig, libclang and zip).
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
[ $# = 1 ] && [ ! -e "$1" ] || { echo "usage: build.sh <a folder that isn't there yet>" >&2; exit 2; }
version=v29.0.1.1 commit=6aed50955d934ac36049ba8d002034841633ae02
headers=673658bc2bd70ec39fc55ebe6bb0173cf6d0a603
# (By its sum: its name gets newer images, with other tools in them.)
image=quay.io/pypa/manylinux_2_28_x86_64@sha256:70ef1f19865cfe172f19bc340a8937d119f29a00822803ae3f1880a6e5ae4de7 glibc=2.28
export RUSTUP_TOOLCHAIN=1.93.1 # what the published library names
export WGPU_NATIVE_VERSION=$version # the library tells it when it is asked
unset RUSTFLAGS CARGO_ENCODED_RUSTFLAGS CARGO_BUILD_TARGET
newest() { sort -V | tail -n 1; }

zig=
case "$(uname -s)-$(uname -m)" in
  Linux-x86_64)
    name=linux-x86_64 lib=libwgpu_native.so
    has=$(getconf GNU_LIBC_VERSION | sed 's/.* //')
    if [ "$(printf '%s\n' $glibc "$has" | newest)" != $glibc ]; then
      for engine in docker podman; do
        "$engine" info > /dev/null 2>&1 || continue
        mkdir -p "$1"
        echo "glibc is $has here: in $image, by $engine"
        exec "$engine" run --rm -e JOBS="${JOBS:-8}" -v "$here:/scripts:ro" -v "$(cd "$1" && pwd):/out" $image bash -c '
          set -e
          dnf install -q -y clang-devel zip
          curl --proto =https --tlsv1.2 -sSf https://sh.rustup.rs | sh -s -- -q -y --default-toolchain none
          export PATH=/root/.cargo/bin:$PATH
          bash /scripts/build.sh /out/made'
      done
      command -v cargo-zigbuild > /dev/null || { echo "build.sh: glibc is $has here, and there is no docker, podman or cargo-zigbuild" >&2; exit 1; }
      echo "glibc is $has here, and no container runs: with cargo-zigbuild"
      zig=x86_64-unknown-linux-gnu
    fi ;;
  MINGW*-x86_64|MSYS*-x86_64)
    name=windows-x86_64-msvc lib=wgpu_native.dll RUSTUP_TOOLCHAIN=$RUSTUP_TOOLCHAIN-x86_64-pc-windows-msvc
    here=$(cygpath -m "$here") ;;
  *) echo "build.sh: Linux and Windows on x86_64 only; $(uname -s)-$(uname -m) takes the published library" >&2; exit 1 ;;
esac

mkdir -p "$1"; out=$(cd "$1" && pwd)
[ $name = linux-x86_64 ] || out=$(cygpath -m "$out") # for programs that aren't Git Bash's own
source=$out/source
git -c core.autocrlf=false -c advice.detachedHead=false clone -q --depth 1 --branch $version https://github.com/gfx-rs/wgpu-native "$source"
cd "$source"
git -c core.autocrlf=false submodule update -q --init --depth 1 ffi/webgpu-headers
# (A tag can be moved.)
[ "$(git rev-parse HEAD)" = $commit ] || { echo "build.sh: $version isn't $commit any more" >&2; exit 1; }
[ "$(git -C ffi/webgpu-headers rev-parse HEAD)" = $headers ] || { echo "build.sh: other headers than $headers" >&2; exit 1; }
git -c core.autocrlf=false apply "$here/small-blocks.patch"
rustup toolchain install $RUSTUP_TOOLCHAIN --profile minimal --no-self-update
export CARGO_TARGET_DIR=$out/target
if [ $name = windows-x86_64-msvc ]; then
  # The library names the files it was made of, and its linker the time and the place: nothing of the machine is to be in it, and
  # the next build is to be the same. (In the image both are the same for everybody.)
  s=$'\x1f' cargo=$(cygpath -m "${CARGO_HOME:-$USERPROFILE/.cargo}")
  CARGO_ENCODED_RUSTFLAGS="--remap-path-prefix=$cargo=/cargo$s--remap-path-prefix=$out=/build"
  export CARGO_ENCODED_RUSTFLAGS+="${s}-Clink-arg=/Brepro${s}-Clink-arg=/PDBALTPATH:%_PDB%"
fi
if [ -n "$zig" ]; then
  rustup target add $zig
  cargo zigbuild --release --locked -j "${JOBS:-8}" --target $zig.$glibc
  built=$out/target/$zig/release/$lib
else
  cargo build --release --locked -j "${JOBS:-8}"
  built=$out/target/release/$lib
fi
if [ $name = linux-x86_64 ]; then
  asks=$(objdump -T "$built" | grep -o 'GLIBC_[0-9.]*' | sort -u | newest)
  echo "asks for $asks"
  [ "$(printf '%s\n' GLIBC_$glibc "$asks" | newest)" = GLIBC_$glibc ] || { echo "build.sh: newer than the published one's" >&2; exit 1; }
fi

pack=$out/pack archive=wgpu-$name-small-blocks.zip
mkdir -p "$pack/lib" "$pack/include/webgpu"
cp "$built" "$pack/lib/"
cp ffi/webgpu-headers/webgpu.h ffi/wgpu.h "$pack/include/webgpu/"
cp LICENSE.MIT LICENSE.APACHE "$here/small-blocks.patch" "$pack/"
echo "wgpu-native $version ($commit) with small-blocks.patch, made by $(rustc --version)" > "$pack/VERSION"
# The same library makes the same archive, whoever packs it: an archive holds each file's time and mode, and their order.
when=$(git log -1 --format=%ct)
cd "$pack"
export TZ=UTC
find . -type f -exec chmod 644 {} + -exec touch -d "@$when" {} +
files=$(find . -type f | sed 's|^\./||' | LC_ALL=C sort) # (no name has a space)
if command -v zip > /dev/null; then zip -q -X -D "../$archive" $files
else
  # Git Bash has no zip; Windows' own tar makes one. From a plain .tar, or it writes down when each file was made and read as well.
  tar --format=ustar --owner=0 --group=0 --numeric-owner -c -f ../pack.tar $files
  "$SYSTEMROOT/System32/tar.exe" -a -c -f "../$archive" @../pack.tar
fi
cd "$out"
ls -l "pack/lib/$lib" "$archive"
sha256sum "pack/lib/$lib" "$archive"
