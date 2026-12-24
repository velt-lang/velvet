#!/usr/bin/env bash
# scripts/mutate.sh [folder …]: proves the tests can fail. Each line of a package's mutations.txt is
#   file | text | its replacement        (a text may hold | but not " | ")
# made in a throwaway copy of the repo, where a test that passed must then fail; a break that doesn't
# compile proves nothing. All packages when no folder (packages/scene) is named. Left out is
# what is another OS's: native/<os>/, files of native/common that this one doesn't build, and lines that begin
# with "@mac ", "@linux " or "@win " (code of all that only this one's tests reach). Tests that
# fail with nothing changed prove nothing either: they are listed first (KNOWN). A package none of whose
# tests pass is refused, and a break that leaves a program running is bad (LEFT), also when it is noticed.
# $JOBS (3) at once; $LIMIT gives each run another time than 60 s unchanged and 90 s with a break.
set -uo pipefail
command -v rsync > /dev/null || { echo "mutate.sh: it needs rsync, which isn't here: install it first" >&2; exit 1; }
cd "$(dirname "$0")/.."; source scripts/env.sh
export ROOT=$PWD WORK; WORK=$(mktemp -d); trap 'rm -rf "$WORK"' EXIT
# A log of `velt test` with its files named from the repo's folder on, and with /, as they are in every copy; also those that
# didn't build and of which it says nothing (silent.pl).
short() { perl "$ROOT/scripts/silent.pl" "$1" | perl -pe 's{^(running|FAILED) (?:/|[A-Za-z]:).*[/\\]((?:packages|apps)[/\\]\S+\.velt)}{my ($w, $f) = ($1, $2); $f =~ tr|\\|/|; "$w $f"}e'; }
# What failed in a log of `velt test`, sorted: "<file>: <test>", or the file alone where it ended before its tests or left
# something behind. Without what only failed to build.
failed() {
  short "$1" | perl -ne '$f = $1 if /^running (\S+)/; next unless s/^FAILED // && !/ \(build failed\)$/; chomp;
    s/ \((exit code|signal|timed out|still running|no block counts|\d+ blocks not freed|.* before its tests ran).*\)$//;
    print $_ eq $f ? "$f\n" : "$f: $_\n"' | sort -u
}
one() {
  local rest=$1
  n=${rest%%|*}; rest=${rest#*|}; pkg=${rest%%|*}; rest=${rest#*|}
  file=${rest%% | *}; rest=${rest#* | }; from=${rest%% | *}; to=${rest#* | }
  [ "$to" = "$rest" ] && to=''   # nothing after the last separator
  from=${from% |}
  d=$WORK/$n; mkdir -p "$d"
  tar -C "$ROOT" --exclude target --exclude .git --exclude third_party -cf - . | tar -C "$d" -xf -; ln -s "$ROOT/third_party" "$d/third_party"
  FROM=$from TO=$to perl -0pi -e 'BEGIN{$f=$ENV{FROM};$t=$ENV{TO}} $n=s/\Q$f\E/$t/; END{exit($n?0:9)}' "$d/$file" || { echo "STALE $pkg: no \"$from\" in $file"; touch "$WORK/bad"; return; }
  cd "$d" && "$ROOT/scripts/limit.pl" "${LIMIT:-90}" velt test -p "$pkg" > "$d/log" 2>&1
  if grep -q 'limit: killed, too large' "$d/log"; then
    echo "LARGE $pkg: \"$from\" -> \"$to\": a test took all the memory it could get; have it stop by itself"; touch "$WORK/bad"
  elif grep -q 'limit: killed' "$d/log"; then
    # A break may make a test wait for ever, but so may a loaded machine: it proves nothing by itself.
    echo "SLOW  $pkg: \"$from\" -> \"$to\": no answer in ${LIMIT:-90} s; give the test a deadline of its own, or this a longer LIMIT"; touch "$WORK/bad"
  elif grep -q 'limit: left running' "$d/log"; then
    echo "LEFT  $pkg: \"$from\" -> \"$to\": $(grep -m1 -o 'left running: .*' "$d/log"); what a test starts has to end with it, however that ends"; touch "$WORK/bad"
  elif failed "$d/log" | comm -23 - "$WORK/$pkg.known" | grep -q .; then echo "ok    $pkg: \"$from\" -> \"$to\" is noticed"
  elif ! grep -q '^test result: ' "$d/log" || short "$d/log" | grep ' (build failed)$' | grep -qvxFf "$WORK/$pkg.unbuilt"; then echo "STALE $pkg: \"$to\" does not compile"; touch "$WORK/bad"
  else echo "MISSED $pkg: \"$from\" -> \"$to\""; touch "$WORK/bad"; fi
}
# Ends what still runs by a path in our own folder: limit.pl sees no program that left its group. Not on Windows.
stray() {
  local all pid command
  all=$(ps -axo pid=,command= 2> /dev/null) # first, or the grep below would be in it
  while read -r pid command; do
    echo "LEFT  $pid, $command: it left its group, so nobody ended it"; kill -KILL "$pid"; touch "$WORK/bad"
  done < <(grep -F "/${WORK##*/}/" <<< "$all")
}
export -f one failed short
[ $# = 0 ] && set -- packages/* apps/*
case "$(uname -s)" in
  Darwin) os=darwin others='linux|win' ;;
  Linux) os=linux others='mac|win' ;;
  *) os=win32 others='mac|linux|posix' ;;
esac
# Leaves out the lines that begin with one of file $1's.
leave() { L=$1 perl -ne 'BEGIN { open $f, "<", $ENV{L}; chomp(@l = <$f>) } $s = $_; print unless grep { index($s, $_) == 0 } @l'; }
# The files of native/common that a manifest lists for other systems and not for this one: they aren't built here.
elsewhere() {
  OS=$os perl -ne 'BEGIN { $in = "" } $in = $1 if /^\s*(darwin|linux|win32): \{/; $in = "" if /^\s*(targets|headers):/;
    while (m{"(native/common/[^"]+)"}g) { $in eq "" || $in eq $ENV{OS} ? $mine{$1}++ : $other{$1}++ }
    END { print "$_\n" for grep !$mine{$_}, sort keys %other }' "$1/package.velt"
}
for d in "$@"; do
  [ -f "$d/mutations.txt" ] || continue
  name=$(sed -n 's/^  name: "\(.*\)",/\1/p' "$d/package.velt")
  log=$WORK/$name.log
  scripts/limit.pl "${LIMIT:-60}" velt test -p "$name" > "$log" 2>&1
  if grep -q 'limit: killed' "$log" || ! grep -q '^ok ' "$log"; then
    echo "BROKEN $name: none of its tests pass before any change, or not in time" >&2; touch "$WORK/bad"; continue
  fi
  grep 'limit: left running' "$log" | sed "s#^limit:#LEFT  $name: unchanged,#" >&2 && touch "$WORK/bad"
  failed "$log" > "$WORK/$name.known"
  short "$log" | grep ' (build failed)$' > "$WORK/$name.unbuilt"
  sed "s#^#KNOWN $name: fails unchanged: #" "$WORK/$name.known" "$WORK/$name.unbuilt" >&2
  elsewhere "$d" | sed "s#.*#$d/& |#" > "$WORK/$name.elsewhere"
  grep -v '^#' "$d/mutations.txt" | grep -vE "^[^|]*/native/($others)/|^@($others) " | sed -E 's/^@[a-z]+ //' | grep . | leave "$WORK/$name.elsewhere" | sed "s#^#$name|#"
done | cat -n | sed 's/^ *\([0-9]*\)	/\1|/' | tr '\n' '\0' | xargs -0 -P "${JOBS:-3}" -I{} bash -c 'one "$1"' _ {}
stray
[ ! -e "$WORK/bad" ]
