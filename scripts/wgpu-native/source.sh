#!/usr/bin/env bash
# scripts/wgpu-native/source.sh [new]: that packages/gpu/native/wgpu-native is its makers' source of the tag below, with our one
# patch and without what no build needs. With `new` it writes the folder. By hand, and with each new version: it asks GitHub.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
ours=$here/../../packages/gpu/native/wgpu-native
version=v29.0.1.1 commit=6aed50955d934ac36049ba8d002034841633ae02
headers=673658bc2bd70ec39fc55ebe6bb0173cf6d0a603
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
git -c core.autocrlf=false -c advice.detachedHead=false clone -q --depth 1 --branch $version https://github.com/gfx-rs/wgpu-native "$tmp/theirs"
cd "$tmp/theirs"
git -c core.autocrlf=false submodule update -q --init --depth 1 ffi/webgpu-headers
# (A tag can be moved.)
[ "$(git rev-parse HEAD)" = $commit ] || { echo "source.sh: $version isn't $commit any more" >&2; exit 1; }
[ "$(git -C ffi/webgpu-headers rev-parse HEAD)" = $headers ] || { echo "source.sh: other headers than $headers" >&2; exit 1; }
git -c core.autocrlf=false apply "$here/small-blocks.patch"
mkdir -p "$tmp/kept/ffi/webgpu-headers"
cp -R .gitignore Cargo.lock LICENSE.APACHE LICENSE.MIT build.rs rust-toolchain.toml src "$tmp/kept/"
cp ffi/wgpu.h "$tmp/kept/ffi/"
cp ffi/webgpu-headers/LICENSE ffi/webgpu-headers/webgpu.h "$tmp/kept/ffi/webgpu-headers/"
# (Without its makers' addresses. And the Rust by its whole number: rustup fetches another for "1.93", also where it has 1.93.1.)
echo '[toolchain]
channel = "1.93.1"' > "$tmp/kept/rust-toolchain.toml"
sed '/^authors = \[$/,/^\]$/d' Cargo.toml > "$tmp/kept/Cargo.toml"
if [ "${1:-}" = new ]; then rm -rf "$ours"; cp -R "$tmp/kept" "$ours"; fi
diff -r "$tmp/kept" "$ours" && echo "as its makers' $version with small-blocks.patch"
