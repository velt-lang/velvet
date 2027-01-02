#!/usr/bin/env bash
# scripts/server-needs-test.sh: what server-needs.pl refuses and what it lets be, in a small repository of its own.
set -uo pipefail
cd "$(dirname "$0")/.."; check=$PWD/scripts/server-needs.pl
work=$(mktemp -d) || exit 1; trap 'rm -rf "$work"' EXIT
cd "$work" && mkdir -p packages/{core,web,reactive}/src || exit 1
bad=0
# <package> <its name> <more of its package.velt>
package() { printf 'export const pkg: Package = {\n  name: "%s",\n%s\n};\n' "$2" "${3:-}" > "packages/$1/package.velt"; }
package core velvet/core
package reactive velvet/reactive
package web velvet/web '  imports: { "#half": { browser: "./src/both.velt", default: "./src/server.velt" } },'
echo 'export const live = (it: any) => new Proxy(it, {});' > packages/reactive/src/object.velt
echo 'export const look = 1;' > packages/reactive/src/contents.velt
echo '// No new Proxy here.' > packages/reactive/src/cells.velt
echo 'export { live } from "velvet/reactive/object";' > packages/web/src/both.velt
echo 'export const live = null;' > packages/web/src/server.velt
echo 'export { live } from "#half";' > packages/web/src/lib.velt
# <name> <what it says, '' for nothing at all> <the text of packages/core/src/lib.velt>
is() {
  printf '%s\n' "$3" > packages/core/src/lib.velt
  perl "$check" . > out.log 2>&1; local got=$?
  if { [ -z "$2" ] && [ $got = 0 ] && [ ! -s out.log ]; } || { [ -n "$2" ] && [ $got != 0 ] && grep -qF -- "$2" out.log; }; then echo "ok   $1"
  else echo "FAIL $1: exit $got"; cat out.log; bad=1; fi
}
is "a page's half and a word in a comment are let be" '' 'import { cell } from "velvet/reactive/cells";'
echo 'import { live } from "velvet/reactive/object";' > packages/core/src/a.velt
is "a proxy is refused, and the way to it told" 'core/src/lib.velt -> packages/core/src/a.velt -> packages/reactive/src/object.velt' 'import "./a";'
is "so is what is only given on" 'packages/reactive/src/object.velt' $'export {\n  live,\n} from "velvet/reactive/object";'
is "so is the comparing" 'packages/reactive/src/contents.velt' 'import { look } from "velvet/reactive/contents";'
is "a type alone is let be" '' 'import type { Live } from "velvet/reactive/object";'
is "one of Velt's own is let be" '' 'import { spawn } from "velt/task";'
echo 'import { live } from "velvet/reactive/object";' > packages/core/src/shared.ts
is "the way goes on through a .ts file" 'core/src/lib.velt -> packages/core/src/shared.ts -> packages/reactive/src/object.velt' 'import "./shared";'
is "a file that isn't there is no silence" 'there is no' 'import "./gone";'
exit $bad
