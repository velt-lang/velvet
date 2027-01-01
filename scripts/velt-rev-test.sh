#!/usr/bin/env bash
# scripts/velt-rev-test.sh: what velt-rev.pl refuses and what it lets be, in a small repository of its own.
set -uo pipefail
cd "$(dirname "$0")/.." || exit 1
check=$PWD/scripts/velt-rev.pl; bad=0
at=$(mktemp -d); trap 'rm -rf "$at"' EXIT
now=$(printf 'a%.0s' {1..40}); old=$(printf 'b%.0s' {1..40})
mkdir -p "$at/scripts" "$at/apps/one"
echo "commit=$now # a comment" > "$at/scripts/framework-toolchain.sh"
# <manifest's commit> <asked for in the lock file> <found there> <the code it ends with> <what is tried>
try() {
  printf '    "velt/net/http/server": {\n      git: "https://github.com/velt-lang/velt",\n      rev: "%s",\n    },\n' "$1" > "$at/apps/one/package.velt"
  printf '      "source": "git+https://github.com/velt-lang/velt?rev=%s&path=packages/http-server#%s",\n' "$2" "$3" > "$at/velt.lock.json"
  "$check" "$at" > "$at/said" 2>&1; local code=$?
  if [ $code = "$4" ]; then echo "ok   $5"; else echo "FAILED $5: ended with $code, not $4"; cat "$at/said"; bad=1; fi
}
try "$now" "$now" "$now" 0 "all at the compiler's commit"
try "$old" "$now" "$now" 1 "a manifest at another"
try "$now" "$old" "$now" 1 "the lock file asks for another"
try "$now" "$now" "$old" 1 "the lock file has found another"
exit $bad
