#!/usr/bin/env bash
# common/types/check.sh: the framework's types keep what they promise: right/ compiles, wrong/ is refused for the reason in its first line, written/ gives its text,
# and both/ reads the same for tsc. $COMMON_NODE: the folder with typescript (scripts/quick.sh makes it).
cd "$(dirname "$0")" || exit 1
bad=0; say() { echo "     $*"; bad=1; }
velt check right/main.velt || say "right/main.velt doesn't compile"
for f in right/*.txt; do velt run "${f%.txt}.velt" 2>&1 | diff - "$f" || say "${f%.txt}.velt shows something else (< seen, > wanted)"; done
# Slots, and a component out of a package, in a page and on a server. They are written in JSX, which not every Velt can write to an `Out`.
for f in written/*.txt; do
  out=$(velt run "${f%.txt}.velt" 2>&1)
  if grep -qF "cannot be used as a JSX component" <<< "$out"; then echo "     left out: ${f%.txt}.velt, whose JSX this Velt can't write to an \`Out\`"
  else diff - "$f" <<< "$out" || say "${f%.txt}.velt shows something else (< seen, > wanted)"; fi
done
for f in wrong/*.velt; do
  why=$(sed -n '1s,^// refused: ,,p' "$f")
  out=$(velt check "$f" 2>&1) && say "$f compiles, and must not" || grep -qF -- "$why" <<< "$out" || { say "$f isn't refused with: $why"; head -5 <<< "$out"; }
done
"$COMMON_NODE/node_modules/.bin/tsc" -p both || say "both/ is wrong for tsc"
grep -nE '^(export )?let ' ../../packages/reactive/src/frame/cells.velt ../../packages/{core,web-ssr,web-html}/src/*.velt && say "a variable of the module: on a server it puts all requests under one lock"
exit $bad
