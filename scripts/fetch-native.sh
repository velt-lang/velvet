#!/usr/bin/env bash
# Downloads the pinned wgpu-native into third_party/bin, checked against its SHA-256: its makers' release on the Mac, our build of
# it with small blocks of memory on Linux and Windows (docs/wgpu-native.md).
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
version=v29.0.1.1
from=https://github.com/gfx-rs/wgpu-native/releases/download/$version
ours=$version-small-blocks # (Another name than theirs, so that who has the makers' library gets this one.)
from_us=https://github.com/velt-lang/velvet/releases/download/wgpu-native-$ours
case "$(uname -s)-$(uname -m)" in
  Darwin-arm64)
    asset=wgpu-macos-aarch64-release.zip
    sum=a5797a37b1adf720bcd5dcffb291edbbd5b7b14be0a3874c28e6393a655a7a3e
    lib=libwgpu_native.dylib ;;
  MINGW*-x86_64|MSYS*-x86_64) # Git Bash
    version=$ours from=$from_us
    asset=wgpu-windows-x86_64-msvc-small-blocks.zip
    sum=db6e8a5fcf896104e522dfaad61dfd0e8d0abeb242348d157b99990da263cffa
    lib=wgpu_native.dll ;;
  Linux-x86_64)
    version=$ours from=$from_us
    asset=wgpu-linux-x86_64-small-blocks.zip
    sum=0a0c52bb14fe7c464a3ada1e8271d53ae363ac89019fed3e914b8e04aeda30f6
    lib=libwgpu_native.so ;;
  *) echo "fetch-native: no pinned wgpu-native for $(uname -s)-$(uname -m) yet" >&2; exit 1 ;;
esac
out="$root/third_party/bin"
if [ -f "$out/$lib" ] && [ "$(cat "$out/VERSION" 2>/dev/null)" = "$version" ]; then exit 0; fi
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
# (Into it from here: a curl of Windows' own can't open Git Bash's /tmp.)
curl -fsSL "$from/$asset" > "$tmp/a.zip"
echo "$sum  $tmp/a.zip" | shasum -a 256 -c - >/dev/null
mkdir "$tmp/x"; unzip -q "$tmp/a.zip" -d "$tmp/x"
mkdir -p "$out"
# (Only the library. The headers in packages/gpu/native/include/webgpu are newer by small-blocks.patch than the makers' archives.)
cp "$tmp/x/lib/$lib" "$out/$lib"
echo "$version" > "$out/VERSION"
find "$tmp/x" -type f | sed "s|$tmp/x/||"
