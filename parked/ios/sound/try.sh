#!/usr/bin/env bash
# parked/ios/sound/try.sh <folder>: try.m as an .app for the simulator, silent. Of packages/sound/native/mac/device.c it takes the second half, the
# thread, the clock and the bell, which would be a file of their own for both systems.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
sound=$here/../../../packages/sound/native app=$1/Try.app
mkdir -p "$app"
{
  printf '#include <dispatch/dispatch.h>\n#include <pthread.h>\n#include <sched.h>\n#include <stdlib.h>\n#include <time.h>\n#include "device.h"\n'
  sed -n '/^typedef struct {$/,$p' "$sound/mac/device.c"
} > "$1/thread.c"
xcrun --sdk iphonesimulator clang -target arm64-apple-ios17.4-simulator -O2 -g -Wall -Wextra -Wno-unused-parameter -I"$sound" \
  "$here/try.m" "$here/device.m" "$1/thread.c" "$sound"/{output,mix,control,lower}.c \
  -framework UIKit -framework Foundation -framework AVFAudio -framework AudioToolbox -o "$app/try"
plutil -create xml1 "$app/Info.plist"
for pair in CFBundleIdentifier=dev.velvet.parked.try CFBundleName=Try CFBundleExecutable=try CFBundlePackageType=APPL CFBundleVersion=1 MinimumOSVersion=17.4; do
  plutil -insert "${pair%%=*}" -string "${pair#*=}" "$app/Info.plist"
done
scene='{"UIApplicationSupportsMultipleScenes":false,"UISceneConfigurations":{"UIWindowSceneSessionRoleApplication":[{"UISceneConfigurationName":"Main","UISceneDelegateClassName":"TrialScene"}]}}'
plutil -insert UIApplicationSceneManifest -json "$scene" "$app/Info.plist"
codesign --force --sign - "$app"
