#!/usr/bin/env bash
# parked/ios/play.sh <folder of our wgpu-native for the simulator> <folder for the app>: packages/platform/native/ios with the small program of play/ behind it, as an
# .app for the simulator, by clang and codesign alone. The library is library.sh's libwgpu_native.a.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
gpu=$here/../../packages/gpu/native platform=$here/../../packages/platform/native library=$1/libwgpu_native.a app=$2/Play.app
mkdir -p "$app" "$2/objects"
frameworks=(-framework UIKit -framework QuartzCore -framework Metal -framework Foundation -framework CoreGraphics)
cc=(xcrun --sdk iphonesimulator clang -target arm64-apple-ios17.4-simulator -O2 -g -Wall -Wextra -Wno-unused-parameter)
objects=()
for f in "$platform"/phone/copy.c "$platform"/ios/{app.m,system.m,view.m,text.m,keyboard.m,keys.m,heard.m} "$here"/play/{play.c,tour.m} \
  "$gpu"/{wgpu,limits,layouts,states,passes,idle,reads,wgsl}.c "$gpu"/none/*.c "$gpu/mac/metal.m" "$gpu/phone/handle.c" \
  "$platform"/*.c "$platform"/common/*.c "$platform"/{phone/host.c,phone/reader.c,mac/file.c}; do
  o=$2/objects/$(basename "$(dirname "$f")")-$(basename "$f").o
  "${cc[@]}" -c "$f" -o "$o"
  objects+=("$o")
done
"${cc[@]}" "${objects[@]}" "$library" "${frameworks[@]}" -o "$app/play"
cp "$here/play/Info.plist" "$app/Info.plist"
cp "$here/play/PrivacyInfo.xcprivacy" "$app/PrivacyInfo.xcprivacy"
# (As a packer writes it for a copy of an app; the tour asks the program for it.)
plutil -insert VelvetVariant -string tour "$app/Info.plist"
plutil -insert VelvetAllows -string "camera photos" "$app/Info.plist"
plutil -lint -s "$app/Info.plist" "$app/PrivacyInfo.xcprivacy"
codesign --force --sign - "$app"
du -sh "$app"
