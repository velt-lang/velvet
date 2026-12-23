#!/usr/bin/env bash
# Downloads the pinned wgpu-native release into third_party/bin, checked against its SHA-256.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
version=v29.0.1.1
case "$(uname -s)-$(uname -m)" in
  Darwin-arm64)
    asset=wgpu-macos-aarch64-release.zip
    sum=a5797a37b1adf720bcd5dcffb291edbbd5b7b14be0a3874c28e6393a655a7a3e
    lib=libwgpu_native.dylib ;;
  Linux-x86_64)
    asset=wgpu-linux-x86_64-release.zip
    sum=95a4d90c071005a98d03eab348beaa6b07e16eb00d1dcdb9f8348f75eb97ec5a
    lib=libwgpu_native.so ;;
  *) echo "fetch-native: no pinned wgpu-native for $(uname -s)-$(uname -m) yet (epics E13, E14)" >&2; exit 1 ;;
esac
out="$root/third_party/bin"
if [ -f "$out/$lib" ] && [ "$(cat "$out/VERSION" 2>/dev/null)" = "$version" ]; then exit 0; fi
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
curl -fsSL -o "$tmp/a.zip" "https://github.com/gfx-rs/wgpu-native/releases/download/$version/$asset"
echo "$sum  $tmp/a.zip" | shasum -a 256 -c - >/dev/null
mkdir "$tmp/x"; unzip -q "$tmp/a.zip" -d "$tmp/x"
mkdir -p "$out" "$root/packages/gpu/native/include/webgpu"
cp "$tmp/x/lib/$lib" "$out/$lib"
find "$tmp/x/include" -name '*.h' -exec cp {} "$root/packages/gpu/native/include/webgpu/" \;
echo "$version" > "$out/VERSION"
find "$tmp/x" -type f | sed "s|$tmp/x/||"
