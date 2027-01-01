#!/usr/bin/env bash
# scripts/web/mutate-test.sh: mutate.sh tells a break that a test notices from one that none does, and from a run in which no test ran at all.
# It needs a browser ($BROWSER) and builds one small test of velvet/platform a few times: a minute or two.
set -uo pipefail
cd "$(dirname "$0")/../.."
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
bad=0
# <what it shows> <how its line begins> <0: all is well, 1: red> <the row, without its test>
is() {
  printf '%s | platform-plain.test.velt\n' "$4" > "$work/rows.txt"
  local said got
  said=$(WEB_ROWS=$work/rows.txt LIMIT=${LIMIT:-30} scripts/web/mutate.sh platform 2>&1); got=$?
  if [ $got = "$3" ] && grep -q "^$2 " <<<"$said"; then echo "ok   $1"; else echo "FAIL $1: exit $got: $said"; bad=1; fi
}
is "a break that a test notices" noticed 0 'packages/platform/src/web/input.mjs | page.mine ??= (e) => | page.mined ??= (e) =>'
is "a row that changes nothing is missed, and red" MISSED 1 'packages/platform/src/web/platform.mjs | const PAGE = 65536; | const PAGE = 65536;'
is "a run without any test is no proof, and red" UNRUN 1 'scripts/web-test.sh | cp "$here/apps/web/page/index.html" | cp "$here/apps/web/page/none.html"'
is "a row whose text is gone" STALE 1 'packages/platform/src/web/platform.mjs | const PAGE = 1; | const PAGE = 2;'
exit $bad
