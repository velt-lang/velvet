#!/usr/bin/env bash
# scripts/android/assets.sh <an app's folder assets> <new folder>: what of it goes into a package that is given away. In a checkout that is what Git
# has of it, and never what lies beside that, fetched or somebody's own. In a folder that Git knows nothing of, as a copy made for a build is,
# all but what begins with a point.
set -euo pipefail
[ $# = 2 ] && [ -d "$1" ] && [ ! -e "$2" ] || { echo "usage: assets.sh <folder> <new folder>" >&2; exit 2; }
mkdir -p "$2"; to=$(cd "$2" && pwd); cd "$1"
if git rev-parse --is-inside-work-tree > /dev/null 2>&1 && ! git check-ignore -q .; then
  # (Nothing of it: then whoever calls this forgot to add them, and an app without its files would only say so as it runs.)
  [ -n "$(git ls-files -- .)" ] || { echo "assets.sh: Git has nothing of $1 yet: add what is to be packed" >&2; exit 1; }
  git ls-files -z -- . | tar --null -T - -cf - | tar -C "$to" -xf -
else
  find . -name '.?*' -prune -o -type f -print0 | tar --null -T - -cf - | tar -C "$to" -xf -
fi
