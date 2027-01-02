#!/usr/bin/env bash
# scripts/live-chain.sh <folder> [build|dev]: live values for once whole, from the command in the code editor to the end of the app, with the
# compiler that scripts/env.sh names: how long each step takes, and pictures of the editor and the app into that folder. No window is
# opened: both draw on the graphics card alone (apps/code/bench/chain.velt, apps/tune/tools/off-screen.velt). It is no test, and nothing runs it
# by itself: it builds the gallery twice, or with "dev" lets `velt dev` bring in what is saved, and breaks the editor at its end: nothing
# that it started may be left then. All of it happens in a copy of what is committed, which is gone at the end.
# The folder is for this alone: app.txt, want and started in it are taken away first.
set -euo pipefail
out=$(mkdir -p "$1" && cd "$1" && pwd -P)
cd "$(dirname "$0")/.."; source scripts/env.sh; root=$VELVET_ROOT
tmp=${TMPDIR:-/tmp}; made=$(mktemp -d "${tmp%/}/live-chain.XXXXXX") && [ -n "$made" ] && [ -d "$made" ] || { echo "live-chain: no new folder in $tmp" >&2; exit 1; }
# (By the name that it was made with, whatever becomes of it below.)
trap 'rm -rf "$made"' EXIT
copy=$(cd "$made" && pwd -P)
# (Git Bash: its programs take C:/…, and others nothing else.)
if command -v cygpath > /dev/null; then copy=$(cygpath -m "$copy"); out=$(cygpath -m "$out"); fi
git archive HEAD | tar -C "$copy" -xf -; scripts/take-graphics.sh "$copy"
# (Its apps are to use the packages beside them: scripts/env.sh.)
cp apps/package.local.velt "$copy/apps/"
cp "$copy/apps/tune/tools/off-screen.velt" "$copy/apps/tune/src/live.velt"
# (There it is part of the app, and what only the app's tools use is no longer for them alone.)
perl -0pi -e 's/\n  devDependencies: \{(.*?)\n?\s*\},//s or die; my $tools = $1; s/(\n  dependencies: \{.*?),?\s*\},/$1,$tools },/s or die' \
  "$copy/apps/tune/package.velt"
rm -f "$out/app.txt" "$out/want" "$out/started"
way=${2:-build}
(cd "$copy/apps/code" && "$root/scripts/limit.pl" 1200 velt build --release --backend cranelift bench/chain.velt -o "$copy/chain")
echo "$(git log -1 --format=%h), $(velt --version)"
code=0; LIVE_CHAIN=$out "$root/scripts/limit.pl" 2000 "$copy/chain" "$copy" "$out" "$way" || code=$?
if [ "$way" != dev ]; then exit $code; fi
# (Broken before its end, it fails here.)
[ -s "$out/started" ] || { echo "it didn't come to its end (exit $code)"; exit 1; }
here() { # those of them that still run
  if command -v tasklist > /dev/null; then
    # (With this variable Git Bash leaves "/NH" as it is, whatever else is set. An error is no answer: it counts as one that is left.)
    while read -r id; do
      said=$(MSYS_NO_PATHCONV=1 tasklist /NH /FI "PID eq $id" 2>&1) || said="$id: tasklist failed: $said"
      tr -d '\r' <<< "$said" | grep -w "$id" || true
    done < "$out/started"
  else
    while read -r id; do ps -o pid=,comm= -p "$id" || true; done < "$out/started"
  fi
}
for ((tenths = 0; tenths < 100; tenths++)); do
  left=$(here)
  if [ -z "$left" ]; then echo "  after the editor broke nothing was left within $tenths tenths of a second"; exit 0; fi
  sleep 0.1
done
echo "left 10 s after the editor broke:"; echo "$left"; exit 1
