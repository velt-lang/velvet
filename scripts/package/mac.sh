#!/usr/bin/env bash
# (internal) What scripts/package.sh makes on a Mac of a built program: <Title>.app, and a .dmg with it and a way to Applications.
# Signed for this purpose only ("ad hoc"): macOS asks whoever downloads it to allow it once. VELVET_SIGN names a Developer ID of
# the keychain; it is signed with that then, as Apple's notarization wants it, which is still to be asked for by hand.
set -euo pipefail
here=$root/scripts/package
source "$here/common.sh"
made=$out/$title-$version-macos-arm64
app_folder=$made/$title.app/Contents
picture=$source/apps/$app/icon.png

# macOS 11 is the first one for Apple's chips.
oldest=11
fits() {
  local asks strange
  asks=$(otool -l "$1" | awk '$1 == "minos" { print $2; exit }')
  [ "${asks%%.*}" -le $oldest ] || { echo "package: $1 needs macOS $asks, more than $oldest" >&2; exit 1; }
  # (The first line is the file.)
  strange=$(otool -L "$1" | sed '1d; s/^[[:space:]]*//; s/ (.*//' | grep -vE '^(/usr/lib/|/System/Library/)') || return 0
  echo "package: $1 needs libraries that a system may not have: $strange" >&2; exit 1
}
fits "$built"
names_no_folder "$built"

# (Apple's word for what the app is: only where the Info.plist is written here, below.)
[ -n "${written:-}" ] || case "$category" in
  music) kind=public.app-category.music ;;
  game) kind=public.app-category.games ;;
  developer) kind=public.app-category.developer-tools ;;
  utility) kind=public.app-category.utilities ;;
  *) echo "package: no such category: $category" >&2; exit 1 ;;
esac

if [ -e "$made" ]; then rm -r "$made"; fi
mkdir -p "$app_folder/MacOS" "$app_folder/Resources"
cp "$built" "$app_folder/MacOS/$name"
assets "$app_folder/Resources/assets"
strip -x "$app_folder/MacOS/$name" 2> /dev/null
licences "$app_folder/Resources/LICENCES.txt"
# Which copy of the app this is, where its plan wrote that (an app.config.velt): the program reads it among its files.
[ -z "${written:-}" ] || cp "$written/Contents/Resources/velvet-variant" "$app_folder/Resources/"

icons=$built.iconset
if [ -e "$icons" ]; then rm -r "$icons"; fi
mkdir "$icons"
for side in 16 32 128 256 512; do
  sips -z $side $side "$picture" --out "$icons/icon_${side}x$side.png" > /dev/null
  sips -z $((side * 2)) $((side * 2)) "$picture" --out "$icons/icon_${side}x$side@2x.png" > /dev/null
done
iconutil -c icns "$icons" -o "$app_folder/Resources/icon.icns"

# What it opens is left out: macOS tells a program of such a file by an event, which platform doesn't take yet.
# An app with an app.config.velt has its Info.plist from its plan ($written, packages/app); the rest is for one with an app.txt.
if [ -n "${written:-}" ]; then cp "$written/Contents/Info.plist" "$app_folder/Info.plist"; else
xml() { sed 's/&/\&amp;/g; s/</\&lt;/g' <<< "$1"; }
entry() { printf '<key>%s</key><string>%s</string>\n' "$1" "$(xml "$2")"; }
{
  echo '<?xml version="1.0" encoding="UTF-8"?>'
  echo '<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">'
  echo '<plist version="1.0"><dict>'
  entry CFBundleName "$title"
  entry CFBundleExecutable "$name"
  entry CFBundleIdentifier "$id"
  entry CFBundleIconFile icon
  entry CFBundlePackageType APPL
  entry CFBundleShortVersionString "$version"
  entry CFBundleVersion "$version"
  entry LSMinimumSystemVersion "$oldest.0"
  entry LSApplicationCategoryType "$kind"
  echo '<key>NSHighResolutionCapable</key><true/>'
  echo '</dict></plist>'
} > "$app_folder/Info.plist"; fi
plutil -lint -s "$app_folder/Info.plist"

xattr -cr "$made/$title.app"
how=(--force -s "${VELVET_SIGN:--}")
if [ -n "${VELVET_SIGN:-}" ]; then how+=(--options runtime --timestamp); fi
# (What it may ask a person for needs a right beside its sentence: the plan wrote both, or no file where there is none.)
if [ -n "${written:-}" ] && [ -f "$written/app.entitlements" ]; then how+=(--entitlements "$written/app.entitlements"); fi
codesign "${how[@]}" "$made/$title.app"
codesign --verify --deep --strict "$made/$title.app"

ln -s /Applications "$made/Applications"
if [ -e "$made.dmg" ]; then rm "$made.dmg"; fi
hdiutil create -quiet -volname "$title" -srcfolder "$made" -format UDZO "$made.dmg"
du -sh "$made" "$made.dmg"
