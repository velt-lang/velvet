#!/usr/bin/env bash
# scripts/android/pack.sh <SDK> <AndroidManifest.xml> <folder with arm64-v8a and/or x86_64> <new file.apk>: the host and an app's libraries
# as an .apk that installs, by the SDK's own tools alone: no Gradle, nothing of AndroidX. It takes a JDK (17 or later), zip,
# platforms/android-36 and build-tools. Signed with a key for tries, made on the spot beside the .apk and good for nothing else;
# KEYSTORE names another (its password in the file KEYSTORE_PASSWORD_FILE).
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
[ $# -ge 4 ] && [ $# -le 6 ] || { echo "usage: pack.sh <SDK> <AndroidManifest.xml> <folder of libraries> <file.apk> [<the app's assets> [<icon.png>]]" >&2; exit 2; }
sdk=$1 manifest=$2 libraries=$3 apk=$4 assets=${5:-} icon=${6:-}
platform=$sdk/platforms/android-36/android.jar
tools=$(ls -d "$sdk"/build-tools/* | sort -V | tail -1)
strip=$(ls "$sdk"/ndk/*/toolchains/llvm/prebuilt/*/bin/llvm-strip 2>/dev/null | tail -1)
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT

# 1. The host: Java to classes, classes to Android's own form.
mkdir "$work/classes" "$work/apk"
javac -nowarn --release 17 -cp "$platform" -d "$work/classes" "$here"/../../packages/platform/native/android/java/velvet/host/*.java
"$tools/d8" --release --min-api 29 --lib "$platform" --output "$work/apk" $(find "$work/classes" -name '*.class')
# 2. The manifest in Android's binary form, and the icon it names as @mipmap/icon, one picture for every screen. (The app's name in more
# languages would be compiled and linked here too.)
flat=()
if [ -n "$icon" ]; then
  mkdir -p "$work/res/mipmap-xxxhdpi" "$work/flat" && cp "$icon" "$work/res/mipmap-xxxhdpi/icon.png"
  "$tools/aapt2" compile "$work/res/mipmap-xxxhdpi/icon.png" -o "$work/flat"
  flat=("$work/flat"/*.flat)
fi
"$tools/aapt2" link --manifest "$manifest" -I "$platform" -o "$work/plain.apk" ${flat[@]+"${flat[@]}"}
# 3. The libraries and the classes beside it. Stored as they are: the system maps them out of the .apk without unpacking.
for from in "$libraries"/*/; do
  name=$(basename "$from")
  mkdir -p "$work/apk/lib/$name"
  for so in "$from"*.so; do
    if [ -n "$strip" ]; then "$strip" --strip-unneeded -o "$work/apk/lib/$name/$(basename "$so")" "$so"
    else cp "$so" "$work/apk/lib/$name/"; fi
  done
done
(cd "$work/apk" && zip -q -X -0 -r "$work/plain.apk" lib && zip -q -X "$work/plain.apk" classes.dex)
# The app's own files, as they are too: `assets()` of velvet/files reads each where it lies in the .apk (packages/files/src/stored.velt),
# and one that is packed smaller it refuses.
if [ -n "$assets" ] && [ -d "$assets" ]; then
  mkdir "$work/own" && "$here/assets.sh" "$assets" "$work/own/assets"
  (cd "$work/own" && zip -q -X -0 -r "$work/plain.apk" assets)
fi
# 4. Each library at a multiple of 16 KB in the file, as pages of that size want it.
"$tools/zipalign" -P 16 -f 4 "$work/plain.apk" "$work/aligned.apk"
"$tools/zipalign" -c -P 16 4 "$work/aligned.apk"
# 5. Signed, last of all: nothing may change after it.
if [ -n "${KEYSTORE:-}" ]; then
  key=$KEYSTORE word=file:$KEYSTORE_PASSWORD_FILE
else
  key=$(dirname "$apk")/tries.keystore word=pass:android
  [ -f "$key" ] || keytool -genkeypair -keystore "$key" -storepass android -alias tries -keyalg EC -groupname secp256r1 \
    -validity 10000 -dname "CN=Android Debug" >/dev/null 2>&1
fi
"$tools/apksigner" sign --min-sdk-version 29 --ks "$key" --ks-pass "$word" --out "$apk" "$work/aligned.apk"
"$tools/apksigner" verify --min-sdk-version 29 "$apk"
# (Looked at once more: a signer that lays the libraries at another place, for smaller pages, would undo step 4 without a word.)
"$tools/zipalign" -c -P 16 4 "$apk" || { echo "pack.sh: signed, and no longer laid out for pages of 16 KB: take newer build-tools than $tools" >&2; exit 1; }
ls -l "$apk"
