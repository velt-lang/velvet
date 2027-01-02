#!/usr/bin/env bash
# scripts/outside/pack-web.sh <new folder>: that an app which has Velvet from a registry alone, and nothing of this repository, is packed for a
# browser, and how two versions of it lie on one server. The packages it needs are published to a registry in the folder; the app is
# scripts/outside/web-app, laid out beside it as somebody's own. Its release is built three times: a quarter of an hour. In Chromium ($BROWSER) the
# second version is then laid over the first while that is open.
# (`velt pack` needs a coming Velt. Until then the packer is built from its file, as it was installed, and told.mjs says what Velt would.)
# The folder stays, to be looked at.
set -euo pipefail
root=$(cd "$(dirname "$0")/../.." && pwd)
[ $# = 1 ] && [ ! -e "$1" ] || { echo "usage: scripts/outside/pack-web.sh <new folder>" >&2; exit 2; }
source "$root/scripts/env.sh"
mkdir "$1"; top=$(cd "$1" && pwd)
# (A home of its own, as in packages.sh: nothing of this is found by a later install.)
export VELT_REGISTRY="$top/registry" VELT_HOME="$top/home"
app=$top/words said=$top/said
mkdir "$VELT_REGISTRY" "$VELT_HOME" "$top/publish" "$said"
case "$(uname -s)/$(uname -m)" in
  MINGW*/x86_64|MSYS*/x86_64) host=x86_64-pc-windows-msvc ;;
  Linux/x86_64) host=x86_64-unknown-linux-gnu ;;
  Darwin/arm64) host=aarch64-apple-darwin ;;
  *) echo "pack-web: no native packages for this host" >&2; exit 2 ;;
esac
version=$(sed -n 's/^  version: "\([^"]*\)",$/\1/p' "$root/velt.workspace.velt")
bad=0
step() { # <name of the log> <command …>
  local log=$said/$1.txt; shift
  "$root/scripts/limit.pl" "${LIMIT:-1800}" "$@" > "$log" 2>&1 || { echo "FAIL ${log##*/}:"; tail -n 20 "$log"; exit 1; }
}
# is <name> <command …>: whether it goes well.
is() { local name=$1; shift; if "$@" > /dev/null 2>&1; then echo "ok   $name"; else echo "FAIL $name"; bad=1; fi; }

for name in reactive core a11y layout threads wasm gpu app platform text scene native files; do
  to=$top/publish/$name; mkdir "$to"
  (cd "$root/packages/$name" && git ls-files -z -- package.velt src native 'LICEN*' 'NOTICE*' 'COPYING*' | tar --null -T - -cf -) | tar -xf - -C "$to"
  ls "$to"/LICEN* > /dev/null 2>&1 || cp "$root/LICENSE-MIT" "$root/LICENSE-APACHE" "$to/"
  sed -i.bak -e "s/\"workspace\"/\"$version\"/g" -e '/^  devDependencies: {.*},$/d' -e '/^    prebuilt: {$/,/^    },$/d' -e "s/^    targets: \[.*\],$/    targets: [\"$host\"],/" "$to/package.velt"
  (cd "$to"; step "install-$name" velt install; step "publish-$name" velt publish)
done
echo "ok   Velvet's packages are published"

cp -R "$root/scripts/outside/web-app" "$app"; cp "$root/apps/hello/icon.png" "$app/"
echo "mine alone" > "$app/notes.txt"; echo no > "$app/assets/.hidden"
cd "$app"
step install velt install
packer=$(find "$VELT_HOME" -path '*/src/tools/pack.velt' | head -n 1)
[ -n "$packer" ] || { echo "FAIL velvet/app was installed without its packer"; exit 1; }
step packer velt build "$packer" -o "$top/pack"
node "$root/scripts/outside/told.mjs" "$app" "$top/told.json"; export VELT_TOOL_INFO="$top/told.json"
site=$app/target/web/store/site
step first "$top/pack" web; cp -R "$site" "$top/first"
is "an app from outside is packed for a browser" [ -f "$top/first/index.html" ]
(cd "$top/first" && find . -type f | grep -v '/hosts/' | sed 's/app-[0-9a-f]*/B/' | LC_ALL=C sort | tr '\n' ' ') > "$said/files.txt"
is "with the app's files and no other" grep -qx './B/assets.json ./B/assets/words.txt ./B/page.mjs ./B/page.mjs.br ./B/program.wasm ./B/program.wasm.br ./B/velt_modules.mjs ./B/velt_web.mjs ./B/velt_web.mjs.br ./LICENCES.txt ./app.webmanifest ./icon-180.png ./icon-192.png ./icon-512.png ./index.html ' "$said/files.txt"
step again "$top/pack" web
is "a second time it is the same, byte for byte" diff -r "$top/first" "$site"
echo "the second words" > "$app/assets/words.txt"
step second "$top/pack" web; cp -R "$site" "$top/second"

steps() { SECOND=$top/second ALONE=$1 LIMIT=${3:-30} node "$root/scripts/web/app-test.mjs" "$2" "$root/scripts/web/versions-steps.mjs"; }
cp -R "$top/first" "$top/server"
if steps 0 "$top/server" > "$said/versions.txt" 2>&1; then grep '^ok' "$said/versions.txt"; else cat "$said/versions.txt"; bad=1; fi
# Can this fail? Without the first one's own folder the open page has nothing to read.
cp -R "$top/first" "$top/alone"
if steps 1 "$top/alone" 10 > "$said/alone.txt" 2>&1; then echo "FAIL an open page read a file that was taken away"; bad=1
elif grep -q 'the page says: Error: files: assets/words.txt is no file that is there' "$said/alone.txt"; then echo "ok   without the first one's folder the open page says that its file isn't there"
else echo "FAIL the steps without the first one's folder ended for another reason:"; tail -n 20 "$said/alone.txt"; bad=1; fi
exit $bad
