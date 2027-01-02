#!/usr/bin/env bash
# scripts/android/stage.sh <app> <folder>: <folder>/staged, anew each time: a copy of what Git has of this checkout (tree), made ready by tree.py for a coming Velt,
# and beside it the empty folders that app.sh fills for <app>. So nothing is packed that the checkout no longer has, or that was made for
# another processor. Of the last time's only the compilers' own folders (target) are taken along, as what is in them takes minutes.
# It removes only what it made itself: a `staged` without its word in `made-by` stops it.
set -euo pipefail
refuse() { echo "stage.sh: $1" >&2; exit 2; }
[ $# = 2 ] && [ -n "$2" ] || refuse "usage: stage.sh <app> <folder>"
here=$(cd "$(dirname "$0")" && pwd -P); root=$(cd "$here/../.." && pwd -P); app=$1
case $app in '' | -* | *[!a-z0-9-]*) refuse "'$app' is no name of a folder in apps" ;; esac
git -C "$root" ls-files --error-unmatch -- "apps/$app/src/main.velt" > /dev/null 2>&1 || refuse "Git has no app apps/$app"
mkdir -p "$2"; out=$(cd "$2" && pwd -P)
case $out/ in "$root"/*) refuse "$out lies in the checkout: take a folder outside of it" ;; esac
staged=$out/staged before=$out/staged-before
for old in "$staged" "$before"; do
  [ -e "$old" ] || [ -L "$old" ] || continue
  [ ! -L "$old" ] && [ "$(cat "$old/made-by" 2> /dev/null)" = scripts/android/stage.sh ] || refuse "$old isn't of its making: it stays as it is"
done
rm -rf "$before"
[ ! -d "$staged" ] || mv "$staged" "$before"
mkdir "$staged" && echo scripts/android/stage.sh > "$staged/made-by"
mkdir "$staged/tree" "$staged/program" "$staged/library" "$staged/objects"
# (A file that is gone from the checkout and not yet from Git's list is gone.)
(cd "$root" && git ls-files -z -- packages apps velt.workspace.velt velt.lock.json |
  while IFS= read -r -d '' file; do [ ! -e "$file" ] && [ ! -L "$file" ] || printf '%s\0' "$file"; done |
  tar --null -T - -cf -) | tar -C "$staged/tree" -xf -
for kept in "$before"/tree/packages/*/target "$before/tree/apps/$app/target"; do
  to=$staged/tree/${kept#"$before"/tree/}
  [ ! -d "$kept" ] || [ ! -d "$(dirname "$to")" ] || mv "$kept" "$to"
done
rm -rf "$before"
python3 "$here/tree.py" "$staged/tree"
