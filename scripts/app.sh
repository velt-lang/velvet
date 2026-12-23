#!/bin/bash
# Packs a built program as a macOS app that runs on another Mac (Apple chip, macOS 11 or later), and a zip.
#   scripts/app.sh <binary> <Name> <id> <picture.png> <out folder>
# Signed for this purpose only ("ad hoc"): macOS asks whoever downloads it to allow it once. Without that
# question it takes a Developer ID and Apple's notarization.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
bin=$1 name=$2 id=$3 picture=$4 out=$5
app=$out/$name.app tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
[ ! -e "$app" ] || { echo "there is a $app already" >&2; exit 1; }
mkdir -p "$app/Contents/MacOS" "$app/Contents/Frameworks" "$app/Contents/Resources"
cp "$bin" "$app/Contents/MacOS/$name"
strip -x "$app/Contents/MacOS/$name" 2>/dev/null
cp "$root/third_party/bin/libwgpu_native.dylib" "$app/Contents/Frameworks/"
mkdir "$tmp/icon.iconset"
side=$(sips -g pixelHeight "$picture" | awk '/pixelHeight/{print $2}')
sips -c "$side" "$side" "$picture" --out "$tmp/square.png" >/dev/null
for s in 16 32 128 256 512; do
  sips -z $s $s "$tmp/square.png" --out "$tmp/icon.iconset/icon_${s}x${s}.png" >/dev/null
  sips -z $((s * 2)) $((s * 2)) "$tmp/square.png" --out "$tmp/icon.iconset/icon_${s}x${s}@2x.png" >/dev/null
done
iconutil -c icns "$tmp/icon.iconset" -o "$app/Contents/Resources/icon.icns"
cat > "$app/Contents/Info.plist" <<P
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
<key>CFBundleName</key><string>$name</string>
<key>CFBundleExecutable</key><string>$name</string>
<key>CFBundleIdentifier</key><string>$id</string>
<key>CFBundleIconFile</key><string>icon</string>
<key>CFBundlePackageType</key><string>APPL</string>
<key>CFBundleShortVersionString</key><string>0.1</string>
<key>CFBundleVersion</key><string>1</string>
<key>LSMinimumSystemVersion</key><string>11.0</string>
<key>NSHighResolutionCapable</key><true/>
</dict></plist>
P
xattr -cr "$app"
codesign --force -s - "$app/Contents/Frameworks/libwgpu_native.dylib"
codesign --force -s - "$app"
codesign --verify --deep --strict "$app"
ditto -c -k --keepParent "$app" "$out/$name.zip"
ls -la "$out"
