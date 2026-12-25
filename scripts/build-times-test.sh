#!/usr/bin/env bash
# scripts/build-times-test.sh [file]: what build-times.pl reads in what the compiler prints (kept here, shortened), and its table.
# `file`: another build-times.pl to look at.
set -uo pipefail
cd "$(dirname "$0")/.."; read=$PWD/scripts/build-times.pl
[ $# = 0 ] || read=$(cd "$(dirname "$1")" && pwd)/${1##*/}
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
cd "$work" || exit 1
bad=0
is() { if [ "$2" = "$3" ]; then echo "ok   $1"; else printf 'FAIL %s:\n  %s\nnot\n  %s\n' "$1" "$2" "$3"; bad=1; fi; }
# <column> of the TSV in one.tsv
of() { awk -F'\t' -v name="$1" 'NR == 1 { for (i = 1; i <= NF; i++) if ($i == name) c = i } NR == 2 { print $c }' one.tsv; }
one() { { perl "$read" --head; perl "$read" --read "$@"; } > one.tsv; }
cat > build.log << 'END'
velt-sema: started over for: mismatched types
velt-sema: passes in order (>= 1 ms)
velt-sema:   round: first                         4153.2 ms
velt-sema:   round: grown throws sets             4265.9 ms
velt-sema: totals
velt-sema:   round: first                         4153.2 ms  x1
velt: stamp        0.526 ms  (cpu 7 ms, rss 17 MB, peak 17 MB)
velt: parse       30.459 ms  (cpu 22 ms, rss 42 MB, peak 42 MB)
velt: sema     28513.800 ms  (cpu 27000 ms, rss 2186 MB, peak 2187 MB)
velt: lower     1280.530 ms  (cpu 1430 ms, rss 2143 MB, peak 2292 MB)
velt: verify      43.320 ms  (cpu 90 ms, rss 2143 MB, peak 2292 MB)
velt: std cache     0.009 ms  (cpu 3 ms, rss 2143 MB, peak 2292 MB)
velt: optimize  1169.660 ms  (cpu 2700 ms, rss 2145 MB, peak 3072 MB)
velt:   inline             0.342 ms
velt:   verify           934.920 ms
velt: codegen   14890.600 ms  (122 of 1315 functions from the build cache; cpu 26400 ms)
velt:   functions      12598.300 ms
velt: write        0.525 ms  (cpu 1 ms, rss 5165 MB, peak 5530 MB)
velt: link       489.790 ms  (cpu 450 ms, rss 5165 MB, peak 5530 MB)
velt: total    46418.747 ms  (cpu 58189 ms)
velt: 30270 std lines loaded
velt: 75800 other lines loaded
velt: 2 sema rounds
END
one build.log pin hearth 1 first 0 46.6104
is "the seconds, of all and of the processor" "$(of seconds) $(of cpu)" "46.6 58.2"
is "the check, its rounds, and how often it started over" "$(of check) $(of rounds) $(of over)" "28.5 2 1"
is "lowering is with what it verifies and optimizes, without what those are made of" "$(of lower)" "2.5"
is "generating and linking" "$(of code_s) $(of link)" "14.9 0.5"
is "the most memory by the end of each" "$(of peak_check) $(of peak_lower) $(of peak)" "2187 3072 5530"
is "functions, and those that were kept" "$(of functions) $(of cached)" "1315 122"
is "lines" "$(of std_lines) $(of our_lines)" "30270 75800"
# One that is refused has no more than its check: its rounds are counted where the compiler doesn't say how many.
grep -E 'velt-sema|stamp|parse|: sema ' build.log > refused.log
one refused.log new kit 1 first 1 309
is "one that is refused" "$(of code) $(of seconds) $(of check) $(of rounds) $(of lower)$(of functions)" "1 309.0 28.5 2 "
: > empty.log; one empty.log new kit 1 again 0 0.24
is "one that says nothing" "$(of seconds) $(of check)$(of rounds)$(of peak)" "0.2 "
{ perl "$read" --head; perl "$read" --read build.log pin hearth 1 first 0 50; perl "$read" --read build.log pin hearth 2 first 0 40; perl "$read" --read build.log pin hearth 3 first 0 41; } > pin.tsv
{ perl "$read" --head; perl "$read" --read refused.log new hearth 1 first 1 60; } > new.tsv
perl "$read" pin.tsv new.tsv > table.txt
is "the best of three runs, and the median" "$(awk '$3 == "pin" { print $1, $2, $4, $5 }' table.txt)" "hearth first 40.0 41.0"
is "another compiler stands below it, and says that it refused" "$(awk 'NR == 3 { print $1, $2, $3, $4, $5 }' table.txt)" "hearth first new 60.0 REFUSED"
is "memory in GB" "$(awk 'NR == 2 { print $12, $13, $14 }' table.txt)" "2.14 3.00 5.40"
exit $bad
