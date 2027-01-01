#!/usr/bin/env bash
# Called by outside-test.sh --start: the app of docs/start.md, as somebody has it who begins. Velvet's packages and Velt's server are published to a
# folder of the trial's own and installed by version; then each step of the page is checked, and the server is run and asked. No registry server, nothing
# of the user's cache, no path into the checkout. (The window's step comes with outside-test.sh --packages, which publishes what a window needs.)
set -euo pipefail
root=$1
top=$2
export VELT_REGISTRY="$top/registry" VELT_BUILD_CACHE="$top/cache" VELT_HOME="$top/home"
readonly VELT_REGISTRY VELT_HOME
mkdir "$VELT_REGISTRY" "$VELT_HOME" "$top/said" "$top/publish"
[ -n "${VELT_PACKAGES:-}" ] || { echo "start: Velt's own packages aren't on this machine (scripts/framework-toolchain.sh fetches them)" >&2; exit 2; }

perl "$root/scripts/outside/guide.pl" "$root/docs/start.md"

step() {
  local log="$top/said/$1.txt"; shift
  if "$root/scripts/limit.pl" "${LIMIT:-900}" velt "$@" > "$log" 2>&1; then echo "ok   start: ${log##*/}"
  else echo "FAIL start: $log" >&2; tail -n 40 "$log" >&2; return 1; fi
}
copy_inputs() {
  local from=$1 to=$2; shift 2
  mkdir "$to"
  (cd "$from" && git ls-files -z -- "$@" | tar --null -T - -cf -) | tar -xf - -C "$to"
}
cd "$root"
version=$(sed -n 's/^  version: "\([^"]*\)",$/\1/p' velt.workspace.velt)
for name in reactive core web-html web-ssr web router web-router session rpc; do
  dest="$top/publish/$name"
  copy_inputs "$root/packages/$name" "$dest" package.velt src LICENSE LICENCE NOTICE
  (
    cd "$dest"
    sed -i.bak -e "s/\"workspace\"/\"$version\"/g" -e '/^  devDependencies: {.*},$/d' package.velt
    step "install-$name" install
    step "publish-$name" publish
  )
done
# Velt's server, which is in no registry before Velt 0.7.0: into the trial's own, as the app will find it then.
mkdir "$top/publish/http-server"
cp -R "$VELT_PACKAGES/http-server/package.velt" "$VELT_PACKAGES/http-server/src" "$top/publish/http-server/"
(cd "$top/publish/http-server" && step install-http-server install && step publish-http-server publish)

copy_inputs "$root/scripts/outside/start" "$top/books" package.velt src
cd "$top/books"
if grep -Eq 'registry:|path: |"workspace"' package.velt; then echo "start: the app must use the registry alone"; exit 2; fi
step install install
bad=0
for file in src/*.velt; do step "check-$(basename "$file" .velt)" check "$file" || bad=1; done
exit "$bad"
