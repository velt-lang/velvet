#!/usr/bin/env bash
# scripts/asks-system-test.sh [file]: what asks-system.pl refuses and what it lets be, in a small repository of its own.
# `file`: another asks-system.pl to look at.
set -uo pipefail
cd "$(dirname "$0")/.."; check=$PWD/scripts/asks-system.pl
[ $# = 0 ] || check=$(cd "$(dirname "$1")" && pwd)/${1##*/}
work=$(mktemp -d) || exit 1; trap 'rm -rf "$work"' EXIT
cd "$work" && mkdir -p packages/{platform,native,kit}/src packages/kit/tests apps/shop/src || exit 1
bad=0
# <name> <the line it names, '' for nothing at all> <file> <its text>
is() {
  printf '%s\n' "$4" > "$3"
  perl "$check" . > out.log 2>&1; local got=$?
  if { [ -z "$2" ] && [ $got = 0 ] && [ ! -s out.log ]; } || { [ -n "$2" ] && [ $got = 1 ] && [ "$(wc -l < out.log)" -eq 1 ] && grep -qF "$3:$2: " out.log; }; then echo "ok   $1"
  else echo "FAIL $1: exit $got"; cat out.log; bad=1; fi
  rm "$3"
}
is "an app that asks the platform is refused" 2 apps/shop/src/a.velt $'const a = 1;\nconst mac = systemName() === "mac";'
is "an app that asks its window" 1 apps/shop/src/a.tsx 'const mac = useWindow().systemBuiltFor === "mac";'
is "one that takes it out of the window" 1 apps/shop/src/a.velt 'const { systemBuiltFor } = win;'
is "another file of the kit" 1 packages/kit/src/button.velt 'const own = win.systemBuiltFor;'
is "another file of native" 1 packages/native/src/scroll.velt 'const n = unsafe { c.vui_built_for() };'
is "one that plays another outside of a test" 1 apps/shop/src/a.velt 'systemNameForTest("ios");'
is "the provider's file is let be" '' packages/kit/src/adapt.velt 'switch (win.systemBuiltFor) {}'
is "the window's too" '' packages/native/src/app-window.velt 'return systemName();'
is "the platform itself" '' packages/platform/src/a.velt 'export function systemName(): System {}'
is "a test" '' packages/kit/tests/a.velt 'systemNameForTest("ios");'
is "a comment" '' packages/kit/src/a.velt $'/**\n * Never `win.systemBuiltFor`.\n */\n// nor systemName()'
is "another name" '' apps/shop/src/a.velt 'const s = plan.system; const systemNames = [house.builtFor];'
exit $bad
