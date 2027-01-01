#!/usr/bin/env bash
# scripts/dev.sh check|test|build [package …]: runs velt's command for each package (all when none
# is named) at the same time, at most $JOBS (3) at once, each for at most
# $LIMIT (90) seconds, and prints what failed: the failed tests, then the end of the output ($LINES_SHOWN, 60).
# Exit 1 if any did, also when no test ran in a package that was named; when all are run, that one only says "none".
# The whole output of each package's last run stays in target/logs/<command>-<package>.log, with "-" for each "/" in its name.
set -uo pipefail
cd "$(dirname "$0")/.."; source scripts/env.sh
cmd=$1; shift
names=("$@"); named=$#
if [ ${#names[@]} = 0 ]; then
  while read -r n; do names+=("$n"); done < <(sed -n 's/^  name: "\(.*\)",/\1/p' packages/*/package.velt apps/*/package.velt)
fi
out=$(mktemp -d); trap 'rm -rf "$out"' EXIT
# Whether each program of tests in log $1 told something; it is named there where it didn't.
told() { [ "$cmd" != test ] || { perl scripts/silent.pl "$1" > "$1.told"; local all=$?; mv "$1.told" "$1"; return $all; }; }
# The folder of package $1. (An app that is no member of the workspace isn't found by its name, so all run in their own.)
folder() { local f; f=$(grep -slxF "  name: \"$1\"," packages/*/package.velt apps/*/package.velt); [ -n "$f" ] && dirname "$f"; }
# What velt says in the folder of package $1.
says() { cd "$(folder "$1" || echo /nowhere)" && "$root/scripts/limit.pl" "${LIMIT:-90}" velt "$cmd"; }
# One package: "ok", "FAIL", or "none" where no test ran, which `velt test` doesn't mind.
one() {
  local p=$1 f=${1//\//-} s=$SECONDS word=FAIL
  if (says "$p") > "$out/$f" 2>&1 && told "$out/$f"; then
    word=ok
    if [ "$cmd" = test ] && ! grep -q "test result" "$out/$f"; then
      word=none
      if [ "$named" != 0 ]; then
        word=FAIL
        echo "FAILED no test ran: \`velt test\` finds no file *.test.velt in it" >> "$out/$f"
        [ "$p" != tune ] || echo "Its tests: scripts/tune.sh test" >> "$out/$f"
      fi
    fi
  fi
  [ $word != FAIL ] || touch "$out/failed"
  echo "$(printf '%-4s' $word) $cmd $p $((SECONDS-s))s"
  cp "$out/$f" "$logs/$cmd-$f.log"
}
logs=target/logs; mkdir -p "$logs"
root=$PWD; export root out cmd logs named; export -f told folder says one
# (core, the kit and heapcount one after the other, in one job: the compiler takes 8 to 9 GB for each. limit.pl)
jobs=(); large=()
for p in "${names[@]}"; do case $p in velvet/native|velvet/kit|velvet/heapcount) large+=("$p") ;; *) jobs+=("$p") ;; esac; done
[ ${#large[@]} = 0 ] || jobs=("$(IFS=,; echo "${large[*]}")" ${jobs[@]+"${jobs[@]}"})
# (The name as an argument of its own: with -I{} macOS's xargs takes no command of more than 255 bytes.)
printf '%s\n' "${jobs[@]}" | xargs -P "${JOBS:-3}" -n 1 bash -c \
  'for p in ${1//,/ }; do one "$p"; done' _ \
  || touch "$out/failed"
for p in "${names[@]}"; do [ -e "$out/${p//\//-}" ] || { echo "FAIL $cmd $p: it never ran"; touch "$out/failed"; }; done
echo "whole logs: $logs/$cmd-<package>.log"
if [ -e "$out/failed" ]; then
  for f in "$out"/*; do grep -qE 'error|FAIL|panic|limit:' "$f" 2>/dev/null && { echo "== ${f##*/}"; awk '/^FAILED/ { on = 1 } /^(ok|running|skipped|did nothing|test result)/ { on = 0 } on' "$f" | cut -c1-300 | head -60; tail -n "${LINES_SHOWN:-60}" "$f"; }; done
fi
# (Also when something failed: what was left out isn't green then either.)
# What was left out, and why: "skipped (why) what" of what `velt test` didn't count, "did nothing (why) what" of a test that
# found that out while it ran. `velt test` counts that one as passed, and here it isn't.
for f in "$out"/*; do
  result=$(grep "test result" "$f" | tail -1) || continue
  left=$(sed -n -E 's/^(skipped|did nothing) \(([^)]*)\).*/\2/p' "$f" | sort | uniq -c | sed 's/^ *\([0-9]*\) \(.*\)/; \1 LEFT OUT: \2/' | tr -d '\n')
  result=$(N=$(grep -c '^did nothing (' "$f") perl -pe 's/(\d+)(?= passed)/$1 - $ENV{N}/e' <<< "$result")
  echo "${f##*/}: ${result#test result: }$left"
done
[ ! -e "$out/failed" ]
