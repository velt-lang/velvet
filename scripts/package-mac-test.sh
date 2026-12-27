#!/usr/bin/env bash
# scripts/package-mac-test.sh: what scripts/package/mac.sh makes of a program and what it refuses, on every system: the program
# is made up, and so are macOS' own tools, which write down what they are asked. Then each of these things is taken out in a
# copy, and this test must notice it. (That a package runs: scripts/package/try-mac.sh.)
set -uo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
mkdir -p "$work/tools" "$work/out" "$work/root/scripts" "$work/source/third_party/bin" "$work/source/apps/one"
cp -R scripts/package "$work/root/scripts/"
echo '  allowNative: [],' > "$work/source/apps/one/package.velt"
cp LICENSE-MIT LICENSE-APACHE "$work/source/"; cp apps/hello/icon.png "$work/source/apps/one/"
sed -n 's/^version=//p' scripts/fetch-native.sh > "$work/source/third_party/bin/VERSION"
export ASKED=$work/asked
tool() { printf '#!/bin/sh\necho "%s $*" >> "$ASKED"\n%s\n' "$1" "$2" > "$work/tools/$1"; chmod 755 "$work/tools/$1"; }
# A program here is a text: its oldest system, and the library that it asks for.
tool otool 'case $1 in -l) echo "    minos $(sed -n 1p "$2")" ;; -L) printf "%s:\n\t/usr/lib/libSystem.B.dylib (x)\n\t%s (x)\n" "$2" "$(sed -n 2p "$2")" ;; esac'
tool sips 'echo picture > "$6"'
tool iconutil 'ls "$3" | wc -l > "$5"'
tool hdiutil 'for f; do :; done; echo image > "$f"'
for t in strip plutil xattr codesign; do tool $t ''; done

# packs <oldest macOS> <library> <text in it> [the graphics library's oldest] [VELVET_SIGN].
packs() {
  : > "$ASKED"
  printf '%s\n%s\n%s\n' "$1" "$2" "$3" > "$work/one"
  printf '%s\n@rpath/libwgpu_native.dylib\n' "${4:-11.0}" > "$work/source/third_party/bin/libwgpu_native.dylib"
  env PATH="$work/tools:$PATH" VELVET_SIGN="${5:-}" HOME=/home/somebody root="$work/root" source="$work/source" built="$work/one" \
    out="$work/out" app=one name=one version=1.2.3 about=One title="One & All" id=org.one.One category=music opens= \
    bash "$work/root/scripts/package/mac.sh" > "$work/said" 2>&1
  code=$?
}
is() {
  if [ $code = "$2" ] && grep -qE -- "$3" "$work/said"; then echo "ok   $1"; else echo "FAIL $1: exit $code, not $2"; cat "$work/said"; bad=1; fi
}
all() {
  bad=0
  local lib=/usr/lib/libobjc.A.dylib made="$work/out/One & All-1.2.3-macos-arm64"
  rm -rf "$made" "$made.dmg"
  packs 11.0 $lib ""; is "a good one is packed" 0 'macos-arm64.dmg'
  (cd "$made" && find . ! -type d | sort) 2>&1 | tr '\n' ' ' > "$work/said"
  is "with all its files" 0 '^\./Applications \./One & All.app/Contents/Frameworks/libwgpu_native.dylib .*Info.plist .*MacOS/one .*LICENCES.txt .*icon.icns $'
  cp "$made/One & All.app/Contents/Info.plist" "$work/said"
  is "it says its version" 0 '<key>CFBundleShortVersionString</key><string>1\.2\.3</string>'
  is "and its name, as XML wants it" 0 '<key>CFBundleName</key><string>One &amp; All</string>'
  is "and who it is" 0 '<key>CFBundleIdentifier</key><string>org.one.One</string>'
  cp "$made/One & All.app/Contents/Resources/icon.icns" "$work/said"; is "its icon has ten sizes" 0 '^ *10$'
  # The library first: the app's signature holds that of what is inside it.
  grep '^codesign --force' "$ASKED" | tr '\n' ' ' > "$work/said"; is "it is signed from the inside out" 0 '^[^ ]* --force -s - [^ ]*.*libwgpu_native.dylib codesign --force -s - .*All.app $'
  packs 11.0 $lib "" 11.0 "Developer ID"; cp "$ASKED" "$work/said"; is "with a name it is signed as Apple wants it" 0 '^codesign --force -s Developer ID --options runtime --timestamp .*All.app$'
  packs 14.0 $lib ""; is "one for newer systems isn't packed" 1 'needs macOS 14.0'
  packs 11.0 $lib "" 13.0; is "nor one whose graphics library is" 1 'libwgpu_native.dylib needs macOS 13.0'
  packs 11.0 /opt/homebrew/lib/libzstd.1.dylib ""; is "nor one with a library that may be missing" 1 'may not have: /opt/homebrew/lib/libzstd.1.dylib'
  packs 11.0 $lib "at /home/somebody/one.velt"; is "nor one that names a home folder" 1 'folder of this machine'
  return $bad
}
all || exit 1

missed=0
without() {
  local file=$work/root/scripts/package/$1
  cp "$file" "$work/kept"
  FROM=$2 TO=$3 perl -0pi -e '$n = s/\Q$ENV{FROM}\E/$ENV{TO}/; END { exit !$n }' "$file" || { echo "FAIL no \"$2\" in $1"; missed=1; }
  if all > "$work/all" 2>&1; then echo "FAIL nothing notices $1 without $2"; missed=1; else echo "ok   noticed: $1 without $2"; fi
  cp "$work/kept" "$file"
}
without mac.sh 'fits "$built"' ':'
without mac.sh 'fits "$source/' ': "$source/'
without mac.sh 'names_no_folder' ':'
without mac.sh 's/&/\&amp;/g; ' ''
without mac.sh ' 512; do' '; do'
without mac.sh 'how+=(--options runtime --timestamp)' ':'
without mac.sh 'codesign "${how[@]}" "$app_folder' ': "$app_folder'
without mac.sh 'ln -s /Applications' ': /Applications'
exit $missed
