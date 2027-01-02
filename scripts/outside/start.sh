#!/usr/bin/env bash
# Called by outside-test.sh --start, and with a third word "full" by --full: the app of docs/start.md, or the one of docs/full-stack.md which goes on
# from it (scripts/outside/full, asked by full-page.mjs), as somebody has it who begins; with "window", by --window, that of docs/window.md, and with "game", by --game, that of docs/game.md. Velvet's packages and Velt's server are published to a
# folder of the trial's own and installed by version; then each step of the page is checked, and the server is run and asked. No registry server, nothing
# of the user's cache, no path into the checkout. (The window's step comes with outside-test.sh --packages, which publishes what a window needs.)
set -euo pipefail
root=$1
top=$2
guide=${3:-start}
case $guide in start) page=docs/start.md ;; full) page=docs/full-stack.md ;; window) page=docs/window.md; WINDOW=1 ;; game) page=docs/game.md; WINDOW=1 ;; esac
export VELT_REGISTRY="$top/registry" VELT_BUILD_CACHE="$top/cache" VELT_HOME="$top/home"
readonly VELT_REGISTRY VELT_HOME
# (Nor the public registry, whatever a package says, nor anybody's word for it.)
export VELT_DENY_DEFAULT_REGISTRY=1; unset VELT_REGISTRY_TOKEN
mkdir "$VELT_REGISTRY" "$VELT_HOME" "$top/said" "$top/publish"
[ -n "${VELT_PACKAGES:-}" ] || { echo "start: Velt's own packages aren't on this machine (scripts/framework-toolchain.sh fetches them)" >&2; exit 2; }

perl "$root/scripts/outside/guide.pl" "$root/$page"
# (README.md shows the component of the first step, which step 2 takes over in a page.)
[ "$guide" != start ] || diff <(awk '/^## / { on = $0 == "## And a page" } on && /^```/ { in_it = !in_it; next } on && in_it' "$root/README.md") \
  "$root/scripts/outside/start/1/src/count.velt" || { echo "start: README.md's page isn't scripts/outside/start/1/src/count.velt" >&2; exit 2; }
# (Who goes on in the folder of the step before has all that the next one needs. docs/full-stack.md goes on where the first hour's step 4 ends.)
(cd "$root" && perl scripts/outside/steps.pl "$page" "scripts/outside/$guide" $([ "$guide" != full ] || echo scripts/outside/start/4))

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
steps=$([ "$guide" = start ] && echo "1 2 3 4" || (cd "$root/scripts/outside/$guide" && ls | sort -n | tr '\n' ' '))
if [ -n "${WINDOW:-}" ]; then
  names="$names a11y layout threads wasm gpu app platform text scene native"
  if [ "$guide" = start ]; then steps="$steps 5"; else names="reactive core router session use rpc headless a11y layout threads wasm gpu app platform text scene native native-router kit"; fi
  # (A game has no element and no page.)
  if [ "$guide" = game ]; then names="app math threads fine files media gpu platform 3d physics ragdoll game figure sound"; fi
  case "$(uname -s)/$(uname -m)" in
    MINGW*/x86_64|MSYS*/x86_64) host=x86_64-pc-windows-msvc ;;
    Linux/x86_64) host=x86_64-unknown-linux-gnu ;;
    Darwin/arm64) host=aarch64-apple-darwin ;;
    *) echo "start: no window's packages for this machine" >&2; exit 2 ;;
  esac
fi
# Each as it lies here, without what only this repository has; then Velt's server, which is in no registry before Velt 0.7.0.
for name in $names; do
  dest="$top/publish/$name"
  copy_inputs "$root/packages/$name" "$dest" package.velt src native 'LICEN*' 'NOTICE*' 'COPYING*'
  ls "$dest"/LICEN* > /dev/null 2>&1 || cp "$root/LICENSE-MIT" "$root/LICENSE-APACHE" "$dest/"
  sed -i.bak -e "s/\"workspace\"/\"$version\"/g" -e '/^    prebuilt: {$/,/^    },$/d' -e "s/^    targets: \[.*\],$/    targets: [\"${host:-}\"],/" "$dest/package.velt"
  perl -0pi -e 's/^  devDependencies: \{.*?\},\n//ms' "$dest/package.velt"
done
mkdir "$top/publish/http-server"
cp -R "$VELT_PACKAGES/http-server/package.velt" "$VELT_PACKAGES/http-server/src" "$top/publish/http-server/"
cp "$VELT_PACKAGES"/../LICENSE-* "$top/publish/http-server/" 2> /dev/null || echo "start: Velt's licence isn't beside its packages" >&2
# Before anything is installed or published: nothing says another registry than the trial's, or another place for a package; neither one of them nor a
# file in a folder above, which velt would read too.
perl "$root/scripts/publish/no-other-registry.pl" "$top/publish" || { echo "start: nothing was published" >&2; exit 2; }
for it in "$top"/publish/*/package.velt; do
  # (Outside of a comment that has its line for itself.)
  if grep -Ev '^ *//' "$it" | grep -E '"workspace"|devDependencies|(path|git): '; then echo "start: $it names a place of its own for packages. Nothing was published" >&2; exit 2; fi
done
above=$top
while :; do
  for it in package.local.velt velt.workspace.velt package.velt; do
    [ ! -e "$above/$it" ] || { echo "start: $above/$it would count for the trial. Nothing was published" >&2; exit 2; }
  done
  next=$(dirname "$above"); [ "$next" != "$above" ] || break; above=$next
done
for name in $names http-server; do
  (cd "$top/publish/$name" && step "install-$name" install && step "publish-$name" publish)
done

[ "$guide" = window ] || [ "$guide" = game ] || (bash "$root/scripts/quick.sh" tools) > "$top/said/page-tools.txt" 2>&1 || { echo "FAIL start: the page's tools" >&2; tail -n 20 "$top/said/page-tools.txt" >&2; exit 1; }
free_port() { node -e 'const s = require("node:net").createServer().listen(0, "127.0.0.1", () => { console.log(s.address().port); s.close(); })'; }
# What a step of docs/window.md is asked beside its tests, in its folder: the window without a screen over its server, and without one; and the last one is packed.
# What a step has started and is still there: ended with it, however it ends.
server='' walk=''
ends() {
  local it
  for it in $server $walk; do kill "$it" 2> /dev/null || true; wait "$it" 2> /dev/null || true; done
  server='' walk=''
}
# <file> <begin of a line> <process> <seconds>: waits until the file has that line; not when the process has ended, nor longer.
says() {
  local until=$((SECONDS + $4))
  until grep -q "^$2" "$1" 2> /dev/null; do
    if ! kill -0 "$3" 2> /dev/null || [ $SECONDS -ge $until ]; then echo "FAIL start: $1 never said \"$2\"" >&2; tail -n 20 "$1" >&2; return 1; fi
    sleep 0.1
  done
}
# <n> <a word>: the server of step n, until it listens. What it says is in a file of its own each time: an earlier one's word isn't taken for its.
serves() {
  local log="$top/said/$1-serves-$2.txt"
  [ ! -e "$log" ] || { echo "FAIL start: $log is there already" >&2; return 1; }
  # (3 is the way to the window that waits for a word: in here it would stay open.)
  "$top/step$1.server" > "$log" 2>&1 3>&- & server=$!
  says "$log" "books: " "$server" "${READY:-60}"
}
window_step() {
  local n=$1 port bad=0 said=$top/said/$1-walked.txt
  if [ -d tools ]; then
    port=$(free_port)
    sed -i.bak "s/3000/$port/g" src/server.velt
    export BOOKS="http://127.0.0.1:$port"
    step "$n-server" build src/server.velt -o "$top/step$n.server" || return 1
    step "$n-walk" build tools/walk.velt -o "$top/step$n.walk" || return 1
    serves "$n" first || return 1
    "$root/scripts/limit.pl" 120 "$top/step$n.walk" > "$said" 2>&1 || bad=1
    ends
    # And once more without a server: it is started when the window has said that there is none, and the walk is told so by a line.
    mkfifo "$top/step$n.up"
    "$root/scripts/limit.pl" 120 "$top/step$n.walk" later < "$top/step$n.up" > "$said.later" 2>&1 & walk=$!
    exec 3> "$top/step$n.up"
    says "$said.later" "window: nobody is there" "$walk" 900 && serves "$n" later && echo "now" >&3 || bad=1
    exec 3>&-
    # (Told or not, it ends: without the line it has nothing to wait for.)
    wait "$walk" || bad=1
    walk=''
    ends
    cat "$said.later" >> "$said"
    if [ "$bad" = 0 ]; then echo "ok   start: $n-walked.txt"; else echo "FAIL start: $said" >&2; tail -n 20 "$said" >&2; fi
  fi
  if [ -f app.config.velt ] && [ "$(uname -s)" = Linux ]; then bash "$root/scripts/outside/pack-window.sh" "$root" "$top" "$n" || bad=1; fi
  return "$bad"
}
# <n>: the game of step n is started, and draws its window: on a screen in memory, where there is one.
game_step() {
  local n=$1 said=$top/said/$1-shown.txt
  step "$n-build" build -o "$top/step$n.game" || return 1
  if ! command -v xvfb-run > /dev/null; then echo "note start: $n-shown.txt: built, but not started: there is no xvfb-run here"; return; fi
  mkdir "$top/screen$n"
  if env -u WAYLAND_DISPLAY "$root/scripts/limit.pl" 120 xvfb-run -a -s "-screen 0 1000x640x24 -fbdir $top/screen$n" \
    bash "$root/scripts/outside/shown.sh" "$top/step$n.game" "$top/screen$n" > "$said" 2>&1; then echo "ok   start: $n-shown.txt"
  else echo "FAIL start: $said" >&2; tail -n 20 "$said" >&2; return 1; fi
}
# <n> <port>: the step's app as it goes onto a server: its own files built for release, in a folder with what the page says goes along and nothing else.
on_a_server() {
  local n=$1 port=$2 to=$top/server$1 said=$top/said/$1-server.txt
  mkdir "$to" "$top/keys$n"
  step "$n-release" build --release src/server.velt && cp target/velt/server "$to/books" && cp -R public page.js "$to/" || return 1
  openssl req -x509 -newkey rsa:2048 -nodes -days 2 -subj /CN=localhost -keyout "$top/keys$n/key.pem" -out "$top/keys$n/cert.pem" 2> /dev/null || { echo "FAIL start: no certificate" >&2; return 1; }
  if "$root/scripts/limit.pl" 180 node "$root/scripts/outside/full-server.mjs" "$to" "$port" "$top/keys$n" deploy > "$said" 2>&1; then echo "ok   start: $n-server.txt"; grep '^start: ' "$said"
  else echo "FAIL start: $said" >&2; tail -n 20 "$said" | cut -c1-3000 >&2; return 1; fi
}
# Each step of the page is an app by itself, in a folder of its own: installed by version, every file checked, and run.
one_step() {
  local n=$1 bad=0 file port
  trap ends EXIT; trap 'exit 143' TERM
  copy_inputs "$root/scripts/outside/$guide/$n" "$top/step$n" package.velt src public tests tools deploy app.config.velt icon.png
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
  if [ "$guide" = window ]; then window_step "$n"; exit $?; fi
  if [ "$guide" = game ]; then game_step "$n"; exit $?; fi
  # The server, at a port that is free here (the page says 3000; only this copy says another), and its page in a browser.
  port=$(free_port)
  for file in src/server.velt src/known.velt; do [ ! -f "$file" ] || sed -i.bak "s/3000/$port/g" "$file"; done
  step "$n-build" build src/server.velt -o "$top/step$n.program"
  if COMMON_NODE="$root/target/common/node" "$root/scripts/limit.pl" "${LIMIT:-900}" node "$root/scripts/outside/$guide-page.mjs" "$top/step$n" "$VELT_HOME/cache" "$top/step$n.program" "http://127.0.0.1:$port" "$n" > "$top/said/$n-page.txt" 2>&1; then
    echo "ok   start: $n-page.txt"; grep '^start: ' "$top/said/$n-page.txt"
  else
    echo "FAIL start: $top/said/$n-page.txt" >&2; grep -v '^    at ' "$top/said/$n-page.txt" | tail -n 20 | cut -c1-3000 >&2; bad=1
  fi
  if [ "$bad" = 0 ] && [ -d deploy ]; then on_a_server "$n" "$port" || bad=1; fi
  exit "$bad"
}
# The steps know nothing of each other, so they run side by side, as many as limit.pl has places; what each said is shown in the page's order.
running=()
# (Whoever stops the trial stops all that it started, before its folder goes.)
stop_all() { local it; for it in $(pgrep -P "$1" 2> /dev/null); do stop_all "$it"; done; kill "$1" 2> /dev/null || true; }
trap 'for one in ${running[@]+"${running[@]}"}; do stop_all "${one#*:}"; done; wait; exit 143' INT TERM
for n in $steps; do
  (one_step "$n") > "$top/said/step$n.txt" 2>&1 &
  running+=("$n:$!")
done
bad=0
while [ ${#running[@]} -gt 0 ]; do
  one=${running[0]}
  wait "${one#*:}" || bad=1
  # (Its number may be another program's from now on.)
  running=("${running[@]:1}")
  cat "$top/said/step${one%%:*}.txt"
done
exit "$bad"
