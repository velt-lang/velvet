#!/usr/bin/env bash
# scripts/package/try-mac.sh <image .dmg>: whether a package runs: copied out of its image and started from another folder,
# without what a checkout sets, it opens a window. Then the same without each of its files: each time something must be missed.
# It shows a window on the screen for a moment, several times: ask who sits there. It sees that there is a window, not what is
# in it, as macOS shows one program another's windows only by its user's leave: somebody has to look at it once.
set -euo pipefail
[ $# = 1 ] && [ -f "$1" ] || { echo "usage: scripts/package/try-mac.sh <image .dmg>" >&2; exit 2; }
work=$(mktemp -d); image=$work/image
trap 'hdiutil detach -quiet "$image" 2> /dev/null || true; rm -rf "$work"' EXIT
mkdir "$image" "$work/somewhere" "$work/copy"
hdiutil attach -quiet -nobrowse -readonly -mountpoint "$image" "$1"
[ "$(readlink "$image/Applications")" = /Applications ] || { echo "FAIL the image has no way to Applications"; exit 1; }
bundle=$(cd "$image" && ls -d ./*.app); bundle=${bundle#./}
ditto "$image/$bundle" "$work/copy/$bundle"
app=$work/copy/$bundle

# window <pid>: whether that program has a window on the screen.
cat > "$work/window.c" << 'END'
#include <ApplicationServices/ApplicationServices.h>
#include <stdlib.h>
int main(int argc, char **argv) {
  int wanted = argc > 1 ? atoi(argv[1]) : 0, found = 0;
  CFArrayRef all = CGWindowListCopyWindowInfo(kCGWindowListOptionOnScreenOnly, kCGNullWindowID);
  for (CFIndex i = 0; all && i < CFArrayGetCount(all); i++) {
    CFNumberRef of = CFDictionaryGetValue(CFArrayGetValueAtIndex(all, i), kCGWindowOwnerPID);
    int pid = 0;
    if (of && CFNumberGetValue(of, kCFNumberIntType, &pid) && pid == wanted) found = 1;
  }
  return !found;
}
END
cc -o "$work/window" "$work/window.c" -framework ApplicationServices

told() { plutil -extract "$1" raw -o - "$app/Contents/Info.plist"; }
whole() {
  local of
  # (The signature last: it misses every file, and would hide whether these are looked for.)
  [ -s "$app/Contents/Info.plist" ] || { echo "no Info.plist"; return 1; }
  [ -s "$app/Contents/Resources/$(told CFBundleIconFile).icns" ] || { echo "no icon"; return 1; }
  for of in Velvet Velt wgpu-native; do grep -qsx "$of" "$app/Contents/Resources/LICENCES.txt" || { echo "no licence of $of"; return 1; }; done
  codesign --verify --deep --strict "$app" 2> /dev/null || { echo "its signature doesn't hold"; return 1; }
  runs
}
runs() {
  local it until
  (cd "$work/somewhere" && exec env -i HOME="$HOME" PATH=/usr/bin:/bin TMPDIR="${TMPDIR:-/tmp}" VELVET_SETTINGS=none \
    "$app/Contents/MacOS/$(told CFBundleExecutable)") > "$work/said" 2>&1 &
  it=$! until=$((SECONDS + 30))
  while kill -0 $it 2> /dev/null; do
    if "$work/window" $it; then kill $it; wait $it 2> /dev/null || true; return; fi
    if [ $SECONDS -ge $until ]; then kill $it; wait $it 2> /dev/null || true; echo "no window"; return 1; fi
    sleep 0.2
  done
  echo "it ended: $(head -c 300 "$work/said")"; return 1
}
bad=0
echo "$(basename "$1"):"
if why=$(whole); then echo "ok   it runs"; else echo "FAIL it runs: $why"; exit 1; fi
while read -r f; do
  mv "$app/$f" "$work/away"
  if why=$(whole 2>&1); then echo "FAIL nothing misses $f"; bad=1; else echo "ok   without $f: $why"; fi
  mv "$work/away" "$app/$f"
done < <(cd "$app" && find . -type f | sort)
# (The signature misses each file by itself; that the library is found beside the program and nowhere else is seen by this.)
mv "$app/Contents/Frameworks/libwgpu_native.dylib" "$work/away"
if why=$(runs); then echo "FAIL it runs without its library"; bad=1; else echo "ok   started without its library: $why"; fi
exit $bad
