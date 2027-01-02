#!/usr/bin/env bash
# Called by outside-test.sh --start, and with a third word "full" by --full: the app of docs/start.md, or the one of docs/full-stack.md which goes on
# from it (scripts/outside/full, asked by full-page.mjs), as somebody has it who begins. Velvet's packages and Velt's server are published to a
# folder of the trial's own and installed by version; then each step of the page is checked, and the server is run and asked. No registry server, nothing
# of the user's cache, no path into the checkout. (The window's step comes with outside-test.sh --packages, which publishes what a window needs.)
set -euo pipefail
root=$1
top=$2
guide=${3:-start}
page=$([ "$guide" = start ] && echo docs/start.md || echo docs/full-stack.md)
export VELT_REGISTRY="$top/registry" VELT_BUILD_CACHE="$top/cache" VELT_HOME="$top/home"
readonly VELT_REGISTRY VELT_HOME
mkdir "$VELT_REGISTRY" "$VELT_HOME" "$top/said" "$top/publish"
[ -n "${VELT_PACKAGES:-}" ] || { echo "start: Velt's own packages aren't on this machine (scripts/framework-toolchain.sh fetches them)" >&2; exit 2; }

perl "$root/scripts/outside/guide.pl" "$root/$page"
# (README.md shows the component of the first step, which step 2 takes over in a page.)
[ "$guide" != start ] || diff <(awk '/^## / { on = $0 == "## And a page" } on && /^```/ { in_it = !in_it; next } on && in_it' "$root/README.md") \
  "$root/scripts/outside/start/1/src/count.velt" || { echo "start: README.md's page isn't scripts/outside/start/1/src/count.velt" >&2; exit 2; }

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
# With $WINDOW=1 also what a window needs, and step 5: its graphics library is built for this machine, which takes ten minutes more.
names="reactive core web-html web-ssr web router web-router session use rpc"
steps=$([ "$guide" = start ] && echo "1 2 3 4" || (cd "$root/scripts/outside/full" && ls | sort -n | tr '\n' ' '))
if [ -n "${WINDOW:-}" ]; then
  names="$names a11y layout threads wasm gpu app platform text scene native"; steps="$steps 5"
  case "$(uname -s)/$(uname -m)" in
    MINGW*/x86_64|MSYS*/x86_64) host=x86_64-pc-windows-msvc ;;
    Linux/x86_64) host=x86_64-unknown-linux-gnu ;;
    Darwin/arm64) host=aarch64-apple-darwin ;;
    *) echo "start: no window's packages for this machine" >&2; exit 2 ;;
  esac
fi
for name in $names; do
  dest="$top/publish/$name"
  copy_inputs "$root/packages/$name" "$dest" package.velt src native LICENSE LICENCE NOTICE
  (
    cd "$dest"
    sed -i.bak -e "s/\"workspace\"/\"$version\"/g" -e '/^  devDependencies: {.*},$/d' -e '/^    prebuilt: {$/,/^    },$/d' -e "s/^    targets: \[.*\],$/    targets: [\"${host:-}\"],/" package.velt
    step "install-$name" install
    step "publish-$name" publish
  )
done
# Velt's server, which is in no registry before Velt 0.7.0: into the trial's own, as the app will find it then.
mkdir "$top/publish/http-server"
cp -R "$VELT_PACKAGES/http-server/package.velt" "$VELT_PACKAGES/http-server/src" "$top/publish/http-server/"
(cd "$top/publish/http-server" && step install-http-server install && step publish-http-server publish)

(bash "$root/scripts/quick.sh" tools) > "$top/said/page-tools.txt" 2>&1 || { echo "FAIL start: the page's tools" >&2; tail -n 20 "$top/said/page-tools.txt" >&2; exit 1; }
# Each step of the page is an app by itself, in a folder of its own: installed by version, every file checked, and run.
one_step() {
  local n=$1 bad=0 file port
  copy_inputs "$root/scripts/outside/$guide/$n" "$top/step$n" package.velt src public tests
  cd "$top/step$n"
  if grep -Eq 'registry:|path: |"workspace"' package.velt; then echo "start: step $n must use the registry alone"; exit 2; fi
  step "$n-install" install
  for file in src/*.velt; do step "$n-check-$(basename "$file" .velt)" check "$file" || bad=1; done
  [ "$bad" = 0 ] || exit 1
  # (A step's own tests, where it has some.)
  [ ! -d tests ] || step "$n-test" test || exit 1
  if [ "$guide$n" = start1 ]; then
    step 1-run run src/main.velt && grep -qF '<button id="count">Pressed 0 times</button>' "$top/said/1-run.txt" || { echo "FAIL start: step 1 didn't write its button" >&2; exit 1; }
    exit 0
  fi
  if [ "$guide$n" = start5 ]; then
    # The window's half without a screen: what it shows is made, its button pressed, and the shared component counts.
    step 5-window run src/unseen.velt && grep -qF 'window: the shared component counted a press' "$top/said/5-window.txt" || { echo "FAIL start: step 5's window" >&2; tail -n 20 "$top/said/5-window.txt" >&2; bad=1; }
  fi
  # The server, at a port that is free here (the page says 3000; only this copy says another), and its page in a browser.
  port=$(node -e 'const s = require("node:net").createServer().listen(0, "127.0.0.1", () => { console.log(s.address().port); s.close(); })')
  sed -i.bak "s/3000/$port/g" src/server.velt
  step "$n-build" build src/server.velt -o "$top/step$n.program"
  if COMMON_NODE="$root/target/common/node" "$root/scripts/limit.pl" "${LIMIT:-900}" node "$root/scripts/outside/$guide-page.mjs" "$top/step$n" "$VELT_HOME/cache" "$top/step$n.program" "http://127.0.0.1:$port" "$n" > "$top/said/$n-page.txt" 2>&1; then
    echo "ok   start: $n-page.txt"; grep '^start: ' "$top/said/$n-page.txt"
  else
    echo "FAIL start: $top/said/$n-page.txt" >&2; grep -v '^    at ' "$top/said/$n-page.txt" | tail -n 20 | cut -c1-3000 >&2; bad=1
  fi
  exit "$bad"
}
# The steps know nothing of each other, so they run side by side, as many as limit.pl has places; what each said is shown in the page's order.
running=()
for n in $steps; do
  (one_step "$n") > "$top/said/step$n.txt" 2>&1 &
  running+=("$n:$!")
done
bad=0
for one in "${running[@]}"; do
  wait "${one#*:}" || bad=1
  cat "$top/said/step${one%%:*}.txt"
done
exit "$bad"
