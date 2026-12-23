#!/usr/bin/env bash
# scripts/mutate.sh [folder …]: proves the tests can fail. Each line of a package's mutations.txt is
#   file | text | its replacement        (a text may hold | but not " | ")
# made in a throwaway copy of the repo, where the package's tests must then fail. All packages when no
# folder (packages/scene) is named. What is another OS's is left out: files in native/<os>/, and lines that begin
# with "@mac " and the like. A package whose tests already fail proves nothing and is refused. $JOBS (3) at
# once, each for at most $LIMIT (90) seconds: more on a loaded machine.
set -uo pipefail
cd "$(dirname "$0")/.."; source scripts/env.sh
export ROOT=$PWD LIMIT=${LIMIT:-90} WORK; WORK=$(mktemp -d); trap 'rm -rf "$WORK"' EXIT
one() {
  local rest=$1
  n=${rest%%|*}; rest=${rest#*|}; pkg=${rest%%|*}; rest=${rest#*|}
  file=${rest%% | *}; rest=${rest#* | }; from=${rest%% | *}; to=${rest#* | }
  [ "$to" = "$rest" ] && to=''   # nothing after the last separator
  from=${from% |}
  d=$WORK/$n; mkdir -p "$d"
  if command -v rsync >/dev/null; then rsync -a --exclude target --exclude .git --exclude third_party "$ROOT/" "$d/"
  else tar -C "$ROOT" --exclude target --exclude .git --exclude third_party -cf - . | tar -C "$d" -xf -; fi # Git Bash
  ln -s "$ROOT/third_party" "$d/third_party"
  FROM=$from TO=$to perl -0pi -e 'BEGIN{$f=$ENV{FROM};$t=$ENV{TO}} $n=s/\Q$f\E/$t/; END{exit($n?0:9)}' "$d/$file" || { echo "STALE $pkg: no \"$from\" in $file"; touch "$WORK/bad"; return; }
  cd "$d" && "$ROOT/scripts/limit.pl" "$LIMIT" velt test -p "$pkg" > "$d/log" 2>&1
  if grep -q 'limit: killed' "$d/log"; then
    # A break may make a test wait for ever, but so may a loaded machine: it proves nothing by itself.
    echo "SLOW  $pkg: \"$from\" -> \"$to\": no answer in $LIMIT s; give the test a deadline of its own, or this a longer LIMIT"; touch "$WORK/bad"
  elif grep -q 'build failed' "$d/log"; then echo "STALE $pkg: \"$to\" does not compile"; touch "$WORK/bad"
  elif grep -q '^FAILED ' "$d/log"; then echo "ok    $pkg: \"$from\" -> \"$to\" is noticed"
  else echo "MISSED $pkg: \"$from\" -> \"$to\""; touch "$WORK/bad"; fi
}
export -f one
[ $# = 0 ] && set -- packages/* apps/*
case "$(uname -s)" in Darwin) others='linux|win' ;; Linux) others='mac|win' ;; *) others='mac|linux' ;; esac
for d in "$@"; do
  [ -f "$d/mutations.txt" ] || continue
  name=$(sed -n 's/^  name: "\(.*\)",/\1/p' "$d/package.velt")
  if ! out=$(scripts/dev.sh test "$name" 2>&1); then
    why="its tests fail"; grep -q 'limit: killed' <<< "$out" && why="its tests take more than $LIMIT s"
    echo "BROKEN $name: $why before any change" >&2; touch "$WORK/bad"; continue
  fi
  grep -v '^#' "$d/mutations.txt" | grep -vE "^[^|]*/native/($others)/|^@($others) " | sed -E 's/^@[a-z]+ //' | grep . | sed "s#^#$name|#"
done | cat -n | sed 's/^ *\([0-9]*\)	/\1|/' | tr '\n' '\0' | xargs -0 -P "${JOBS:-3}" -I{} bash -c 'one "$1"' _ {}
[ ! -e "$WORK/bad" ]
