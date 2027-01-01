#!/usr/bin/env bash
# packages/app/tests/files/check.sh: the types of app.config.velt keep what they promise, for files that name the package as an app does:
# every file in right/ compiles, and every one in wrong/ is refused with the words in its first line.
cd "$(dirname "$0")" || exit 1
bad=0
for f in right/*.velt; do
  out=$(velt check "$f" 2>&1) || { echo "$f doesn't compile"; head -5 <<< "$out"; bad=1; }
done
for f in wrong/*.velt; do
  why=$(sed -n '1s,^// refused: ,,p' "$f")
  if out=$(velt check "$f" 2>&1); then echo "$f compiles, and must not"; bad=1
  elif [ -z "$why" ] || ! grep -qF -- "$why" <<< "$out"; then echo "$f isn't refused with: $why"; head -5 <<< "$out"; bad=1; fi
done
exit $bad
