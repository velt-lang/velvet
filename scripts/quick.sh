#!/usr/bin/env bash
# scripts/quick.sh <reactive|core|web-html|web|web-ssr|router|web-router|native …>: the quick check of one of the framework's packages: its types, its tests, and the
# common apps on its target (common/README.md). It says what is red and where. Under 2 minutes on 4 cores, without network but for the first time,
# when it fetches two tools of the page's script. $APPS: only these common apps ("rows late"). $MODES: only these ways ("fresh takeover").
# $BROWSER: the Chromium to use. $WEB, $SERVER: another implementation than common/targets.txt says ("velvet <a folder>").
set -uo pipefail
cd "$(dirname "$0")/.."; source scripts/env.sh
root=$PWD; work=$root/target/common; mkdir -p "$work"
[ $# -gt 0 ] || { sed -n '2,3p' "$0"; exit 2; }
bad=0; begun=$SECONDS
step() { local name=$1 t=$SECONDS; shift; if "$@"; then echo "ok   $name $((SECONDS-t))s"; else echo "RED  $name $((SECONDS-t))s"; bad=1; return 1; fi; }
# The package and the folder of target $1.
# (No ${1^^}: a Mac has bash 3.2 alone.)
target() { local v; v=$(printf %s "$1" | tr a-z A-Z); [ -n "${!v:-}" ] && echo "${!v}" || sed -n "s/^$1 //p" common/targets.txt; }
# velt $1 in package $2, whose output is shown when it isn't well.
velt_in() {
  local log=$work/$1-$2.log
  (cd "packages/$2" && "$root/scripts/limit.pl" "${LIMIT:-90}" velt "$1") > "$log" 2>&1
  local code=$?
  if [ $code = 0 ]; then grep "test result" "$log" | sed 's/^/     /'; else grep -vE '^(ok|running) ' "$log" | head -60; fi
  return $code
}
# (Its second half is left out where Node itself reads names wrongly, and that is said.)
script_told() {
  local out code; out=$(node --test --test-reporter=spec packages/core/tests/script.test.mjs 2>&1); code=$?
  if [ $code = 0 ]; then sed -n 's/^﹣ \(.*\) ([^)]*) # /     SKIPPED \1: /p' <<< "$out"; else cut -c1-300 <<< "$out" | head -60; fi
  return $code
}
# esbuild and typescript, by the lock file's hashes.
tools() {
  export COMMON_NODE=$work/node
  mkdir -p "$COMMON_NODE"
  cmp -s common/page/package-lock.json "$COMMON_NODE/done" && return
  cp common/page/package.json common/page/package-lock.json "$COMMON_NODE/"
  (cd "$COMMON_NODE" && npm ci --silent --no-audit --no-fund --ignore-scripts) && cp common/page/package-lock.json "$COMMON_NODE/done"
}
# The tests of velvet/reactive/frame, on the page's signals.
signals() { local folder; read -r _ folder <<< "$(target web)"; tools && node common/page/signals.mjs "$folder"; }
# The router's tests, on the page's half of it, and what a released script has of it.
routes() { tools && node packages/router/browser/tests.mjs && node packages/router/browser/released.mjs; }
# The page's code against the types that apps are checked with, and its own tests, where it has them.
page_types() { local folder t; read -r _ folder <<< "$(target web)"; tools && for t in "$folder/types" "$folder/tests"; do [ ! -d "$t" ] || "$COMMON_NODE/node_modules/.bin/tsc" -p "$t" || return 1; done; }
page_tests() { local folder; read -r _ folder <<< "$(target web)"; tools && { [ ! -d "$folder/tests" ] || node "$folder/tests/run.mjs"; }; }
# The tags for tsc. (On Windows Python is called python; a python3 there may be one that only opens the shop.)
tags() { local py=python3; python3 -c '' 2> /dev/null || py=python; "$py" packages/web-html/for_tsc.py --check; }
# Random values of a style, as a server writes them.
styles() { tools && node common/page/styles.mjs; }
script() { local folder; read -r _ folder <<< "$(target web)"; tools && node common/page/build.mjs "$folder" "$work/apps.js"; }
# A program of the common apps: $1 its folder under target/common, $2 its main file in common/, $3 its target.
program() {
  local package folder; read -r package folder <<< "$(target "$3")"
  local to=$work/$1; mkdir -p "$to/src"
  node common/run/gather.mjs "$package" "$folder" "$to" "$2" && (cd "$to" && "$root/scripts/limit.pl" "${LIMIT:-90}" velt build -o "$work/$1.program")
}
apps() { local modes=${MODES:-$1}; SERVER=${2:-} MODES=${modes// /,} node common/page/run.mjs "$work/apps.js" ${APPS:-}; }
# (On a server alone $MODES says nothing.)
written() { SERVER=$1 MODES=written node common/page/run.mjs "$work/apps.js" ${APPS:-}; }
types() { tools && common/types/check.sh; }
rpc_types() { tools && common/types/rpc/check.sh; }
rpc_page() { tools && node --test --test-reporter=dot packages/rpc/tests/page.test.mjs; }
# The common apps' functions behind Velt's own web server, asked by hand. That server is one of Velt's packages, which scripts/framework-toolchain.sh fetches.
rpc_behind() {
  [ -n "${VELT_PACKAGES:-}" ] || { echo "     left out: Velt's own packages aren't on this machine (scripts/framework-toolchain.sh fetches them)"; return 0; }
  program listen server/listen.velt server && LISTEN=$work/listen.program node --test --test-reporter=dot common/run/listen.test.mjs
}
# The common apps in a window; those that call a server's function beside that server, where Velt's own web server is on this machine.
native_apps() {
  local run=(perl "$root/scripts/limit.pl" 60 "$work/native.program" common/apps ${APPS:-})
  [ -n "${VELT_PACKAGES:-}" ] || { "${run[@]}"; return; }
  program listen server/listen.velt server && node common/run/beside.mjs "$work/listen.program" "${run[@]}"
}
headless_page() { tools && node scripts/web/headless.mjs; }
use_page() { tools && node --test --test-reporter=dot packages/use/tests/page.test.mjs; }
many() { for t in 1 4; do VELT_THREADS=$t "$root/scripts/limit.pl" 30 "$work/many.program" || return 1; done; }
if [ "$1" = tools ]; then tools; exit; fi
for p in "$@"; do
  if [ -e "packages/$p/package.velt" ] && [ "$p" != native ]; then
    step "$p: types" velt_in check "$p"
    ! ls "packages/$p"/tests/*.test.velt > /dev/null 2>&1 || step "$p: tests" velt_in test "$p"
  fi
  case $p in
    web-html)
      step "web-html: the tags for tsc are up to date" tags
      step "web-html: styles in a browser" styles ;;
    web)
      step "web: the page's types" page_types
      step "web: the core's files take nothing of the page's" node packages/web/browser/sides.mjs
      step "web: its signals" signals
      step "web: the page's own tests" page_tests
      step "web: the apps' script" script &&
        step "web: the server's program" program server server/main.velt server &&
        step "web: the common apps" apps "fresh takeover early answered plain" "$work/server.program" ;;
    web-ssr)
      step "web-ssr: before the page's script is there" node packages/web-ssr/tests/early.test.mjs
      step "web-ssr: its program" program server server/main.velt server && step "web-ssr: the common apps" written "$work/server.program"
      step "web-ssr: the program for many" program many server/many.velt server && step "web-ssr: many requests at once" many ;;
    native)
      # (Not its tests: they take far longer. scripts/dev.sh test velvet/native.)
      step "native: the program of the common apps" program native native/main.velt native &&
        step "native: the common apps" native_apps ;;
    app) step "app: files an app writes, right and wrong" packages/app/tests/files/check.sh ;;
    use) step "use: a page's form" use_page ;;
    headless) step "headless: each component in a page" headless_page ;;
    native-router) step "native-router: the two halves of its page" node --test --test-reporter=dot packages/native-router/tests/halves.test.mjs ;;
    rpc)
      step "rpc: a page's calls" rpc_page
      step "rpc: the apps' functions behind Velt's own server" rpc_behind
      step "rpc: the types' promises" rpc_types ;;
    router)
      step "router: the page's half" routes
      step "router: requests leave nothing" velt run packages/router/tests/blocks.velt ;;
    core)
      step "core: a page reads what a server wrote" node --test --test-reporter=dot packages/core/tests/wire-page.test.mjs
      step "core: what a page's script is told" script_told
      step "core: requests leave nothing" velt run packages/core/tests/blocks.velt
      step "core: a component in itself" velt run packages/core/tests/self.velt
      step "core: the types' promises" types ;;
  esac
done
# (All packages at once: it takes two seconds, and a place that went has to leave the list in the same change.)
step "no new any" scripts/any.pl
# (A Mac has bash 3.2 alone, and its run comes last.)
step "scripts that an old bash reads" scripts/old-bash.sh
# (The check above takes the list as it is: a number raised by hand is seen only against what the list was. $ANY_SINCE: another commit.)
since=${ANY_SINCE:-origin/framework/next}
! git rev-parse -q --verify "$since^{commit}" > /dev/null 2>&1 || step "the list of any allows no more than at $since" scripts/any.pl --since "$since"
echo "$([ $bad = 0 ] && echo green || echo RED): $* in $((SECONDS-begun))s"
exit $bad
