#!/usr/bin/env bash
# common/types/check.sh: the framework's types keep what they promise: right/ compiles, wrong/ is refused for the reason in its first line, written/ gives its text,
# and both/ reads the same for tsc. $COMMON_NODE: the folder with typescript (scripts/quick.sh makes it).
cd "$(dirname "$0")" || exit 1
bad=0; say() { echo "     $*"; bad=1; }
for f in right/main.velt right/router.velt both/page-source.tsx both/page-entry.tsx both/refs.tsx both/events.tsx both/aria.tsx both/own-tag.tsx both/svg-more.tsx; do velt check $f || say "$f doesn't compile"; done
for f in right/*.txt; do velt run "${f%.txt}.velt" 2>&1 | diff - "$f" || say "${f%.txt}.velt shows something else (< seen, > wanted)"; done
# Slots, and a component out of a package, in a page and on a server. They are written in JSX, which not every Velt can write to an `Out`.
for f in written/*.txt; do
  out=$(velt run "${f%.txt}.velt" 2>&1)
  if grep -qF "cannot be used as a JSX component" <<< "$out"; then echo "     left out: ${f%.txt}.velt, whose JSX this Velt can't write to an \`Out\`"
  else diff - "$f" <<< "$out" || say "${f%.txt}.velt shows something else (< seen, > wanted)"; fi
done
# What is wrong with $1, or nothing.
refused() {
  local why out; why=$(sed -n '1s,^// refused: ,,p' "$1")
  if out=$(velt check "$1" 2>&1); then echo "$1 compiles, and must not"; elif [ -z "$why" ] || ! grep -qF -- "$why" <<< "$out"; then echo "$1 isn't refused with: $why"; head -5 <<< "$out"; fi
}
export -f refused
# (Four at a time.)
wrong=$(printf '%s\n' wrong/*.velt | xargs -P 4 -I{} bash -c 'refused "$1"' _ {})
[ -z "$wrong" ] || say "$wrong"
"$COMMON_NODE/node_modules/.bin/tsc" -p both || say "both/ is wrong for tsc"
grep -nE '^(export )?let ' ../../packages/reactive/src/frame/cells.velt ../../packages/{core,web-ssr,web-html}/src/*.velt && say "a variable of the module: on a server it puts all requests under one lock"
exit $bad
