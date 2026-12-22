#!/usr/bin/env bash
# scripts/mutate.sh [folder …]: proves the tests can fail. Each line of a package's mutations.txt is
#   file | text | its replacement
# made in a throwaway copy of the repo, where the package's tests must then fail. All packages when no
# folder (packages/scene) is named. $JOBS (3) at once.
set -uo pipefail
cd "$(dirname "$0")/.."; source scripts/env.sh
export ROOT=$PWD WORK; WORK=$(mktemp -d); trap 'rm -rf "$WORK"' EXIT
one() {
  IFS='|' read -r n pkg file from to <<< "$1"
  trim() { local s="${1# }"; printf '%s' "${s% }"; }
  pkg=$(trim "$pkg"); file=$(trim "$file"); from=$(trim "$from"); to=$(trim "$to")
  d=$WORK/$n; mkdir -p "$d"
  rsync -a --exclude target --exclude .git --exclude third_party "$ROOT/" "$d/"; ln -s "$ROOT/third_party" "$d/third_party"
  FROM=$from TO=$to perl -0pi -e 'BEGIN{$f=$ENV{FROM};$t=$ENV{TO}} $n=s/\Q$f\E/$t/; END{exit($n?0:9)}' "$d/$file" || { echo "STALE $pkg: no \"$from\" in $file"; touch "$WORK/bad"; return; }
  cd "$d" && "$ROOT/scripts/limit.pl" 45 velt test -p "$pkg" > "$d/log" 2>&1
  if grep -qE '^FAILED .* > |limit: killed' "$d/log"; then echo "ok    $pkg: \"$from\" -> \"$to\" is noticed"
  elif grep -q 'build failed' "$d/log"; then echo "STALE $pkg: \"$to\" does not compile"; touch "$WORK/bad"
  else echo "MISSED $pkg: \"$from\" -> \"$to\""; touch "$WORK/bad"; fi
}
export -f one
[ $# = 0 ] && set -- packages/* apps/*
for d in "$@"; do
  [ -f "$d/mutations.txt" ] || continue
  name=$(sed -n 's/^  name: "\(.*\)",/\1/p' "$d/package.velt")
  grep -v '^#' "$d/mutations.txt" | grep . | sed "s#^#$name|#"
done | cat -n | sed 's/^ *\([0-9]*\)	/\1|/' | tr '\n' '\0' | xargs -0 -P "${JOBS:-3}" -I{} bash -c 'one "$1"' _ {}
[ ! -e "$WORK/bad" ]
