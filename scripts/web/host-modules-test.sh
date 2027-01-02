#!/usr/bin/env bash
# scripts/web/host-modules-test.sh: what host-modules.pl refuses, in a small repository of its own.
set -uo pipefail
check=$(cd "$(dirname "$0")" && pwd)/host-modules.pl
work=$(mktemp -d) || exit 1; trap 'rm -rf "$work"' EXIT
at=$work/packages/a; mkdir -p "$at/src/web"; bad=0
# <name> <what it says, a pattern> <file> <a sed command that changes it>
is() {
  printf 'export const pkg = {\n  hostModules: { "velvet:a": "./src/web/a.mjs" },\n};\n' > "$at/package.velt"
  printf 'declare host("velvet:a") function one(): void;\ndeclare host("velvet:a") async function two(): Promise<void>;\n' > "$at/src/a.velt"
  printf 'export default function a() {\n  const imports = {\n    one() {},\n    two: async () => {},\n  };\n  return imports;\n}\n' > "$at/src/web/a.mjs"
  [ -z "${3:-}" ] || sed -i.was "$4" "$at/$3"
  local said; said=$(perl "$check" "$work" 2>&1)
  if grep -qE -- "$2" <<< "$said"; then echo "ok   $1"; else echo "FAIL $1: $said"; bad=1; fi
}
is "each has its own" '^2 functions'
is "one without its JavaScript is told" 'a.mjs lacks two$' src/web/a.mjs '/two/d'
is "one that nobody asks for is told" 'gives one, which nobody asks for$' src/a.velt '1d'
is "a module that the manifest doesn't name is told" "hostModules don't name it" package.velt '/hostModules/d'
is "a file that isn't there is told" "b.mjs isn't there" package.velt 's/a.mjs/b.mjs/'
is "a file that velt build can't take is told" 'has no default export' src/web/a.mjs 's/default //'
exit $bad
