#!/usr/bin/env bash
# scripts/web/engines.sh <firefox|webkit|a path> …: all that the framework has for a page, in other engines than Chromium: the page's own tests, the common apps, what a server's page is
# before its script comes, velvet/headless, a form's press, what a window in a page hears (velvet/platform), and the whole of apps/shelf, apps/shop and apps/cabins, each with and without scripts.
# Two and a half to four minutes for each, after the programs are built, and four for the window, whose tests are built anew. ATTACK=1: what attacks a server's page too (common/attack), which takes Firefox five minutes. What an engine's driver can't do is left out, and said (other-browsers.mjs).
# Firefox: $FIREFOX, Mozilla's own (https://www.mozilla.org/firefox/linux/). WebKit: apt-get install webkit2gtk-driver, and a screen (xvfb-run -a); it is no Safari.
set -uo pipefail
cd "$(dirname "$0")/../.."; source scripts/env.sh
[ $# -gt 0 ] || { sed -n '2,6p' "$0"; exit 2; }
root=$PWD; work=$root/target/common; bad=0
mkdir -p "$work"
scripts/quick.sh tools || exit 1
export COMMON_NODE=$work/node
read -r web folder <<< "$(sed -n 's/^web //p' common/targets.txt)"; read -r package server <<< "$(sed -n 's/^server //p' common/targets.txt)"
build() { (cd "$1" && "$root/scripts/limit.pl" "${LIMIT:-400}" velt build -o "$work/$2") > "$work/$2.log" 2>&1 || { tail -n 30 "$work/$2.log"; exit 1; }; }
node common/page/build.mjs "$folder" "$work/apps.js" > /dev/null || exit 1
mkdir -p "$work/server/src"; node common/run/gather.mjs "$package" "$server" "$work/server" server/main.velt || exit 1
build "$work/server" server.program; [ -z "${ATTACK:-}" ] || build common/attack attack.program; build apps/shelf shelf.program; build apps/shop shop-server; build apps/cabins cabins.program
node scripts/web/shelf-script.mjs "$work/shelf-files" > /dev/null || exit 1
node scripts/web/cabins-script.mjs "$work/cabins-files" > /dev/null || exit 1
step() {
  local name=$1 t=$SECONDS log; shift; log=$work/engine-${BROWSER##*/}-${name//[^a-z]/-}.log
  if "$root/scripts/limit.pl" "${LIMIT:-240}" "$@" > "$log" 2>&1; then echo "ok   ${BROWSER##*/}: $name $((SECONDS-t))s"; else echo "RED  ${BROWSER##*/}: $name $((SECONDS-t))s"; grep -A8 "^RED\|Error" "$log" | head -40 | cut -c1-300; bad=1; fi
  grep "^left out" "$log" | cut -c1-200 | sed 's/^/     /'
}
for engine in "$@"; do
  export BROWSER=$engine
  step "the driver does what it is told" node scripts/web/engines-test.mjs
  step "the page's own tests" node packages/web/browser/tests/run.mjs
  step "the common apps" env SERVER="$work/server.program" MODES=fresh,takeover,early,answered,plain node common/page/run.mjs "$work/apps.js"
  step "before the script is there" node packages/web-ssr/tests/early.test.mjs
  step "headless" node scripts/web/headless.mjs
  step "a form's press" node packages/use/tests/press.browser.mjs
  if [ -n "${ATTACK:-}" ]; then
    step "attacked" node common/attack/run.mjs "$work/attack.program"
    step "attacked under a policy" env ATTACK_NONCE=Tm9uY2VOb25jZQ== node common/attack/run.mjs "$work/attack.program" 7 0
  fi
  LIMIT=${LIMIT:-900} step "a window in a page" env -u LIMIT WEB_BROWSER_TEST=1 WEB_TEST_FILES="platform-*.test.velt" scripts/web-package-test.sh platform
  step "the shelf without scripts" node scripts/web/shelf-walk.mjs "$work/shelf.program"
  step "the shelf with its script" node scripts/web/shelf-walk.mjs "$work/shelf.program" "$work/shelf-files"
  [ "$engine" != webkit ] || step "the shelf by https" env SHELF_HTTPS=1 node scripts/web/shelf-walk.mjs "$work/shelf.program"
  step "the shop" env -C apps/shop -u SHOP_FILES BROWSER_FLAGS=--no-sandbox node "$root/scripts/web/shop-walk.mjs" "$work/shop-server"
  step "stillwater without scripts" node scripts/web/cabins-walk.mjs "$work/cabins.program" apps/cabins/public plain
  step "stillwater with its script" node scripts/web/cabins-walk.mjs "$work/cabins.program" "$work/cabins-files" scripted
done
[ $bad = 0 ] && echo "all green in $*" || echo "RED in $*"
exit $bad
