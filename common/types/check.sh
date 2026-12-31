#!/usr/bin/env bash
# common/types/check.sh: the framework's types keep what they promise: right/ compiles, wrong/ is refused for the reason in its first line,
# and both/ reads the same for tsc. $COMMON_NODE: the folder with typescript (scripts/quick.sh makes it).
cd "$(dirname "$0")" || exit 1
bad=0; say() { echo "     $*"; bad=1; }
velt check right/main.velt || say "right/main.velt doesn't compile"
velt run right/target.velt 2>&1 | diff - right/target.txt || say "right/target.velt shows something else (< seen, > wanted)"
for f in wrong/*.velt; do
  why=$(sed -n '1s,^// refused: ,,p' "$f")
  out=$(velt check "$f" 2>&1) && say "$f compiles, and must not" || grep -qF -- "$why" <<< "$out" || { say "$f isn't refused with: $why"; head -5 <<< "$out"; }
done
"$COMMON_NODE/node_modules/.bin/tsc" -p both || say "both/ is wrong for tsc"
grep -nE '^(export )?let ' ../../packages/reactive/src/frame/cells.velt ../../packages/{core,web-ssr,web-html}/src/*.velt && say "a variable of the module: on a server it puts all requests under one lock"
exit $bad
