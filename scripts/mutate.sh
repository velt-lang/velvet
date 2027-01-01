#!/usr/bin/env bash
# scripts/mutate.sh [folder …]: proves the tests can fail. Each line of a package's mutations.txt is
#   file | text | its replacement | test file        (the test file may be left out)
# where a " | " that belongs to the code is written " \| " (scripts/breaks.pl takes the lines apart, and names those that can't be
# tried). It is made in a throwaway copy of the repo, where a test that passed must then fail; a break that doesn't
# compile proves nothing. All packages when no folder (packages/scene) is named. Left out is
# what is another OS's: native/<os>/, files of native/common that this one doesn't build, and lines that begin
# with "@mac ", "@linux " or "@win " (code of all that only this one's tests reach). Tests that
# fail with nothing changed prove nothing either: they are listed first (KNOWN). A package none of whose
# tests pass is refused, and a break that leaves a program running is bad (LEFT), also when it is noticed.
# A copy is gone as soon as its break is judged: one is 100 to 200 MB, and there are hundreds. $KEEP=1 keeps all, and says where.
# $JOBS (3) at once; $LIMIT gives each run another time than 60 s unchanged and 90 s with a break.
# The test file (<package>/tests/<file>.velt, where it exists) is the one that notices the break. Then a program with
# it alone is tried first, which in a package with one large program takes a fifth of the time. It counts only if it
# passed with nothing changed, in this same run; whatever it doesn't notice, all the package's tests decide.
# Where they notice a break without it, the line to put into mutations.txt instead is printed (LINE).
set -uo pipefail
cd "$(dirname "$0")/.."; source scripts/env.sh
# Named whole: macOS' mktemp doesn't look at $TMPDIR by itself.
export ROOT=$PWD WORK; WORK=${TMPDIR:-/tmp}; WORK=$(mktemp -d "${WORK%/}/tmp.XXXXXX") || exit 1; trap 'if [ -n "${KEEP:-}" ]; then echo "KEPT  $WORK"; else rm -rf "$WORK"; fi' EXIT
# A log of `velt test` with its files named from the repo's folder on, and with /, as they are in every copy; also those that
# didn't build and of which it says nothing (silent.pl).
short() { perl "$ROOT/scripts/silent.pl" "$1" | perl -pe 's{^(running|FAILED) (?:/|[A-Za-z]:).*[/\\]((?:packages|apps)[/\\]\S+\.velt)}{my ($w, $f) = ($1, $2); $f =~ tr|\\|/|; "$w $f"}e'; }
# What failed in a log of `velt test`, in its order: "<file>: <test>", or the file alone where it ended before its tests or left
# something behind. Without what only failed to build.
fails() {
  short "$1" | perl -ne '$f = $1 if /^running (\S+)/; next unless s/^FAILED // && !/ \(build failed\)$/; chomp;
    s/ \((exit code|signal|timed out|still running|no block counts|\d+ blocks not freed|.* before its tests ran).*\)$//;
    print $_ eq $f ? "$f\n" : "$f: $_\n"'
}
# The same sorted, to be compared.
failed() { fails "$1" | sort -u; }
# The test files that lines of mutations.txt end with. A path to nothing is none: it is a part of the replacement.
field() { perl -ne 'print "$1\n" if m{ \| *((?:packages|apps)/[^/| ]+/tests/[^| ]+\.velt)$} && -f "$ENV{ROOT}/$1"'; }
# A copy of the repo in $1, without what was built.
copy() { mkdir -p "$1"; tar -C "$ROOT" --exclude target --exclude .git --exclude third_party -cf - . | tar -C "$1" -xf -; "$ROOT/scripts/take-graphics.sh" "$1"; }
# Takes copy $1 away, by its name in our own folder, unless all are kept.
drop() {
  [ -n "${KEEP:-}" ] && return
  case $1 in '' | */* | .*) return ;; esac
  cd "$ROOT" && rm -rf "${WORK:?}/$1"
}
# Runs test file $2 alone, in copy $1, with its log in $3. One that isn't a program of its own gets one.
alone() {
  local f=${2##*/tests/}
  cd "$1/${2%%/tests/*}" || return
  case $f in *.test.velt) ;; *) printf 'import "./%s";\n' "${f%.velt}" > tests/alone.test.velt; f=alone.test.velt ;; esac
  "$ROOT/scripts/limit.pl" "${LIMIT:-90}" velt test "tests/$f" > "$3" 2>&1
}
# Where it is kept that test file $1 passes alone.
passes() { printf '%s/alone.%s' "$WORK" "$(printf '%s' "$1" | tr / .)"; }
# Runs test file $1 alone with nothing changed.
unbroken() {
  local p; p=$(passes "$1"); copy "$p.copy"; alone "$p.copy" "$1" "$p.log"
  if grep -q '^test result: ok' "$p.log" && grep -q '^ok ' "$p.log" && [ -z "$(failed "$p.log")" ]; then touch "$p"
  else echo "ALONE $1 doesn't pass by itself with nothing changed: for its breaks all tests run" >&2; fi
  p=$p.copy; drop "${p##*/}"
}
# What log $1 says of a break; $2 has what failed before it, $3 what wasn't built.
verdict() {
  if grep -q 'limit: killed, too large' "$1"; then echo large
  elif grep -q 'limit: killed' "$1"; then echo slow
  elif grep -q 'limit: left running' "$1"; then echo left
  elif failed "$1" | comm -23 - "$2" | grep -q .; then echo noticed
  elif short "$1" | grep ' (build failed)$' | grep -qvxFf "$3"; then
    # A compiler that was ended, for want of memory say, has said nothing about the code.
    if grep -qE '^([^ ]+: )?error(\[[^]]*\])?: ' "$1"; then echo stale; else echo none; fi
  elif ! grep -q '^test result: ' "$1"; then echo none
  else echo missed; fi
}
# The test file of package folder $2 that has a test which failed in log $1 and not in $3. Nothing where the package has but
# that one program.
noticer() {
  local program title file
  # (Only the first: in a package with one program that test may spoil what others after it need, and those fail in its wake.)
  fails "$1" | grep -vxFf "$3" | head -1 | sed -n 's/\.velt: /.velt|/p' | while IFS='|' read -r program title; do
    file=$(cd "$ROOT" && grep -lF "\"${title##* > }\"" "$2"/tests/*.velt)
    [ -n "$file" ] && [ "$(printf '%s\n' "$file" | wc -l)" -eq 1 ] || break
    [ "$file" = "$program" ] && [ "$(cd "$ROOT" && ls "$2"/tests/*.test.velt | wc -l)" -eq 1 ] && break
    echo "$file"
  done
}
# $1 as it is written in a mutations.txt.
bars() { printf '%s\n' "$1" | perl -pe 's/ \|(?= )/ \\|/g'; }
one() {
  local rest=$1 n pkg dir mark='' test file from to d what is='' by=''
  n=${rest%%|*}; rest=${rest#*|}; pkg=${rest%%|*}; rest=${rest#*|}; dir=${rest%%|*}; rest=${rest#*|}
  case $rest in @*) mark="${rest%% *} "; rest=${rest#* } ;; esac
  { IFS= read -r -d '' file; IFS= read -r -d '' from; IFS= read -r -d '' to; IFS= read -r -d '' test; } \
    < <(cd "$ROOT" && printf '%s\n' "$rest" | perl scripts/breaks.pl --parts)
  if [ -z "$file" ]; then echo "STALE $pkg: $from: $rest"; touch "$WORK/bad"; return; fi
  what="$pkg: \"$from\" -> \"$to\""
  d=$WORK/$n; copy "$d"
  FROM=$from TO=$to perl -0pi -e 'BEGIN{$f=$ENV{FROM};$t=$ENV{TO}} $n=s/\Q$f\E/$t/; END{exit($n?0:9)}' "$d/$file" || { echo "STALE $pkg: no \"$from\" in $file"; touch "$WORK/bad"; return; }
  if [ -n "$test" ] && [ -e "$(passes "$test")" ]; then
    alone "$d" "$test" "$d/log"
    rm -f "$d/${test%%/tests/*}/tests/alone.test.velt"
    is=$(verdict "$d/log" /dev/null /dev/null)
    if [ "$is" = noticed ]; then echo "ok    $what is noticed (by $test alone)"; return; fi
    [ "$is" = missed ] && by=", but not by $test"
  fi
  cd "$d/$dir" || return
  if [ "$is" != left ]; then
    "$ROOT/scripts/limit.pl" "${LIMIT:-90}" velt test > "$d/log" 2>&1
    is=$(verdict "$d/log" "$WORK/${pkg//\//.}.known" "$WORK/${pkg//\//.}.unbuilt")
    if [ "$is" = none ]; then
      "$ROOT/scripts/limit.pl" "${LIMIT:-90}" velt test > "$d/log" 2>&1
      is=$(verdict "$d/log" "$WORK/${pkg//\//.}.known" "$WORK/${pkg//\//.}.unbuilt")
    fi
  fi
  [ "$is" = noticed ] || touch "$WORK/bad"
  case $is in
    large) echo "LARGE $what: a test took all the memory it could get; have it stop by itself" ;;
    # A break may make a test wait for ever, but so may a loaded machine: it proves nothing by itself.
    slow) echo "SLOW  $what: no answer in ${LIMIT:-90} s; give the test a deadline of its own, or this a longer LIMIT" ;;
    left) echo "LEFT  $what: $(grep -m1 -o 'left running: .*' "$d/log"); what a test starts has to end with it, however that ends" ;;
    stale) echo "STALE $what does not compile" ;;
    none) echo "NONE  $what: its run ended without a result, twice; it says nothing about the break" ;;
    missed) echo "MISSED $what" ;;
    noticed)
      echo "ok    $what is noticed$by"
      if [ -z "$test" ] || [ -n "$by" ]; then
        by=$(noticer "$d/log" "$dir" "$WORK/${pkg//\//.}.known")
        [ -n "$by" ] && [ "$by" != "$test" ] && echo "LINE  $mark$file | $(bars "$from") | $(bars "$to") | $by"
      fi ;;
  esac
}
# Ends what still runs by a path in our own folder: limit.pl sees no program that left its group. Not on Windows.
stray() {
  local all pid command
  all=$(ps -axo pid=,command= 2> /dev/null) # first, or the grep below would be in it
  while read -r pid command; do
    echo "LEFT  $pid, $command: it left its group, so nobody ended it"; kill -KILL "$pid"; touch "$WORK/bad"
  done < <(grep -F "/${WORK##*/}/" <<< "$all")
}
export -f one bars drop failed fails short field copy alone passes unbroken verdict noticer
[ $# = 0 ] && set -- packages/* apps/*
case "$(uname -s)" in
  Darwin) os=darwin others='linux|win' ;;
  Linux) os=linux others='mac|win' ;;
  *) os=win32 others='mac|linux|posix' ;;
esac
# Leaves out the lines that begin with one of file $1's.
leave() { L=$1 perl -ne 'BEGIN { open $f, "<", $ENV{L}; chomp(@l = <$f>) } $s = $_; $s =~ s/^\@[a-z]+ //; print unless grep { index($s, $_) == 0 } @l'; }
# The files of native/common that a manifest lists for other systems and not for this one: they aren't built here.
elsewhere() {
  OS=$os perl -ne 'BEGIN { $in = "" } $in = $1 if /^\s*(darwin|linux|win32): \{/; $in = "" if /^\s*(targets|headers):/;
    while (m{"(native/common/[^"]+)"}g) { $in eq "" || $in eq $ENV{OS} ? $mine{$1}++ : $other{$1}++ }
    END { print "$_\n" for grep !$mine{$_}, sort keys %other }' "$1/package.velt"
}
for d in "$@"; do
  [ -f "$d/mutations.txt" ] || continue
  name=$(sed -n 's/^  name: "\(.*\)",/\1/p' "$d/package.velt")
  flat=${name//\//.} log=$WORK/$flat.log # (a name may have a / in it)
  (cd "$d" && "$ROOT/scripts/limit.pl" "${LIMIT:-60}" velt test) > "$log" 2>&1
  if grep -q 'limit: killed' "$log" || ! grep -q '^ok ' "$log"; then
    echo "BROKEN $name: none of its tests pass before any change, or not in time" >&2; touch "$WORK/bad"; continue
  fi
  grep 'limit: left running' "$log" | sed "s#^limit:#LEFT  $name: unchanged,#" >&2 && touch "$WORK/bad"
  failed "$log" > "$WORK/$flat.known"
  short "$log" | grep ' (build failed)$' > "$WORK/$flat.unbuilt"
  sed "s#^#KNOWN $name: fails unchanged: #" "$WORK/$flat.known" "$WORK/$flat.unbuilt" >&2
  elsewhere "$d" | sed "s#.*#$d/& |#" > "$WORK/$flat.elsewhere"
  grep -v '^#' "$d/mutations.txt" | grep -vE "^[^|]*/native/($others)/|^@($others) " | grep . | leave "$WORK/$flat.elsewhere" > "$WORK/$flat.lines"
  field < "$WORK/$flat.lines" | sort -u | while IFS= read -r test; do
    [ -e "$(passes "$test").log" ] || printf '%s\0' "$test"
  done | xargs -0 -n 1 -P "${JOBS:-3}" bash -c '[ $# = 0 ] || unbroken "$1"' _
  sed "s#^#$name|${d%/}|#" "$WORK/$flat.lines"
done | cat -n | sed 's/^ *\([0-9]*\)	/\1|/' | tr '\n' '\0' | xargs -0 -n 1 -P "${JOBS:-3}" bash -c '[ $# = 0 ] || { one "$1"; drop "${1%%|*}"; }' _
stray
[ ! -e "$WORK/bad" ]
