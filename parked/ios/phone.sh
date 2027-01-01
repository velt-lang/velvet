#!/usr/bin/env bash
# parked/ios/phone.sh <program> <folder> <identifier> <icon.png> [go [seconds]]: a program built for aarch64-apple-ios onto the one iPhone or iPad that
# is connected to this Mac ($ONLY: iPhone or iPad, when one of each is), signed with the Apple account that its user has put into Xcode.
# `go 0` installs and starts nothing: whoever holds the device opens it by its icon. (The end of a start from here ends the app.)
# $NAME: what the app is called under its icon (Hello when not said).
#
# Without `go` everything is made that needs neither account nor phone, and it ends there. With `go`, which is the user's to say:
#   1. Xcode's tools build device/Stub for the phone under the app's name, and for that make what is missing: a certificate and its key in this
#      Mac's keychain, the app's name and the phone in the account, a provisioning profile. The keychain may ask for the Mac's password.
#   2. The real program is signed with that certificate and profile (device.sh), installed, and started for some seconds; what it prints is shown.
# Of the account and the phone nothing is printed and nothing is kept: the team's and the phone's numbers stay in variables, what the tools say goes
# to files that are read only for their errors and removed at the end, and a name, an address or a number in an error is struck out.
set -euo pipefail
umask 077
here=$(cd "$(dirname "$0")" && pwd)
program=$1 folder=$2 id=$3 icon=$4 go=${5:-} seconds=${6:-20}
name=${NAME:-Hello} app=$folder/$name.app private=$folder/private
rm -rf "$app" "$private"
mkdir -p "$private"
trap 'rm -rf "$private"' EXIT

# What a tool said, without what names a person, an account or a device.
errors() {
  grep -iE 'error|fail|denied|requires|unable|cannot|could not|no profiles|no account|revoke|expired|maximum|limit|agreement|licen[cs]e|membership|not (been )?trusted|developer mode|locked' "$1" |
    sed -E -e 's/[[:alnum:]._%+-]+@[[:alnum:].-]+/<address>/g' -e 's/[0-9A-Fa-f]{8}-[0-9A-Fa-f]{4,16}(-[0-9A-Fa-f]{4}){0,3}(-[0-9A-Fa-f]{12})?/<number>/g' \
      -e 's/[0-9A-Fa-f]{24,40}/<number>/g' -e 's/\(([A-Z0-9]{10})\)/(<team>)/g' -e 's/(Apple Development|iPhone Developer): [^"(]*/\1: <name> /g' \
      -e "s/\"[^\"]*(iPhone|iPad)[^\"]*\"/<the device>/g" | sort -u | head -12
}

"$here/device.sh" "$program" "$app" "$id" "$icon"
xcodebuild -project "$here/device/Stub/Stub.xcodeproj" -scheme Stub -configuration Release -destination generic/platform=iOS \
  -derivedDataPath "$private/unsigned" PRODUCT_BUNDLE_IDENTIFIER="$id" CODE_SIGNING_ALLOWED=NO build >"$private/unsigned.txt" 2>&1 ||
  { echo "phone: the small project doesn't build:"; errors "$private/unsigned.txt"; exit 1; }
if [ "$go" != go ]; then
  echo "Ready up to the certificate: the app is whole, the small project builds. Nothing of an account or a phone was asked. Next: phone.sh … go"
  exit 0
fi

# --- The one phone that is connected, and the one free team in Xcode.
xcrun devicectl list devices --json-output "$private/devices.json" >/dev/null 2>&1
defaults export com.apple.dt.Xcode "$private/xcode.plist" 2>/dev/null || true
found=$(python3 -I - "$private" <<'PY'
import json, os, plistlib, sys
private = sys.argv[1]
devices = [d for d in json.load(open(private + "/devices.json")).get("result", {}).get("devices", [])
           if d.get("connectionProperties", {}).get("tunnelState") == "connected" and d.get("hardwareProperties", {}).get("platform") == "iOS"
           and d.get("hardwareProperties", {}).get("reality") == "physical"
           and os.environ.get("ONLY", d.get("hardwareProperties", {}).get("deviceType")) == d.get("hardwareProperties", {}).get("deviceType")]
if len(devices) != 1:
    sys.exit(f"phone: {len(devices)} devices are connected and unlocked; it takes exactly one (cable in, unlocked, trusted, prepared by Xcode). ONLY=iPhone or ONLY=iPad takes that kind alone")
d = devices[0]
if d.get("deviceProperties", {}).get("developerModeStatus") not in (None, "enabled"):
    sys.exit("phone: Developer Mode is off on the phone (Settings > Privacy & Security > Developer Mode)")
teams = []
try:
    accounts = plistlib.load(open(private + "/xcode.plist", "rb")).get("IDEProvisioningTeamByIdentifier", {})
    teams = [t for of_one in accounts.values() for t in of_one]
except OSError:
    pass
free = [t for t in teams if t.get("isFreeProvisioningTeam")]
if not teams:
    sys.exit("phone: no Apple account in Xcode (Xcode > Settings > Accounts)")
if len(free) != 1:
    sys.exit(f"phone: {len(free)} free teams among {len(teams)} in Xcode; it takes exactly one free one, so this is the user's to choose")
print(d["hardwareProperties"]["udid"], d["identifier"], free[0]["teamID"])
PY
) || { echo "$found"; exit 1; }
read -r udid device team <<<"$found"
rm -f "$private/devices.json" "$private/xcode.plist"

# --- 1. The certificate and the profile, by Xcode's own tools.
xcodebuild -project "$here/device/Stub/Stub.xcodeproj" -scheme Stub -configuration Release -destination "id=$udid" -derivedDataPath "$private/signed" \
  -allowProvisioningUpdates -allowProvisioningDeviceRegistration DEVELOPMENT_TEAM="$team" PRODUCT_BUNDLE_IDENTIFIER="$id" build >"$private/signed.txt" 2>&1 ||
  { echo "phone: Xcode's tools made no signed app. What they say (stop here, and ask before anything else is tried):"; errors "$private/signed.txt"; exit 1; }
stub=$private/signed/Build/Products/Release-iphoneos/Stub.app
[ -f "$stub/embedded.mobileprovision" ] || { echo "phone: the small app came without a profile"; exit 1; }
# Which certificate signed it, by the number of the certificate itself: no name is needed, and none is asked of the keychain.
codesign -d --extract-certificates="$private/cert" "$stub" 2>/dev/null
identity=$(shasum -a 1 "$private/cert0" | awk '{print toupper($1)}')

# --- 2. The real program: signed, installed, started.
rm -rf "$app"
"$here/device.sh" "$program" "$app" "$id" "$icon" "$identity" "$stub/embedded.mobileprovision" >"$private/sign.txt" 2>&1 ||
  { echo "phone: signing the program failed:"; errors "$private/sign.txt"; exit 1; }
rm -rf "$folder/$name.parts"
echo "signed"
xcrun devicectl device install app --device "$device" "$app" >"$private/install.txt" 2>&1 ||
  { echo "phone: the phone didn't take it:"; errors "$private/install.txt"; exit 1; }
echo "installed"
[ "$seconds" != 0 ] || { echo "not started, as asked"; exit 0; }
# (With a free account the phone's user first says that they trust their own certificate: Settings > General > VPN & Device Management.)
xcrun devicectl device process launch --device "$device" --terminate-existing --console "$id" >"$private/run.txt" 2>"$private/launch.txt" &
run=$!
sleep "$seconds"
if kill -0 "$run" 2>/dev/null; then
  echo "runs after $seconds s; what it printed:"
  kill "$run"
else
  echo "it ended within $seconds s, or never began:"
  errors "$private/launch.txt"
fi
wait "$run" 2>/dev/null || true
head -40 "$private/run.txt"
