#!/usr/bin/env bash
# scripts/bare-traps-test.sh [file]: which functions bare-traps.py tells of and which not, in a small program of its own. On a Mac with
# arm64 only. `file`: another bare-traps.py to look at.
set -uo pipefail
if [ "$(uname -sm)" != "Darwin arm64" ]; then echo "skip: bare-traps.py reads programs of macOS on arm64 only"; exit 0; fi
cd "$(dirname "$0")/.."; check=$PWD/scripts/bare-traps.py
[ $# = 0 ] || check=$(cd "$(dirname "$1")" && pwd)/${1##*/}
work=$(mktemp -d) || exit 1; trap 'rm -rf "$work"' EXIT
cd "$work" || exit 1
bad=0
# Whole functions first: a trap after a branch or a call is one that a program ends itself with, as at an index that isn't there.
whole='
.text
.globl _main
.p2align 2
_main: mov w0, #0
  ret
_whole: stp x29, x30, [sp, #-16]!
  mov x29, sp
  bl _main
  ldp x29, x30, [sp], #16
  ret
_guarded: cbnz x0, 1f
  udf #0xc11f
1: ret
_bit: tbz x0, #1, 1f
  brk #1
1: ret
_less: cmp x0, #1
  b.lt 1f
  udf #0xc11f
1: ret
_after: stp x29, x30, [sp, #-16]!
  bl _main
  udf #0xc11f
'
framed='
_framed: stp x29, x30, [sp, #-16]!
  mov x29, sp
  udf #0xc11f
'
two='
_one:
_other: brk #1
'
program() { printf '%s\n' "$@" > a.s && cc -o a a.s || { echo "FAIL a.s doesn't build"; exit 1; }; }
# <name> <exit code wanted> <what it says, a pattern> <what it must not say, a pattern; '' for none>
is() {
  python3 "$check" a > out.log 2>&1; local got=$?
  if [ $got = "$2" ] && grep -qE "$3" out.log && { [ -z "$4" ] || ! grep -qE "$4" out.log; }; then echo "ok   $1"
  else echo "FAIL $1: exit $got, wanted $2"; cat out.log; bad=1; fi
}
program "$whole"
is "a program without one passes" 0 '^a: 0 of [0-9]+ functions' '0x'
program "$whole" "$framed"
is "one behind a frame is told of, and no other" 1 '^  0x[0-9a-f]+ _framed$' '_(whole|guarded|bit|less|after|main)'
program "$whole" "$two"
is "one with two names has both" 1 '_one = _other|_other = _one' ''
strip -x a 2> /dev/null
is "a program without names is refused" 2 'have no names' 'functions are'
echo 'int main(void) { return 0; }' > b.c && cc -arch x86_64 -o a b.c || { echo "FAIL b.c doesn't build"; exit 1; }
is "a program for another processor is refused" 2 'no program of macOS on arm64' ''
echo text > a
is "something else is refused" 2 'no program of macOS' ''
exit $bad
