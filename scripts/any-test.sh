#!/usr/bin/env bash
# scripts/any-test.sh [file]: what any.pl refuses and what it lets be, in a small repository of its own.
# `file`: another any.pl to look at.
set -uo pipefail
cd "$(dirname "$0")/.."; check=$PWD/scripts/any.pl
[ $# = 0 ] || check=$(cd "$(dirname "$1")" && pwd)/${1##*/}
work=$(mktemp -d) || exit 1; trap 'rm -rf "$work"' EXIT
cd "$work" && mkdir -p scripts packages/{core,kit}/{src/deep,tests,bench} packages/web/browser/tests || exit 1
bad=0
L=scripts/any-places.txt
# <name> <what the one line it prints has, '' for nothing at all> <the list> <file> <its text>
is() {
  printf '%s' "$3" > $L; printf '%s\n' "$5" > "$4"
  perl "$check" . > out.log 2>&1; local got=$?
  if { [ -z "$2" ] && [ $got = 0 ] && [ ! -s out.log ]; } || { [ -n "$2" ] && [ $got = 1 ] && [ "$(wc -l < out.log)" -eq 1 ] && grep -qF -- "$2" out.log; }; then echo "ok   $1"
  else echo "FAIL $1: exit $got"; cat out.log; bad=1; fi
  rm "$4"
}
# <name> <what --places prints> <text>
places() {
  printf '%s\n' "$3" > $F
  local got; got=$(perl "$check" --places . 2>&1 | sed "s|^$F:||" | tr '\n' ';')
  if [ "$got" = "$2" ]; then echo "ok   $1"; else echo "FAIL $1: $got"; bad=1; fi
  rm $F
}
F=packages/core/src/a.velt
is "a new one is refused, with its line" "$F: 1 \`any\`, and none is allowed (lines 2)" '' $F $'const a = 1;\nfunction f(x: any): void {}'
# (A grammar's text: an old perl, as a Mac has it, gave up on it with a warning for each.)
long=$(printf 'a\\\\%.0s' $(seq 1 70000))
is "a text longer than 65534 pieces is read whole, and what follows it" "$F: 1 \`any\`, and none is allowed (lines 2)" '' $F "const s = \"$long: any\";"$'\n'"const t = '$long' as any;"
is "what to do is said" 'Give the type or a type parameter' '' $F 'let x: any = 1;'
is "one more than the list has is refused" "$F: 2 \`any\`, $L allows 1 (lines 1, 2)" "$F 1"$'\n' $F $'let x: any = 1;\nconst y = x as any;'
is "as many as the list has are let be" '' "$F 2"$'\n' $F $'let x: any = 1;\nconst y = x as any;'
is "with a why" '' "# The list."$'\n\n'"$F 1: a prop of an app"$'\n' $F 'let x: any = 1;'
is "fewer have to be written down" "$F: 1 \`any\` now, $L says 2: well done, now write 1 there" "$F 2"$'\n' $F 'let x: any = 1;'
is "a file without any leaves the list" "$F: no \`any\` left, or no such file: take its line out" "$F 2"$'\n' $F 'let x: i64 = 1;'
is "a file that has gone leaves the list" 'packages/core/src/gone.velt: no `any` left, or no such file' $'packages/core/src/gone.velt 1\n' $F 'let x: i64 = 1;'
is "a line that is none is told of" "$L:1: not \"<file> <number>\"" $'what is this\n' $F 'let x: i64 = 1;'
is "a file that stands twice is told of" "$L:2: $F stands twice" "$F 1"$'\n'"$F 1"$'\n' $F 'let x: any = 1;'
is "in a folder below, and in any package" 'packages/kit/src/deep/a.tsx: 1 `any`' '' packages/kit/src/deep/a.tsx 'const a = <p title={t as any}></p>;'
is "the words between JSX's tags are let be" '' '' packages/kit/src/deep/a.tsx $'const hint = <p>Pick one, any size</p>;\nconst more = <Row gap={2}>any, or: any<b>none, any, all</b>, any</Row>;'
is "nor are words behind brackets there, before another word" '' '' packages/kit/src/deep/a.tsx 'const a = <p>{n}, any size</p>;'
is "what stands in brackets between them is not" 'packages/kit/src/deep/a.tsx: 1 `any`, and none is allowed (lines 1)' '' packages/kit/src/deep/a.tsx 'const a = <p>one, any {(x as any).name}</p>;'
is "a function with a type parameter is no tag" "$F: 2 \`any\`" '' $F 'const f = <T>(x: T, y: any): any => y;'
is "in the page's script" 'packages/web/browser/a.ts: 1 `any`' '' packages/web/browser/a.ts 'export const f = (x: any): void => {};'
is "a comment and a text are let be" '' '' $F $'// x: any\nconst s = "as any" + \'any[]\' + `any ${s} any`; /* y as\nany */'
is "code inside a text is not" "$F: 1 \`any\`" '' $F 'const s = `a ${(x as any).name} b`;'
is "unknown is let be" '' '' $F 'function f(x: unknown, y: Map<string, unknown>): unknown[] { return []; }'
is "a name is let be" '' '' $F $'const ok = list.any((x) => x) || this.#any || o.any; const o = { any: 1 };\nfunction any(x: i64): bool { return any(x); }'
is "a variable of that name is let be" '' '' $F $'let any = false;\nany = f() || any;\nif (!any && (any ? 1 : 0) > 0) { return any; }'
is "a type beside such a variable is not" "$F: 2 \`any\`, and none is allowed (lines 2, 3)" '' $F $'let any = false;\nconst x: any = any;\nconst y = any as any;'
is "a named type beside such a variable is not either" "$F: 1 \`any\`, and none is allowed (lines 2)" '' $F $'let any = false;\ntype Value = any;'
is "in brackets, in a named type" "$F: 1 \`any\`" '' $F 'type Value = (any);'
is "as what a type parameter is when none is given" "$F: 1 \`any\`" '' $F 'class Box<T = any> {}'
is "a parameter of that name is let be" '' '' $F $'function f(any: bool, n: i64): i64 { return g(n, any) + [any, n].length + (any ? 1 : 0); }'
is "a test is let be" '' '' packages/core/tests/a.velt 'let x: any = 1;'
is "a bench is let be" '' '' packages/core/bench/a.velt 'let x: any = 1;'
is "the page's tests are let be" '' '' packages/web/browser/tests/a.ts 'let x: any = 1;'
is "a file of types alone is let be" '' '' packages/web/browser/a.d.ts 'export type A = any;'
: > $L
places "a cast" '1: as;' 'const y = x as any;'
places "what holds some" '1: holds;1: holds;2: holds;2: holds;3: holds;' $'let a: any[] = [], b: Map<string, any>;\nconst c = new Set<any>(), d: Record<any, i64>;\ntype S = Signal<any>;'
places "all others are a type" '1: type;1: type;2: type;3: type;3: type;' $'function f(x: any): any {}\ntype A = i64 | any;\nconst [a, b]: [any, any] = c;'
# --write lowers and takes out, and keeps what a person wrote.
printf '%s\n' "# The list." "$F 3: a prop of an app" "packages/core/src/gone.velt 1" > $L
printf '%s\n' 'let x: any = 1;' > $F
perl "$check" --write . && perl "$check" . > out.log 2>&1
if [ $? = 0 ] && [ "$(tr '\n' ';' < $L)" = "# The list.;$F 1: a prop of an app;" ]; then echo "ok   the list is written anew, with each why"
else echo "FAIL the list is written anew, with each why"; cat $L out.log; bad=1; fi
# It is no way out of a red check: a number never rises by it, and no file comes new.
printf '%s\n' 'let x: any = 1; let y: any = 2;' > $F; printf '%s\n' 'let y = x as any;' > packages/kit/src/b.velt
perl "$check" --write .; wrote=$?; perl "$check" . > out.log 2>&1
if [ $? = 1 ] && [ $wrote = 0 ] && [ "$(tr '\n' ';' < $L)" = "# The list.;$F 1: a prop of an app;" ] && [ "$(wc -l < out.log)" -eq 2 ]; then echo "ok   writing it anew raises no number and adds no file"
else echo "FAIL writing it anew raises no number and adds no file: it gave $wrote"; cat $L out.log; bad=1; fi
rm packages/kit/src/b.velt
# From what isn't whole nothing is written: <name> <what it says> <the list>.
whole() {
  printf '%s' "$3" > $L; cp $L before.txt
  perl "$check" --write . > out.log 2>&1; local got=$?
  if [ $got = 2 ] && cmp -s $L before.txt && grep -qF -- "$2" out.log; then echo "ok   $1"; else echo "FAIL $1: exit $got"; cat out.log; diff before.txt $L; bad=1; fi
}
whole "a list with a wrong line is not written anew" "$L:2: not \"<file> <number>\"" "$F 3"$'\n'"what is this"$'\n'
whole "nor is one that names a package which isn't here" "packages/gpu isn't in this checkout" "$F 3"$'\n'"packages/gpu/src/a.velt 2"$'\n'
# --since: what the list allows more than it did. <name> <exit> <what it says, '' for nothing> <the list now>.
git init -q . && git config user.email a@b.invalid && git config user.name a || exit 1
printf '%s\n' "# The list." "$F 2" "packages/kit/src/k.velt 1: a prop of an app" > $L
git add $L && git commit -q -m first && git branch -q base || exit 1
since() {
  printf '%s' "$4" > $L; git commit -q -a -m next > /dev/null
  perl "$check" --since base . > out.log 2>&1; local got=$?
  if [ $got = "$2" ] && { { [ -z "$3" ] && [ ! -s out.log ]; } || { [ -n "$3" ] && [ "$(wc -l < out.log)" -eq 1 ] && grep -qF -- "$3" out.log; }; }; then echo "ok   $1"
  else echo "FAIL $1: exit $got"; cat out.log; bad=1; fi
}
# (A file that git has and the folder hasn't, as in a checkout of some folders: its line would go.)
printf '%s\n' 'let x: any = 1;' > $F; git add $F && git commit -q -m file && rm $F
whole "nor is one with a file that git has and the folder hasn't" "$F isn't in this checkout" "$F 1"$'\n'
git commit -q -a -m gone
since "a list that got shorter says nothing" 0 '' "$F 1"$'\n'
since "a number raised by hand is refused" 1 "$F: the list allows 3, and 2 at base" "$F 3"$'\n'"packages/kit/src/k.velt 1: a prop of an app"$'\n'
since "a new line without a why is refused" 1 "packages/kit/src/n.velt: the list allows 1, and none at base" "$F 2"$'\n'"packages/kit/src/n.velt 1"$'\n'
since "one with a why is named for the reader" 0 "for the reader: packages/kit/src/n.velt: the list allows 1, and none at base, because: JSON of an app" "$F 2"$'\n'"packages/kit/src/n.velt 1: JSON of an app"$'\n'
# A file that moved keeps what the list allowed it where it was; more than that is refused as for any other.
O=packages/web/browser/o.ts; M=packages/kit/src/page/o.ts
mkdir -p packages/kit/src/page && printf '%s\n' 'export const a: any = 1;' 'export const b = 2;' 'export const c = 3;' 'export const d = 4;' > $O
printf '%s\n' "$O 1" > $L && git add $O && git commit -q -a -m there && git branch -q there && git mv $O $M
moved() {
  printf '%s\n' "$M $3" > $L; git commit -q -a -m moved
  perl "$check" --since there . > out.log 2>&1; local got=$?
  if [ $got = "$2" ] && { { [ -z "$4" ] && [ ! -s out.log ]; } || { [ -n "$4" ] && grep -qF -- "$4" out.log; }; }; then echo "ok   $1"
  else echo "FAIL $1: exit $got"; cat out.log; bad=1; fi
}
moved "a file that moved keeps what the list allowed it" 0 1 ''
moved "and no more than that" 1 2 "$M: the list allows 2, and 1 at there"
git checkout -q -f -b none base && : > $L && git commit -q -a -m none && git checkout -q -b after && printf '%s\n' "$F 1" > $L && git commit -q -a -m after
perl "$check" --since none . > out.log 2>&1
if [ $? = 1 ] && grep -qF "$F: the list allows 1, and none at none" out.log; then echo "ok   an empty list before is a list that allowed nothing"
else echo "FAIL an empty list before is a list that allowed nothing"; cat out.log; bad=1; fi
exit $bad
