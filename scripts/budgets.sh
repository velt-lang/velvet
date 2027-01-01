#!/usr/bin/env bash
# scripts/budgets.sh [server] [workers] [page] [hello] [shelf]: what the framework costs, against common/budgets.txt; all when none is named. Each about a
# minute, one after the other, on a machine that does nothing else: workers, page and hello are times. $ROUNDS: of the page, 5. $WEB, $SERVER: as in quick.sh.
set -uo pipefail
cd "$(dirname "$0")/.."; source scripts/env.sh
root=$PWD; work=$root/target/common; bad=0
# (No ${1^^}: a Mac has bash 3.2 alone.)
target() { local v; v=$(printf %s "$1" | tr a-z A-Z); [ -n "${!v:-}" ] && echo "${!v}" || sed -n "s/^$1 //p" common/targets.txt; }
read -r package server <<< "$(target server)"; read -r _ web <<< "$(target web)"
mkdir -p "$work/bench"
[ $# -gt 0 ] || set -- server workers page hello shelf
for what in "$@"; do
  case $what in
    server)
      if ! command -v valgrind > /dev/null; then echo "LEFT OUT server: no valgrind here (apt-get install valgrind)"; bad=1; continue; fi
      node common/run/gather.mjs "$package" "$server" "$work/bench" bench/server.velt &&
        (cd "$work/bench" && velt build --release -o "$work/bench.program") && node common/bench/server.mjs "$work/bench.program" ;;
    workers)
      mkdir -p "$work/workers"
      node common/run/gather.mjs "$package" "$server" "$work/workers" bench/workers.velt &&
        (cd "$work/workers" && velt build --release -o "$work/workers.program") && VELT_THREADS=4 scripts/limit.pl 90 "$work/workers.program" ;;
    page) scripts/quick.sh tools && COMMON_NODE=$work/node ROUNDS=${ROUNDS:-5} node common/bench/page.mjs "$web" "$work" ;;
    hello) node common/bench/hello.mjs "$package" "$server" "$work" ;;
    shelf) scripts/quick.sh tools && COMMON_NODE=$work/node node scripts/web/shelf-script.mjs "$work/shelf-files" ;;
    *) echo "budgets.sh: what is $what?"; exit 2 ;;
  esac > "$work/budget-$what.json" || { echo "RED  $what: not measured"; bad=1; }
  node common/bench/budgets.mjs < "$work/budget-$what.json" || bad=1
done
exit $bad
