#!/usr/bin/env bash
# common/types/rpc/check.sh: the types of velvet/rpc and velvet/session keep what they promise: src/ compiles, wrong/ is refused for the reason in its
# first line, the calls' file is the one that the tool writes, its halves can't differ, and both/ is right for tsc.
# $COMMON_NODE: the folder with typescript (scripts/quick.sh tools makes it).
cd "$(dirname "$0")" || exit 1
root=$(cd ../../.. && pwd); source "$root/scripts/env.sh"
bad=0; say() { echo "     $*"; bad=1; }
for f in main page; do velt check src/$f.velt || say "src/$f.velt doesn't compile"; done
(cd "$root/packages/rpc" && velt run tools/calls.velt -- "$OLDPWD/src/books.velt" "$OLDPWD/src/books.calls.velt" --check) || bad=1
# What is wrong with $1, or nothing.
refused() {
  local why out; why=$(sed -n '1s,^// refused: ,,p' "$1")
  if out=$(velt check "$1" 2>&1); then echo "$1 compiles, and must not"
  elif [ -z "$why" ] || ! grep -qF -- "$why" <<< "$out"; then echo "$1 isn't refused with: $why"; head -5 <<< "$out"; fi
}
export -f refused
wrong=$(printf '%s\n' wrong/*.velt | xargs -P 4 -I{} bash -c 'refused "$1"' _ {})
[ -z "$wrong" ] || say "$wrong"
# Two halves that differ. (In a copy beside this folder, from which the same packages are found.)
other=../rpc-other; rm -rf "$other"; mkdir "$other"; trap 'rm -rf "$OLDPWD/$other" "$other"' EXIT
cp -R src package.velt "$other"; sed -i.bak 's/ServerFn<number, Book | null>/ServerFn<string, Book | null>/' "$other/src/books.calls.velt"
(cd "$other" && velt check src/main.velt 2>&1) | grep -q '`book` has another signature' || say "halves that differ are taken"
# (tsc knows no `.velt`: the same files under names it knows.)
to=$root/target/common/rpc; mkdir -p "$to"; cp src/books.calls.velt "$to/books.calls.ts"; cp src/types.velt "$to/types.ts"
"$COMMON_NODE/node_modules/.bin/tsc" -p both || say "both/ is wrong for tsc"
exit $bad
