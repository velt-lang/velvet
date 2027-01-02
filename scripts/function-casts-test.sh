#!/usr/bin/env bash
# scripts/function-casts-test.sh [file]: what function-casts.pl refuses and what it lets be, in a small repository of its own.
# `file`: another function-casts.pl to look at.
set -uo pipefail
cd "$(dirname "$0")/.."; check=$PWD/scripts/function-casts.pl
[ $# = 0 ] || check=$(cd "$(dirname "$1")" && pwd)/${1##*/}
work=$(mktemp -d) || exit 1; trap 'rm -rf "$work"' EXIT
cd "$work" && mkdir -p packages/{core,web-ssr,kit}/src packages/core/tests packages/core/browser || exit 1
bad=0
# <name> <the line it names, '' for nothing at all> <file> <its text>
is() {
  printf '%s\n' "$4" > "$3"
  perl "$check" . > out.log 2>&1; local got=$?
  if { [ -z "$2" ] && [ $got = 0 ] && [ ! -s out.log ]; } || { [ -n "$2" ] && [ $got = 1 ] && [ "$(wc -l < out.log)" -eq 1 ] && grep -qF "$3:$2: " out.log; }; then echo "ok   $1"
  else echo "FAIL $1: exit $got"; cat out.log; bad=1; fi
  rm "$3"
}
F=packages/core/src/a.velt
is "a cast to a function type is refused" 2 $F $'const a = 1;\nconst f = given.model as () => string;'
is "with parameters and brackets around it" 1 $F 'const f = (x as ((a: i64, b: (c: i64) => bool) => void) | null);'
is "over two lines" 1 $F $'const f = x as\n  (a: i64) => void;'
is "with a type parameter" 1 $F 'const f = x as <T>(a: T) => T;'
is "to a name of one" 2 $F $'type Fn = (a: i64) => void;\nconst f = x as Fn;'
is "to a name of one with a type parameter" 2 $F $'type Told<T> = (a: T | null) => void;\nconst f = x as Told<i64>;'
is "in a folder whose name begins with web" 1 packages/web-ssr/src/a.tsx 'const f = x as () => void;'
is "another cast is let be" '' $F $'type Fn = (a: i64) => void;\nconst f = (x as any)(1) as string; const g = [1].map((n) => n as f64);'
is "a function that casts what it gives is let be" '' $F 'const f = (x: any) => (x as i64) > 0;'
is "a comment and a text are let be" '' $F $'// x as () => void\nconst s = "x as () => void"; /* y as\n() => void */'
is "a test is let be" '' packages/core/tests/a.velt 'const f = x as () => void;'
is "another package is let be" '' packages/kit/src/a.velt 'const f = x as () => void;'
is "a package's half for a page is let be" '' packages/core/browser/a.ts 'const f = x as () => void;'
exit $bad
