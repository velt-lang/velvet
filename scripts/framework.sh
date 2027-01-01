#!/usr/bin/env bash
# scripts/framework.sh [--breaks] [--budgets]: everything about the framework (velvet/core and its targets) in one run, for a cloud machine: format,
# layers, sizes, each package's quick check, the native target when its packages are here. --breaks: also that the tests can fail. --budgets: also
# what it costs (three minutes on a machine that does nothing else). The whole output is in target/common/framework.log.
set -uo pipefail
cd "$(dirname "$0")/.."; source scripts/env.sh
mkdir -p target/common; log=$PWD/target/common/framework.log; : > "$log"
bad=0
step() {
  local name=$1 out; shift
  out=$("$@" 2>&1); local code=$?
  printf '== %s\n%s\n' "$name" "$out" >> "$log"
  if [ $code = 0 ]; then echo "ok   $name"; else echo "RED  $name"; bad=1; grep -vE '^(ok|running|skipped) ' <<< "$out" | head -40 | cut -c1-300 | sed 's/^/     /'; fi
}
page_breaks() { scripts/quick.sh tools && COMMON_NODE=$PWD/target/common/node node common/breaks.mjs target/common; }
headless_breaks() { COMMON_NODE=$PWD/target/common/node node scripts/web/headless.mjs --breaks; }
ours=(); for p in reactive core use router rpc session headless web-html web web-ssr web-router native-router; do [ -d "packages/$p" ] && ours+=("packages/$p"); done
step format velt fmt "${ours[@]}" common apps/shop apps/shop-window apps/shelf apps/shelf-window --check
step "no cast to a function type" scripts/function-casts.pl
step "each break once" scripts/rows-once.pl
step "a server takes in no proxy" scripts/server-needs.pl
step "one commit for Velt" scripts/velt-rev.pl
[ ! -d apps/hello ] || step "an app takes in what it uses" scripts/app-needs.sh
# (In a sparse clone the packages that the table names aren't all here.)
[ ! -d packages/native ] || step "no new any in the packages" scripts/any.pl
[ ! -d packages/native ] || step "packages in their layers" scripts/layers.pl
[ ! -d packages/native ] || step "file sizes" scripts/file-sizes.pl
step "both readers of the steps" common/run/same-reader.sh
step "every page in one program" common/run/one-program.sh
for p in reactive core use router rpc session headless web-html web web-ssr web-router native-router; do step "$p" scripts/quick.sh "$p"; done
[ ! -d packages/native ] || step "native" env LIMIT="${LIMIT:-600}" scripts/quick.sh native
step "a server that listens, asked over HTTP" common/run/serving.sh
step "the shop" scripts/dev.sh test shop
step "the shop in a window" scripts/dev.sh test shop-window
[ ! -d apps/shelf ] || step "the shelf" scripts/dev.sh test shelf
[ ! -d apps/shelf ] || step "the shelf, in a browser without scripts" scripts/web/shelf-walk.sh
step "the shelf, in a window over its server" scripts/shelf-window-walk.sh
for what in "$@"; do
  case $what in
    --breaks) step "the common apps can fail" page_breaks; step "headless in a page can fail" headless_breaks; step "the packages' tests can fail" scripts/mutate.sh packages/core packages/router packages/web-ssr ;;
    --budgets) step "what it costs" scripts/budgets.sh; tail -n 40 "$log" | grep -E '^(ok|RED|LEFT)' | sed 's/^/     /' ;;
    *) echo "framework.sh: what is $what?"; exit 2 ;;
  esac
done
echo "$([ $bad = 0 ] && echo green || echo RED): the framework; the whole output is in target/common/framework.log"
exit $bad
