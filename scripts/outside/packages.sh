#!/usr/bin/env bash
# Called by outside-test.sh --packages in place of its checkout trial. The caller
# owns the empty folder. Keep the selected toolchain and use no registry server.
set -euo pipefail
root=$1
top=$2
export VELT_REGISTRY="$top/registry"
export VELT_BUILD_CACHE="$top/cache"
# A home of its own: what is installed here, Velvet's packages by version among it, must not lie in the user's cache, where a later install
# by the same version would find it. (The compiler is found without it: its links lie beside the program.)
users="${VELT_HOME:-$HOME/.velt}/cache"
had=$(ls "$users" 2> /dev/null || true)
export VELT_HOME="$top/home"
readonly VELT_REGISTRY VELT_HOME
mkdir "$VELT_REGISTRY" "$VELT_HOME" "$top/said" "$top/publish"
case "$(uname -s)/$(uname -m)" in
  MINGW*/x86_64|MSYS*/x86_64) host=x86_64-pc-windows-msvc ;;
  Linux/x86_64) host=x86_64-unknown-linux-gnu ;;
  Darwin/arm64) host=aarch64-apple-darwin ;;
  *) echo "outside: no native packages for this host" >&2; exit 2 ;;
esac
parent=$top
while :; do
  for file in package.local.velt velt.workspace.velt; do
    [ ! -e "$parent/$file" ] || { echo "outside: found $parent/$file"; exit 2; }
  done
  above=$(dirname "$parent")
  [ "$above" != "$parent" ] || break
  parent=$above
done

# The guide for authors shows these packages: its code is theirs, line for line.
perl "$root/scripts/outside/guide.pl"

# One command at a time. Even a failed publish goes only to the new directory.
invoke() {
  [ "$VELT_REGISTRY" = "$top/registry" ] && [ -d "$VELT_REGISTRY" ] || exit 2
  "$root/scripts/limit.pl" "${LIMIT:-900}" velt "$@"
}
step() {
  local log="$top/said/$1.txt"; shift
  if invoke "$@" > "$log" 2>&1; then
    echo "ok   outside: ${log##*/}"
  else
    echo "FAIL outside: $log" >&2
    tail -n 40 "$log" >&2
    return 1
  fi
}
# Copy tracked inputs only, so neither the workspace nor a previous install
# supplies the app with packages. No local override, link or lock is copied.
copy_inputs() {
  local from=$1 to=$2; shift 2
  mkdir "$to"
  (cd "$from" && git ls-files -z -- "$@" | tar --null -T - -cf -) | tar -xf - -C "$to"
}
cd "$root"
(cd "$top" && step compiler --version)
version=$(sed -n 's/^  version: "\([^"]*\)",$/\1/p' velt.workspace.velt)
[[ $version =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]] || { echo "outside: missing workspace version"; exit 2; }

# Prepare independent publishers in dependency order. Only the current host
# needs a native library. Test-only dependencies stay in the checkout.
for name in reactive core headless web-html web-ssr web a11y layout threads wasm gpu app platform text scene native; do
  dest="$top/publish/$name"
  copy_inputs "$root/packages/$name" "$dest" package.velt src native LICENSE LICENCE NOTICE
  (
    cd "$dest"
    sed -i.bak -e "s/\"workspace\"/\"$version\"/g" \
      -e '/^  devDependencies: {.*},$/d' \
      -e "s/^    targets: \[.*\],$/    targets: [\"$host\"],/" package.velt
    if grep -Eq 'registry:|"workspace"|devDependencies:|path: ' package.velt; then
      echo "outside: check the manifest of $name before publishing"; exit 2
    fi
    case "$name" in
      platform|text|gpu) grep -Fq "targets: [\"$host\"]" package.velt || exit 2 ;;
    esac
    step "install-$name" install
    step "publish-$name" publish
  )
done

for name in caption root-label icons icons-web icons-native outlines outlines-web outlines-native picker app; do
  copy_inputs "$root/scripts/outside/$name" "$top/$name" package.velt src wrong tests
  (
    cd "$top/$name"
    if grep -Eq 'registry:|path: |"workspace"' package.velt; then
      echo "outside: $name must use the directory registry alone"; exit 2
    fi
    step "install-$name" install
    # A package's own tests run where it is written, before it is published: as its author would run them.
    if [ -d tests ]; then
      step "test-$name" test
      # A test that reads pixels is left out where there is no graphics card, and says so. Here there is one (the window's programs
      # below need it), so none may be left out: a way out that is taken without need hides what the test would say.
      if grep -F "skipped (no GPU)" "$top/said/test-$name.txt"; then
        echo "FAIL outside: $name left tests out for want of a graphics card" >&2; exit 1
      fi
    fi
    if [ "$name" != app ]; then
      step "publish-$name" publish
      # What is published is the manifest and the sources: a package's tests stay with its author.
      if find "$VELT_REGISTRY" -type d -name tests | grep .; then
        echo "FAIL outside: $name was published with its tests" >&2; exit 1
      fi
    fi
  )
done

cd "$top/app"
# All three entries must type check. The page has a type for the browser's
# root here; it runs in a browser further down.
bad=0
for entry in page server window; do
  if step "check-$entry" check "src/$entry.velt"; then
    case "$entry" in
      page) ;;
      server) step server run src/server.velt && grep -F 'server: kite and escaped caption' "$top/said/server.txt" || bad=1 ;;
      window) step window run src/window.velt && grep -F 'window: tinted kite and caption' "$top/said/window.txt" || bad=1 ;;
    esac
  else bad=1; fi
done

# The fourth package, written from the guide alone: slots, a model that may be null, a list of velvet/headless, on a server and in a window.
step picker-server run src/pick.velt && grep -F "picker: nothing, then the boat" "$top/said/picker-server.txt" || bad=1
step picker-window run src/pick-window.velt && grep -F "picker: the keys choose the boat" "$top/said/picker-window.txt" || bad=1

# Icons by their outlines, as a set of others' would come: path data read and covered, a picture in a page, a sharp and shared one in a window.
step outlines run src/outline.velt && grep -F "outlines: every command in both cases, the areas and the hole" "$top/said/outlines.txt" || bad=1
step outlines-server run src/outline-server.velt && grep -F "outlines: the ring as a picture of the page" "$top/said/outlines-server.txt" || bad=1
step outlines-window run src/outline-window.velt && grep -F "outlines: sharp at two scales, one picture for the same mark, none new for a colour" "$top/said/outlines-window.txt" || bad=1

step outlines-many run src/outline-many.velt && grep -F "come back after a full card and a lost one" "$top/said/outlines-many.txt" || bad=1

# A timeout, a failure in a dependency or a different error is never a pass.
for file in wrong/*.velt; do
  report="$top/said/${file##*/}.json"
  if invoke check "$file" --json > "$report" 2> "$report.err"; then
    echo "FAIL outside: $file was accepted"; bad=1
  elif [ "$?" -ge 124 ] || ! perl "$root/scripts/outside/refused.pl" "$file" "$report"; then
    echo "FAIL outside: $file failed for another reason"
    head -c 1500 "$report" "$report.err"; bad=1
  else echo "ok   outside: $file refused"; fi
done

# The same web entries without the window's dependencies or native permissions.
# Check the resolved graph too, in case an indirect dependency brings them back.
mkdir -p "$top/web-only/src"
cp src/{trip,page,server,pick,outline,outline-server}.velt "$top/web-only/src/"
sed -E '/^  allowNative:/d; /^    "((icons|outlines)\/native|velvet\/(gpu|scene|native|platform))":/d' package.velt > "$top/web-only/package.velt"
cd "$top/web-only"
if grep -Eq 'allowNative|icons/native|outlines/native|velvet/(gpu|scene|native|platform)' package.velt; then exit 2; fi
step web-only-install install
grep -Fq '"icons/web"' velt.lock.json || { echo "FAIL outside: icons/web missing from lock" >&2; exit 1; }
if grep -En '"((icons|outlines)/native|velvet/(gpu|scene|native|platform|text))"' velt.lock.json; then
  echo "FAIL outside: a window dependency reached the web app" >&2
  exit 1
fi
step web-only-page check src/page.velt
step web-only-server run src/server.velt
grep -F 'server: kite and escaped caption' "$top/said/web-only-server.txt"
# (The package without tags and its list of velvet/headless bring nothing of a window with them.)
step web-only-picker run src/pick.velt
grep -F 'picker: nothing, then the boat' "$top/said/web-only-picker.txt"
# (Nor do the outlines: what reads and covers path data is numbers alone, and the page's half a picture of the page.)
step web-only-outlines run src/outline.velt
step web-only-outlines-server run src/outline-server.velt
grep -F 'outlines: the ring as a picture of the page' "$top/said/web-only-outlines-server.txt"
# The page in a browser without a window: its script is made of the app's files and of the packages as they were installed here, and a press
# changes what two of them show. ($BROWSER: the browser; esbuild and typescript are those of the common apps.)
(bash "$root/scripts/quick.sh" tools) > "$top/said/page-tools.txt" 2>&1 || { echo "FAIL outside: the page's tools" >&2; tail -n 20 "$top/said/page-tools.txt" >&2; exit 1; }
if COMMON_NODE="$root/target/common/node" "$root/scripts/limit.pl" "${LIMIT:-900}" node "$root/scripts/outside/page.mjs" "$top/web-only" "$VELT_HOME/cache" "$top/page" > "$top/said/page.txt" 2>&1; then
  echo "ok   outside: page.txt"; grep '^page: ' "$top/said/page.txt"
else
  echo "FAIL outside: $top/said/page.txt" >&2; grep -v '^    at ' "$top/said/page.txt" | tail -n 20 | cut -c1-2000 >&2; bad=1
fi
if [ "$(ls "$users" 2> /dev/null || true)" != "$had" ]; then
  echo "FAIL outside: the trial left something in $users" >&2; bad=1
fi
[ -d "$VELT_HOME/cache/caption-1.0.0" ] || { echo "FAIL outside: the trial's own home has no package" >&2; bad=1; }
exit "$bad"
