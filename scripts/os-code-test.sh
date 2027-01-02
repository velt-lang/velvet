#!/usr/bin/env bash
# scripts/os-code-test.sh: os-code.sh passes what is in its place and finds what isn't, in a folder of its own.
set -uo pipefail
script=$(cd "$(dirname "$0")" && pwd)/os-code.sh
top=$(mktemp -d) || exit 1; trap 'rm -rf "$top"' EXIT
bad=0
# is <what> <system> <0: passes, 1: is found> <file> <its line>
is() {
  local at=$top/$((++n)) got=0; mkdir -p "$at/apps" "$at/packages/one/$(dirname "$4")"; printf '%s\n' "$5" > "$at/packages/one/$4"
  local said; said=$(cd "$at" && bash "$script" "$2"); got=$?
  # (What is found is named with its file.)
  if [ "$got" = "$3" ] && { [ "$3" = 0 ] || [[ $said == *"$4:1:"* ]]; }; then echo "ok   $1"; else echo "FAIL $1: $got, $said"; bad=1; fi
}
n=0
is "Linux' events in native/linux" linux 0 native/linux/a.c '#include <sys/eventfd.h>'
is "and in native/android, whose kernel is Linux" linux 0 native/android/a.c '#include <sys/eventfd.h>'
is "but in no folder of all systems" linux 1 native/common/a.c '#include <sys/eventfd.h>'
is "nor in the phones'" linux 1 native/phone/a.c '#include <sys/epoll.h>'
is "a Linux desktop's windows in native/linux" linux 0 native/linux/a.c '#include <X11/Xlib.h>'
is "not in native/android, which has none" linux 1 native/android/a.c '#include <X11/Xlib.h>'
is "nor its fonts" linux 1 native/android/a.h '#include <fontconfig/fontconfig.h>'
is "Apple's in native/mac" mac 0 native/mac/a.m '#import <Cocoa/Cocoa.h>'
is "and nowhere else" mac 1 native/common/a.m '#import <Cocoa/Cocoa.h>'
is "an iPhone's in native/ios" mac 0 native/ios/a.m '#import <UIKit/UIKit.h>'
is "what both have as well" mac 0 native/ios/a.m '#import <QuartzCore/QuartzCore.h>'
is "but not in the phones'" mac 1 native/phone/a.m '#import <UIKit/UIKit.h>'
is "nor a Mac's windows in native/ios" mac 1 native/ios/a.m '#import <Cocoa/Cocoa.h>'
is "Windows' in native/win" windows 0 native/win/a.c '#include <windows.h>'
is "and nowhere else, however it is written" windows 1 native/common/a.c '#include <Windows.h>'
exit $bad
