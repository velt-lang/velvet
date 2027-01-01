#!/usr/bin/env bash
# Called by outside-test.sh --packages in place of its checkout trial. The caller
# owns the empty folder. Keep the selected toolchain and use no registry server.
set -euo pipefail
root=$1
top=$2
export VELT_REGISTRY="$top/registry"
export VELT_BUILD_CACHE="$top/cache"
readonly VELT_REGISTRY
mkdir "$VELT_REGISTRY" "$top/said" "$top/publish"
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
for name in reactive core web-html web-ssr web a11y layout threads wasm gpu platform text scene native; do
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

for name in caption root-label icons icons-web icons-native app; do
  copy_inputs "$root/scripts/outside/$name" "$top/$name" package.velt src wrong
  (
    cd "$top/$name"
    if grep -Eq 'registry:|path: |"workspace"' package.velt; then
      echo "outside: $name must use the directory registry alone"; exit 2
    fi
    step "install-$name" install
    if [ "$name" != app ]; then step "publish-$name" publish; fi
  )
done

cd "$top/app"
# All three entries must type check. The page has a type for the browser's
# root here. Running it in a browser is a later test.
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
cp src/{trip,page,server}.velt "$top/web-only/src/"
sed -E '/^  allowNative:/d; /^    "(icons\/native|velvet\/(gpu|scene|native))":/d' package.velt > "$top/web-only/package.velt"
cd "$top/web-only"
if grep -Eq 'allowNative|icons/native|velvet/(gpu|scene|native)' package.velt; then exit 2; fi
step web-only-install install
grep -Fq '"icons/web"' velt.lock.json || { echo "FAIL outside: icons/web missing from lock" >&2; exit 1; }
if grep -En '"(icons/native|velvet/(gpu|scene|native|platform|text))"' velt.lock.json; then
  echo "FAIL outside: a window dependency reached the web app" >&2
  exit 1
fi
step web-only-page check src/page.velt
step web-only-server run src/server.velt
grep -F 'server: kite and escaped caption' "$top/said/web-only-server.txt"
exit "$bad"
