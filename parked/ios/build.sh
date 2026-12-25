#!/usr/bin/env bash
# parked/ios/build.sh <folder of wgpu-native for the simulator> <folder for the app>: builds Colour.app for the simulator on
# Apple's own processors. The library is linked in whole (libwgpu_native.a), so the app needs no other file.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
wgpu=$1 out=$2
app=$out/Colour.app
mkdir -p "$app"
xcrun --sdk iphonesimulator clang -target arm64-apple-ios17.0-simulator -O2 -g -Wall -Wextra -Wno-unused-parameter \
  -I"$wgpu/include" "$here/colour/main.m" "$wgpu/lib/libwgpu_native.a" \
  -framework UIKit -framework QuartzCore -framework Metal -framework Foundation -framework CoreGraphics \
  -o "$app/colour"
cp "$here/colour/Info.plist" "$app/Info.plist"
codesign --force --sign - "$app"
du -sh "$app"
