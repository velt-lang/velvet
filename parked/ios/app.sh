#!/usr/bin/env bash
# parked/ios/app.sh <program> <Name.app> <identifier>: an .app for the simulator, of a program built for it. Its Info.plist is play's, which
# names the class of the host's scene, with a name and an identifier of its own and no links. ASSETS=<folder>: the app's own files (the folder
# `assets` beside its package.velt), put beside the program, where `assets()` of velvet/files finds them.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
app=$2 name=$(basename "$2" .app)
mkdir "$app"
cp "$1" "$app/$name"
[ -z "${ASSETS:-}" ] || cp -R "$ASSETS" "$app/assets"
cp "$here/play/Info.plist" "$here/play/PrivacyInfo.xcprivacy" "$app/"
for pair in CFBundleIdentifier="$3" CFBundleName="$name" CFBundleExecutable="$name"; do
  plutil -replace "${pair%%=*}" -string "${pair#*=}" "$app/Info.plist"
done
plutil -remove CFBundleURLTypes "$app/Info.plist"
plutil -lint -s "$app/Info.plist"
codesign --force --sign - "$app"
du -sh "$app"
