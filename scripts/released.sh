#!/usr/bin/env bash
# scripts/released.sh: what a package has for who works on an app alone (the condition `development` in its `imports`) is in a plain build and not
# in a release. Here: $VELVET_WGPU_LIB, which makes the program load another graphics library than its own. It is looked for in the built programs, and both
# are started with the name of a library that isn't there: the plain one fails by it, the release does as it does without. And two games whose tools are for
# who works on them: a release of each hasn't a text that the tools have.
set -uo pipefail
cd "$(dirname "$0")/.."; source scripts/env.sh
work=$(mktemp -d) || exit 1; trap 'rm -rf "$work"' EXIT
unset VELVET_GPU VELVET_GPU_LEAST VELVET_WGPU_LIB
word=VELVET_WGPU_LIB nowhere=$work/there-is-none
for how in plain release; do
  more=(); [ $how = plain ] || more=(--release --backend cranelift)
  (cd packages/gpu && "$OLDPWD/scripts/limit.pl" "${LIMIT:-600}" velt build ${more[@]+"${more[@]}"} bench/opens.velt -o "$work/$how") > "$work/$how.said" 2>&1 || { cat "$work/$how.said" >&2; exit 1; }
done
bad=0
wrong() { echo "released: $*"; bad=1; }
grep -qa "$word" "$work/plain" || wrong "the plain build hasn't the word $word either, so this tells nothing"
! grep -qa "$word" "$work/release" || wrong "a release has the word $word"
# What program $1 says, with $word set to $2.
says() { env ${2:+"$word=$2"} scripts/limit.pl 60 "$work/$1" 2>&1; }
[[ $(says plain "$nowhere") == *"$nowhere"* ]] || wrong "a plain build doesn't look for the library that $word names"
own=$(says release "") asked=$(says release "$nowhere")
[ -n "$own" ] || wrong "a release says nothing at all"
[ "$own" = "$asked" ] || wrong "a release does something else with $word: \"$asked\" and not \"$own\""
# tools <app> <a text that only the tools have>
tools() {
  git grep -qF "$2" -- 'packages/devtools/src/*.velt' || { wrong "the tools don't say \"$2\" any more, so this tells nothing of $1"; return; }
  (cd "apps/$1" && "$OLDPWD/scripts/limit.pl" "${LIMIT:-600}" velt build --release --backend cranelift src/main.velt -o "$work/$1") > "$work/$1.said" 2>&1 || { tail -n 30 "$work/$1.said" >&2; wrong "no release of $1"; return; }
  ! grep -qaF "$2" "$work/$1" || wrong "a release of $1 has the tools in it"
}
tools game "Drive frequency"
tools neon "half   95 %   worst"
exit $bad
