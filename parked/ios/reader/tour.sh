#!/usr/bin/env bash
# parked/ios/reader/tour.sh <Gallery.app> <identifier> <folder> [<simulator>]: the gallery, packed by app.sh, taken the way a screen reader takes it
# (tour.m, put into the app from outside) in a simulator that is booted already. Prints the tour's lines; fails when a step did, or when
# the tour didn't come to its end in time.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
app=$1 id=$2 out=$3 device=${4:-booted}
mkdir -p "$out"
xcrun --sdk iphonesimulator clang -fobjc-arc -Wall -Wextra -target arm64-apple-ios17.4-simulator -dynamiclib \
  -framework UIKit -framework Foundation -framework CoreGraphics "$here/tour.m" -o "$out/tour.dylib"
xcrun simctl install "$device" "$app"
xcrun simctl terminate "$device" "$id" 2>/dev/null || true
# (The app's lines come by the console alone; the launch stays until the app is ended below.)
SIMCTL_CHILD_DYLD_INSERT_LIBRARIES=$out/tour.dylib xcrun simctl launch --console-pty "$device" "$id" </dev/null >"$out/tour.log" 2>&1 &
deadline=$((SECONDS + 90))
until grep -q '^reader: [0-9]* steps' "$out/tour.log"; do
  [ $SECONDS -lt $deadline ] || break
  sleep 0.5
done
xcrun simctl terminate "$device" "$id" || true
wait
tr -d '\r' <"$out/tour.log" >"$out/tour.txt"
grep '^reader:' "$out/tour.txt" || true
grep -q '^reader: [0-9]* steps, 0 failed$' "$out/tour.txt" || { echo "reader: the tour failed, or didn't come to its end"; exit 1; }
