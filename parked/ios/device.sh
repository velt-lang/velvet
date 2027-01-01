#!/usr/bin/env bash
# parked/ios/device.sh <program> <Name.app> <identifier> <icon.png> [<identity> <profile>]: an .app for an iPhone or iPad itself, of a program built
# for aarch64-apple-ios. Looks at the program first, then puts icon, launch screen and Info.plist beside it. Signed only when an identity and its
# provisioning profile are given: without them the folder is whole but no phone takes it. Nothing here asks an account or a keychain for
# anything; `codesign` does, when it is given the identity. ASSETS=<folder>: the app's own files, as app.sh puts them.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
program=$1 app=$2 id=$3 icon=$4 identity=${5:-} profile=${6:-}
name=$(basename "$app" .app) work=$(dirname "$app")/$(basename "$app" .app).parts
floor=17.4

# --- The program: for the phone's processor alone, for iOS from the floor on, and bound to nothing but what Apple hands out.
[ "$(lipo -archs "$program")" = arm64 ] || { echo "device: $program is not for arm64 alone"; exit 1; }
built=$(xcrun vtool -show-build "$program")
grep -q 'platform IOS$' <<<"$built" || { echo "device: $program is not built for iOS itself (the simulator's is another)"; exit 1; }
grep -q "minos $floor\$" <<<"$built" || { echo "device: $program doesn't start at iOS $floor"; exit 1; }
bound=$(otool -L "$program" | tail -n +2 | awk '{print $1}')
other=$(grep -v -e '^/System/Library/Frameworks/' -e '^/usr/lib/' <<<"$bound" || true)
[ -z "$other" ] || { echo "device: $program is bound to what no phone has:"; echo "$other"; exit 1; }

# --- The folder.
rm -rf "$work"
mkdir -p "$app" "$work/Assets.xcassets"
cp "$program" "$app/$name"
[ -z "${ASSETS:-}" ] || cp -R "$ASSETS" "$app/assets"
cp "$here/play/PrivacyInfo.xcprivacy" "$app/"
cp -R "$here/device/Assets.xcassets/" "$work/Assets.xcassets/"
xcrun clang -fobjc-arc -O1 "$here/device/opaque.m" -framework ImageIO -framework CoreGraphics -framework Foundation -o "$work/opaque"
"$work/opaque" "$icon" "$work/Assets.xcassets/AppIcon.appiconset/icon.png"
# (The catalogue's compiler writes the sizes a phone asks for, and says which lines the Info.plist needs for them.)
xcrun actool --compile "$app" --platform iphoneos --minimum-deployment-target "$floor" --target-device iphone --target-device ipad \
  --app-icon AppIcon --output-partial-info-plist "$work/icons.plist" --output-format human-readable-text --errors --warnings \
  "$work/Assets.xcassets" >"$work/actool.txt" || { cat "$work/actool.txt"; exit 1; }

plist=$app/Info.plist
cp "$here/play/Info.plist" "$plist"
for pair in CFBundleIdentifier="$id" CFBundleName="$name" CFBundleDisplayName="$name" CFBundleExecutable="$name" DTPlatformName=iphoneos \
  DTSDKName="iphoneos$(xcrun --sdk iphoneos --show-sdk-version)" DTPlatformVersion="$(xcrun --sdk iphoneos --show-sdk-version)"; do
  plutil -replace "${pair%%=*}" -string "${pair#*=}" "$plist"
done
plutil -remove CFBundleURLTypes "$plist"
plutil -replace CFBundleSupportedPlatforms -json '["iPhoneOS"]' "$plist"
plutil -replace LSRequiresIPhoneOS -bool YES "$plist"
# Until the app's first picture the system shows this colour, which is the page's own: no white flash.
plutil -replace UILaunchScreen -json '{"UIColorName":"LaunchBackground"}' "$plist"
/usr/libexec/PlistBuddy -c "Merge $work/icons.plist" "$plist"
plutil -lint -s "$plist" "$app/PrivacyInfo.xcprivacy"

# --- Signed, when there is something to sign with.
if [ -z "$identity" ] || [ -z "$profile" ]; then
  echo "A device build needs a matching provisioning profile. $app is whole and not signed: device.sh … <identity> <profile>"
  du -sh "$app"
  exit 0
fi
cp "$profile" "$app/embedded.mobileprovision"
# What the profile allows is what the app asks for: its own name with the team's, and that a debugger may look at it.
security cms -D -i "$profile" >"$work/profile.plist"
plutil -extract Entitlements xml1 -o "$work/entitlements.plist" "$work/profile.plist"
wanted=$(plutil -extract application-identifier raw "$work/entitlements.plist")
case "$wanted" in *."$id" | *.\*) ;; *) echo "device: the profile is for $wanted, not for $id"; exit 1 ;; esac
team=$(plutil -extract com\\.apple\\.developer\\.team-identifier raw "$work/entitlements.plist")
plutil -replace application-identifier -string "$team.$id" "$work/entitlements.plist"
codesign --force --sign "$identity" --entitlements "$work/entitlements.plist" --generate-entitlement-der "$app"
codesign --verify --strict "$app"
du -sh "$app"
