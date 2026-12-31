#!/usr/bin/env bash
# common/types/rpc/check.sh: the types of velvet/rpc and velvet/session keep what they promise: src/ and server/ compile, wrong/ is refused for the
# reason in its first line, and both/ is right for tsc with the very file of lines that the server has.
# $COMMON_NODE: the folder with typescript (scripts/quick.sh tools makes it).
cd "$(dirname "$0")" || exit 1
root=$(cd ../../.. && pwd); source "$root/scripts/env.sh"
bad=0; say() { echo "     $*"; bad=1; }
for f in src/component.velt server/main.velt; do velt check $f || say "$f doesn't compile"; done
# What is wrong with $1, or nothing.
refused() {
  local why out; why=$(sed -n '1s,^// refused: ,,p' "$1")
  if out=$(velt check "$1" 2>&1); then echo "$1 compiles, and must not"
  elif [ -z "$why" ] || ! grep -qF -- "$why" <<< "$out"; then echo "$1 isn't refused with: $why"; head -5 <<< "$out"; fi
}
export -f refused
wrong=$(printf '%s\n' wrong/*.velt | xargs -P 4 -I{} bash -c 'refused "$1"' _ {})
[ -z "$wrong" ] || say "$wrong"
# A page and a window have the lines and nothing of a server.
grep -lE 'velvet/(rpc/(server|testing)|session|web/ssr)|\.\./server' src/*.velt && say "a file for everybody leads to the server"
# (tsc knows no `.velt`: the same files under names it knows.)
to=$root/target/common/rpc; mkdir -p "$to"; cp src/books.velt "$to/books.ts"; cp src/types.velt "$to/types.ts"
"$COMMON_NODE/node_modules/.bin/tsc" -p both || say "both/ is wrong for tsc"
exit $bad
