#!/usr/bin/env bash
# parked/ios/build.sh <colour|own> <folder of wgpu-native for the simulator> <folder for the app>: builds one of the two apps for
# the simulator on Apple's own processors. `colour` has the library linked in (libwgpu_native.a), `own` has it in Frameworks and
# opens it as our apps do.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
native=$here/../../packages/gpu/native
what=$1 wgpu=$2 app=$3/$1.app
mkdir -p "$app"
frameworks=(-framework UIKit -framework QuartzCore -framework Metal -framework Foundation -framework CoreGraphics)
cc=(xcrun --sdk iphonesimulator clang -target arm64-apple-ios17.0-simulator -O2 -g -Wall -Wextra -Wno-unused-parameter)
if [ "$what" = colour ]; then
  "${cc[@]}" -I"$wgpu/include" "$here/colour/main.m" "$wgpu/lib/libwgpu_native.a" "${frameworks[@]}" -o "$app/colour"
else
  "${cc[@]}" "$here/own/main.m" "$native"/{wgpu,wgsl}.c "$native"/none/*.c "$native/mac/metal.m" "$native/phone/handle.c" "${frameworks[@]}" -o "$app/own"
  mkdir -p "$app/Frameworks"
  cp "$wgpu/lib/libwgpu_native.dylib" "$app/Frameworks/"
  codesign --force --sign - "$app/Frameworks/libwgpu_native.dylib"
fi
# The two differ in their names alone.
scene=ColourScene name=Colour
[ "$what" = own ] && scene=OwnScene name=Own
sed -e "s/ColourScene/$scene/" -e "s/>Colour</>$name</" -e "s/>colour</>$what</" -e "s/parked\.colour/parked.$what/" \
  "$here/colour/Info.plist" > "$app/Info.plist"
codesign --force --sign - "$app"
du -sh "$app"
