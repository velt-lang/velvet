#!/usr/bin/env bash
# scripts/build-times.sh <velt> [program …]: how long that compiler takes for our large programs, and its most memory. <velt> is
# the program itself (…/bin/velt). All of the programs below when none is named. A table, and the same as TSV in $OUT
# (target/build-times-<version>.tsv), to be laid beside another compiler's: scripts/build-times.pl <a.tsv> <b.tsv>.
#
# For each program, one after the other: a FIRST build, with an empty VELT_HOME and no target folder; the same AGAIN; one after a
# changed line of its OWN; one after a changed line of CORE; and `velt check` alone. The first build $RUNS (3) times, what comes after
# it twice where that took less than $TWICE (120) seconds and once otherwise. The table has the best and the median. $STEPS names
# those wanted after the first ("again own core check").
#
# $TREE (this checkout) is the repository whose commit $COMMIT (HEAD) is built, in a copy: nothing is changed in it. The copies and
# their VELT_HOME are in a folder of our own in $TMPDIR, which goes at the end. The C compiler that Velt would fetch into an empty
# VELT_HOME is the user's, or $VELT_ZIG: a first build is without the network. Nothing limits the memory here (as limit.pl does), and
# nothing else should run beside it.
set -uo pipefail
[ $# -gt 0 ] && [ -x "$1" ] || { sed -n '2,5s/^# //p' "$0"; exit 2; }
velt=$(cd "$(dirname "$1")" && pwd)/${1##*/}; shift
here=$(cd "$(dirname "$0")" && pwd); tree=$(cd "${TREE:-$here/..}" && pwd); commit=${COMMIT:-HEAD}
# <program> | <folder> | <file, - for the package> | <file to check, - for the same> | <a file of its own> | <text> | <its
# replacement> | <more for velt build>. (The table is a file of the kit: what is built is the program that tests it.)
programs() {
  cat << 'END'
table | packages/kit | tests/table.velt | src/table.velt | packages/kit/src/table.velt | const STEP = 10.0; | const STEP = 11.0; |
hearth | apps/player | - | - | apps/player/src/deck.velt | const AGAIN = 3.0; | const AGAIN = 3.5; |
saltlight | apps/neon | - | - | apps/neon/src/aura.velt | const LATE = 0.5; | const LATE = 0.6; |
kit | packages/kit | tests/all.test.velt | - | packages/kit/src/spinner.velt | const TURN: f64 = 0.8; | const TURN: f64 = 0.9; |
gallery | apps/gallery | - | - | apps/gallery/src/motion.velt | const DOT: f64 = 24.0; | const DOT: f64 = 25.0; |
core | packages/core | tests/all.test.velt | - | packages/core/tests/solid.velt | const SIDE: f64 = 200.0; | const SIDE: f64 = 201.0; |
hearth-release | apps/player | - | - | apps/player/src/deck.velt | const AGAIN = 3.0; | const AGAIN = 3.5; | --release --backend llvm
gallery-release | apps/gallery | - | - | apps/gallery/src/motion.velt | const DOT: f64 = 24.0; | const DOT: f64 = 25.0; | --release --backend llvm
END
}
core='packages/core/src/field.velt | const BLINK: f64 = 0.53; | const BLINK: f64 = 0.54;'
trim() { sed -E 's/^ +//; s/ +$//' <<< "$1"; }
part() { trim "$(cut -d'|' -f"$2" <<< "$1")"; }
[ $# -gt 0 ] || while read -r p; do set -- "$@" "$(part "$p" 1)"; done < <(programs)
version=$("$velt" --version | sed -E 's/.*\(([^ ]+).*/\1/') || exit 1
out=${OUT:-$tree/target/build-times-$version.tsv}; mkdir -p "$(dirname "$out")"
if [ -z "${VELT_ZIG:-}" ]; then
  for z in "${VELT_HOME:-$HOME/.velt}"/cache/zig/*/*/zig{,.exe}; do [ -x "$z" ] && export VELT_ZIG=$z; done
  [ -n "${VELT_ZIG:-}" ] || echo "build-times: no zig here, so each first build fetches one (VELT_ZIG names yours)" >&2
fi
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
export VELT_SEMA_TIMINGS=1; unset VELT_TOOLCHAIN
# Changes <file> of the copy: <text> to <replacement>, which has to be there once.
change() {
  FROM=$2 TO=$3 perl -0pi -e '$n = s/\Q$ENV{FROM}\E/$ENV{TO}/g; END { exit($n == 1 ? 0 : 9) }' "$1" ||
    { echo "build-times: no \"$2\", or more than one, in ${1#"$copy"/}" >&2; exit 1; }
}
steps=" ${STEPS-again own core check} "; wanted() { [[ $steps == *" $1 "* ]]; }
# <step> <argument of velt …>: runs it in the program's folder and adds its line to $out.
step() {
  local name=$1 log=$work/log from to; shift
  from=$(perl -MTime::HiRes=time -e 'print time')
  (cd "$copy/$folder" && "$velt" "$@") > "$log" 2>&1; local code=$?
  to=$(perl -MTime::HiRes=time -e 'print time')
  [ -z "${LOGS:-}" ] || { mkdir -p "$LOGS"; cp "$log" "$LOGS/$version-$program-$run-$name.log"; }
  perl "$here/build-times.pl" --read "$log" "$version" "$program" "$run" "$name" "$code" "$(perl -e 'print $ARGV[1] - $ARGV[0]' "$from" "$to")" | tee -a "$out.part" |
    awk -F'\t' '{ print "  " $2 " " $4 ", run " $3 ": " $6 " s" ($5 == 0 ? "" : ", REFUSED") }' >&2
}
: > "$out.part"
echo "# velt $version, our $(git -C "$tree" rev-parse --short=8 "$commit"), $(uname -sm), $(getconf _NPROCESSORS_ONLN) cores" | tee "$out.head" >&2
for program in "$@"; do
  line=$(programs | grep "^$program |") || { echo "build-times: no program is called $program" >&2; exit 2; }
  folder=$(part "$line" 2); file=$(part "$line" 3); [ "$file" != - ] || file=
  checked=$(part "$line" 4); [ "$checked" != - ] || checked=$file
  read -ra more <<< "$(part "$line" 8)"
  for ((run = 1; run <= ${RUNS:-3}; run++)); do
    copy=$work/$program-$run; export VELT_HOME=$work/home-$program-$run; mkdir -p "$copy" "$VELT_HOME"
    git -C "$tree" archive "$commit" | tar -xf - -C "$copy"; ln -s "$tree/third_party" "$copy/third_party"
    whole=$file
    case $file in
      # It only names the files of its tests: `velt test` makes a program of that, and `velt build` wants a main.
      *.test.velt) whole=${file%.test.velt}-whole.velt; printf 'import "./%s";\nfunction main() {}\n' "$(basename "$file" .velt)" > "$copy/$folder/$whole" ;;
    esac
    build=(build ${whole:+"$whole"} --timings ${more[@]+"${more[@]}"}); began=$SECONDS
    step first "${build[@]}"; took=$((SECONDS - began))
    if [ $run = 1 ] || { [ $run = 2 ] && [ $took -lt "${TWICE:-120}" ]; }; then
      ! wanted again || step again "${build[@]}"
      change "$copy/$(part "$line" 5)" "$(part "$line" 6)" "$(part "$line" 7)"; ! wanted own || step own "${build[@]}"
      change "$copy/$(part "$core" 1)" "$(part "$core" 2)" "$(part "$core" 3)"; ! wanted core || step core "${build[@]}"
      [ ${#more[@]} -gt 0 ] || ! wanted check || step check check ${checked:+"$checked"} -v
    fi
    rm -rf "$copy" "$VELT_HOME"
  done
done
{ cat "$out.head"; perl "$here/build-times.pl" --head; cat "$out.part"; } > "$out"; rm "$out.part" "$out.head"
perl "$here/build-times.pl" "$out"
