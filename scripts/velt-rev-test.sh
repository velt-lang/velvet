#!/usr/bin/env bash
# scripts/velt-rev-test.sh: what velt-rev.pl refuses and what it lets be, in a small repository of its own.
set -uo pipefail
cd "$(dirname "$0")/.." || exit 1
check=$PWD/scripts/velt-rev.pl; bad=0
at=$(mktemp -d) || exit 1; trap 'rm -rf "$at"' EXIT
now=$(printf 'a%.0s' {1..40}); old=$(printf 'b%.0s' {1..40})
mkdir -p "$at/scripts" "$at/apps/one"
echo "commit=$now # a comment" > "$at/scripts/framework-toolchain.sh"
# <the code it ends with> <what is tried>
ends() {
  "$check" "$at" > "$at/said" 2>&1; local code=$?
  if [ $code = "$1" ]; then echo "ok   $2"; else echo "FAILED $2: ended with $code, not $1"; cat "$at/said"; bad=1; fi
}
# <manifest's commit> <asked for in the lock file> <found there> <the code it ends with> <what is tried>
try() {
  printf '    "velt/net/http/server": {\n      git: "https://github.com/velt-lang/velt",\n      rev: "%s",\n    },\n' "$1" > "$at/apps/one/package.velt"
  printf '      "source": "git+https://github.com/velt-lang/velt?rev=%s&path=packages/http-server#%s",\n' "$2" "$3" > "$at/velt.lock.json"
  ends "$4" "$5"
}
try "$now" "$now" "$now" 0 "all at the compiler's commit"
try "$old" "$now" "$now" 1 "a manifest at another"
try "$now" "$old" "$now" 1 "the lock file asks for another"
try "$now" "$now" "$old" 1 "the lock file has found another"
echo '    "other": { git: "https://github.com/somebody/other", rev: "'"$old"'" },' >> "$at/apps/one/package.velt"; printf '{}\n' > "$at/velt.lock.json"
ends 0 "another package's commit is its own"
printf 'nothing\n' > "$at/apps/one/package.velt"
ends 1 "nothing found, which would be green for ever"
exit $bad
