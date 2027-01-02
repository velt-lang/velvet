#!/usr/bin/env bash
# scripts/outside/asks.sh <new folder>: what a package may ask of an app, and the app's answer, where both have Velvet from a registry alone. The
# package `microphones` has C of its own and wishes for the microphone; the app `hears` is packed with its reason, with `false`, and with no word.
# No microphone is opened and nobody is asked anything: they are counted. A few minutes. The folder stays, to be looked at.
# LAID=1, on Linux: for a Velt without its own linker, whose programs the packer refuses as they need this machine's system. The program is then built for
# this machine and the plan's files are laid beside it, as the packer does it; the archive itself isn't tried.
# (As in pack-web.sh the packer is built from its file, and told.mjs says what a coming Velt would.)
set -euo pipefail
root=$(cd "$(dirname "$0")/../.." && pwd)
[ $# = 1 ] && [ ! -e "$1" ] || { echo "usage: scripts/outside/asks.sh <new folder>" >&2; exit 2; }
source "$root/scripts/env.sh"
mkdir "$1"; top=$(cd "$1" && pwd)
case "$(uname -s)/$(uname -m)" in
  MINGW*/x86_64|MSYS*/x86_64) host=x86_64-pc-windows-msvc system=windows top=$(cygpath -m "$top") root=$(cygpath -m "$root") ;;
  Linux/x86_64) host=x86_64-unknown-linux-gnu system=linux ;;
  Darwin/arm64) host=aarch64-apple-darwin system=mac ;;
  *) echo "asks: no native packages for this host" >&2; exit 2 ;;
esac
# (A home of its own, as in packages.sh: nothing of this is found by a later install.)
export VELT_REGISTRY="$top/registry" VELT_HOME="$top/home"
said=$top/said app=$top/hears
mkdir "$VELT_REGISTRY" "$VELT_HOME" "$top/publish" "$said"
version=$(sed -n 's/^  version: "\([^"]*\)",$/\1/p' "$root/velt.workspace.velt")
bad=0
step() { # <name of the log> <command …>
  local log=$said/$1.txt; shift
  "$root/scripts/limit.pl" "${LIMIT:-900}" "$@" > "$log" 2>&1 || { echo "FAIL ${log##*/}:"; tail -n 20 "$log"; exit 1; }
}
# says <name> <log> <text>: whether the log has it.
says() { if grep -qF -- "$3" "$said/$2.txt"; then echo "ok   $1"; else echo "FAIL $1:"; tail -n 20 "$said/$2.txt"; bad=1; fi; }

publish() { # <name> <folder it comes from>
  local to=$top/publish/$1; mkdir "$to"
  (cd "$2" && git ls-files -z -- package.velt src native 'LICEN*' 'NOTICE*' 'COPYING*' | tar --null -T - -cf -) | tar -xf - -C "$to"
  ls "$to"/LICEN* > /dev/null 2>&1 || cp "$root/LICENSE-MIT" "$root/LICENSE-APACHE" "$to/"
  # (Ready-made libraries are of a release, which this one isn't: the C is built here, as in packages.sh.)
  sed -i.bak -e "s/\"workspace\"/\"$version\"/g" -e '/^  devDependencies: {.*},$/d' -e '/^    prebuilt: {$/,/^    },$/d' -e "s/^    targets: \[.*\],$/    targets: [\"$host\"],/" "$to/package.velt"
  (cd "$to"; step "install-$1" velt install; step "publish-$1" velt publish)
}
publish app "$root/packages/app"; publish platform "$root/packages/platform"; publish microphones "$root/scripts/outside/microphones"

mkdir "$app"; (cd "$root/scripts/outside/hears" && git ls-files -z | tar --null -T - -cf -) | tar -xf - -C "$app"; cp "$root/apps/hello/icon.png" "$app/"
cd "$app"
step install velt install
packer=$(find "$VELT_HOME" -path '*/src/tools/pack.velt' | head -n 1)
[ -n "$packer" ] || { echo "FAIL velvet/app was installed without its packer"; exit 1; }
step packer velt build "$packer" -o "$top/pack"
node "$root/scripts/outside/told.mjs" "$app" "$top/told.json"; export VELT_TOOL_INFO="$top/told.json"

# answer <what stands for the app's reason in app.config.velt>
cp app.config.velt "$top/config"
answer() { sed "s|^  permissions: .*|$1|" "$top/config" > app.config.velt; }
# packed <name>: packs the app, lays it out as somebody has it who unpacks it, and starts it there.
packed() {
  local out=$top/$1 made; mkdir "$out"
  if [ -n "${LAID:-}" ]; then
    step "pack-$1" velt run "$root/packages/app/tools/velvet-files.velt" -- "$app" linux --out "$out" \
      --needs "hears -> microphones=$top/publish/microphones/src/app.needs.velt" --needs "hears -> velvet/app=$top/publish/app/src/app.needs.velt" \
      --needs "hears -> microphones -> velvet/platform=$top/publish/platform/src/app.needs.velt"
    [ -f "$top/built" ] || step build velt build --release -o "$top/built"
    mkdir "$out/bin"; cp "$top/built" "$out/bin/hears"; step "$1" "$out/bin/hears"
    return
  fi
  step "pack-$1" "$top/pack"
  case $system in
    linux) tar -xzf target/linux/store/*.tar.gz -C "$out"; made=$(echo "$out"/*/bin/hears) ;;
    windows) (cd "$out" && powershell -NoProfile -Command "Expand-Archive -Path '$(echo "$app"/target/windows/store/*.zip)' -DestinationPath .") > /dev/null; made=$(echo "$out"/*/Hears.exe) ;;
    mac) hdiutil attach -quiet -nobrowse -readonly -mountpoint "$out/image" target/mac/store/*.dmg; cp -R "$out/image/Hears.app" "$out/"; hdiutil detach -quiet "$out/image"; made=$out/Hears.app/Contents/MacOS/hears ;;
  esac
  step "$1" "$made"
}

packed yes
says "with the app's reason the package counts" yes "hears: a button to record, and "
if [ $system = mac ]; then
  codesign -d --entitlements - --xml "$top/yes/Hears.app" > "$said/rights.txt" 2>&1; says "and the app is signed with the right" rights com.apple.security.device.audio-input
  plutil -p "$top/yes/Hears.app/Contents/Info.plist" > "$said/plist.txt"; says "and has the sentence" plist "To record what you say on a note."
fi
answer '  permissions: { microphone: false },'
packed no
says "with false it says that there is none to use" no "hears: no button to record"
step started velt run
says "but where nobody packed it, as while it is written, it counts" started "hears: a button to record, and "
answer ''
if "$top/pack" > "$said/silent.txt" 2>&1; then echo "FAIL an app that says nothing was packed"; bad=1; fi
says "with no word it isn't packed, and who asks is named" silent "hears -> microphones/src/app.needs.velt:1"
says "and what to write" silent "Missing app.config.velt permissions.microphone."
exit $bad
