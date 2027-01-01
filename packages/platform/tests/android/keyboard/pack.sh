#!/usr/bin/env bash
# packages/platform/tests/android/keyboard/pack.sh <SDK> <file.apk>: the keyboard for tries, for an emulator. Then: adb install, and
# adb shell "ime enable velvet.keyboard/.Keyboard; ime set velvet.keyboard/.Keyboard"
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd); sdk=$1 apk=$2
platform=$sdk/platforms/android-36/android.jar tools=$(ls -d "$sdk"/build-tools/* | sort -V | tail -1)
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
mkdir "$work/classes"
javac -nowarn --release 17 -cp "$platform" -d "$work/classes" "$here"/java/velvet/keyboard/*.java
"$tools/d8" --release --min-api 29 --lib "$platform" --output "$work" $(find "$work/classes" -name '*.class')
"$tools/aapt2" compile --dir "$here/res" -o "$work/res.zip"
"$tools/aapt2" link --manifest "$here/AndroidManifest.xml" -I "$platform" -o "$work/plain.apk" "$work/res.zip"
(cd "$work" && zip -q -X plain.apk classes.dex)
"$tools/zipalign" -f 4 "$work/plain.apk" "$work/aligned.apk"
key=$(dirname "$apk")/tries.keystore
[ -f "$key" ] || keytool -genkeypair -keystore "$key" -storepass android -alias tries -keyalg EC -groupname secp256r1 \
  -validity 10000 -dname "CN=Android Debug" >/dev/null 2>&1
"$tools/apksigner" sign --min-sdk-version 29 --ks "$key" --ks-pass pass:android --out "$apk" "$work/aligned.apk"
