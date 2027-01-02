#!/usr/bin/env bash
# scripts/android/app.sh <SDK> <Velt> <app> <folder> [<shown name>]: one of our apps (`hello`: apps/hello) as <folder>/<app>.apk, from nothing but
# this checkout. Needs a coming Velt: <Velt> is the folder of one that makes archives for Android (bin/velt, lib/targets/aarch64-linux-android).
# <SDK> has platforms/android-36, build-tools and ndk/29.0.14206865. And a JDK (17 or later), rustup, python3, a C compiler, curl, zip.
# ID: another id than the app says, to put a try where an earlier one of that id is. VELT_DOES: what this Velt does by itself already, of "numbers c crate" (tree.py).
# For a phone (arm64); ONLY=x86_64-linux-android for an emulator. All that is made lies in <folder>, outside this checkout: the libraries of others are used
# again the next time, and the app's own files are copied and built anew (stage.sh).
set -euo pipefail
[ $# -ge 4 ] && [ -x "$2/bin/velt" ] || { echo "usage: app.sh <SDK> <Velt's folder> <app> <folder> [<shown name>]" >&2; exit 2; }
here=$(cd "$(dirname "$0")" && pwd) sdk=$(cd "$1" && pwd) velt=$(cd "$2" && pwd) app=$3
step() { echo "app.sh: $1 ($SECONDS s)"; }

# (First of all: it looks whether there is such an app, before anything is made or removed.)
step "a copy of the repository, made ready"
export VELT_DOES=${VELT_DOES:-}
"$here/stage.sh" "$app" "$4"
out=$(cd "$4" && pwd -P)
label=${5:-$app} ndk=$sdk/ndk/29.0.14206865
export ONLY=${ONLY:-aarch64-linux-android} ANDROID_NDK_HOME=$ndk
case $ONLY in aarch64-linux-android) name=arm64-v8a ;; x86_64-linux-android) name=x86_64 ;; *) echo "app.sh: no processor $ONLY" >&2; exit 2 ;; esac

[ -f "$out/graphics/$ONLY/libwgpu_native.a" ] || { step "the graphics library"; "$here/graphics.sh" "$ndk" "$out/graphics"; }
[ -f "$out/text/$ONLY/libtext.a" ] || { step "FreeType and HarfBuzz"; "$here/text.sh" "$ndk" "$out/text"; }

step "$app, by $("$velt/bin/velt" --version)"
tree=$out/staged/tree program=$out/staged/program library=$out/staged/library objects=$out/staged/objects
mkdir "$program/$name"
unset VELT_TOOLCHAIN VELT_STD
(cd "$tree/apps/$app" && "$velt/bin/velt" install && "$velt/bin/velt" build --release --emit staticlib --target "$ONLY" -o "$objects/lib$app.a" src/main.velt)
mv "$objects/lib$app.a" "$program/$name/"

step "its library, with our C"
TEXT=$out/text "$here/library.sh" "$ndk" "$out/graphics" "$library" "$program"
step "the .apk"
# What the system knows of the app: its id, the name under its icon and the icon, from the app's app.config.velt where it has one (a line each,
# as they are written there); else the folder's name, the name given here, and no icon.
id=velvet.$app icon='' config=$tree/apps/$app/app.config.velt
said() { [ ! -f "$config" ] || sed -n "s/^ *$1: \"\([^\"]*\)\",\{0,1\}\$/\1/p" "$config" | head -1; }
[ -z "$(said id)" ] || id=$(said id)
id=${ID:-$id}
[ -z "$(said title)" ] || label=$(said title)
[ -z "$(said icon)" ] || icon=$tree/apps/$app/$(said icon)
[ -z "$icon" ] || [ -f "$icon" ] || { echo "app.sh: $config names an icon that isn't there: $icon" >&2; exit 1; }
# A name as XML has it in an attribute, and then as sed takes it for a replacement. (A first @ or ? would name a thing of Android's.)
named() { printf '%s' "$1" | sed -e 's/&/\&amp;/g' -e 's/</\&lt;/g' -e 's/"/\&quot;/g' -e "s/'/\\\\'/g" -e 's/^[@?]/\\&/' | sed -e 's/[\\&|]/\\&/g'; }
sed -e "s|@id@|$id|" -e "s|@library@|$app|" -e "s|@icon@|${icon:+ android:icon=\"@mipmap/icon\"}|" -e "s|@label@|$(named "$label")|" \
  "$here/AndroidManifest.xml" > "$out/AndroidManifest.xml"
"$here/pack.sh" "$sdk" "$out/AndroidManifest.xml" "$library" "$out/$app.apk" "$tree/apps/$app/assets" "$icon"
"$(ls -d "$sdk"/build-tools/* | sort -V | tail -1)/aapt2" dump badging "$out/$app.apk" | grep -E "^(package|application:|uses-permission|native-code)"
step "ready: $out/$app.apk"
