#!/usr/bin/env bash
# common/page/changed-breaks.sh: proves that changed.sh can fail: each line below is a break of the page's script, made in a copy, with the kind and the way
# that has to be red then; with nothing changed that kind and way has to be green first. Needs what scripts/quick.sh web makes. A minute.
#   <file of packages/web/browser> | <text> | <its replacement> | <kind> <way>
set -uo pipefail
cd "$(dirname "$0")/../.."; source scripts/env.sh
root=$PWD; work=$root/target/common; export COMMON_NODE=$work/node VELVET_ROOT=$root
[ -x "$work/server.program" ] || { echo "changed-breaks.sh: run scripts/quick.sh web first"; exit 2; }
copy=$work/changed-breaks; mkdir -p "$copy"
bad=0; tried=0
# <script> <kind> <way>: how the common apps end with that script.
ends() { CHANGE=$2 SERVER=$work/server.program MODES=$3 node common/page/run.mjs "$1" > "$copy/run.log" 2>&1; }
while IFS= read -r line; do
  case $line in '#   packages/'*) ;; *) continue ;; esac
  line=${line#'#   '}; tried=$((tried + 1))
  file=${line%% | *}; rest=${line#* | }; text=${rest%% | *}; rest=${rest#* | }; instead=${rest%% | *}; read -r kind way <<< "${rest#* | }"
  if ! ends "$work/apps.js" "$kind" "$way"; then echo "BAD  $kind $way is red with nothing changed: $(tail -n 1 "$copy/run.log")"; bad=1; continue; fi
  rm -rf "${copy:?}/browser"; cp -R "$root/packages/web/browser" "$copy/browser"
  FILE="$copy/browser/${file#packages/web/browser/}" TEXT=$text INSTEAD=$instead perl -0pi -e 'BEGIN { $n = 0 } $n += s/\Q$ENV{TEXT}\E/$ENV{INSTEAD}/g; END { exit($n ? 0 : 3) }' "$copy/browser/${file#packages/web/browser/}" \
    || { echo "STALE $file: there is no such text: $text"; bad=1; continue; }
  node common/page/build.mjs "$copy/browser" "$copy/apps.js" > "$copy/build.log" 2>&1 || { echo "BAD  $file: $text: doesn't build: $(tail -n 2 "$copy/build.log")"; bad=1; continue; }
  ends "$copy/apps.js" "$kind" "$way"; code=$?
  if [ $code = 1 ] && grep -q '^page: .* [1-9][0-9]* red$' "$copy/run.log"; then echo "ok   $file: $text -> $instead: $kind $way is red"
  else echo "BAD  $file: $text -> $instead: $kind $way ended with $code: $(tail -n 1 "$copy/run.log")"; bad=1; fi
done < "$0"
[ $tried -gt 0 ] || { echo "BAD  no line was tried"; bad=1; }
exit $bad
#   packages/web/browser/cursor.ts | if (data.startsWith(s)) next.splitText | if (true) next.splitText | translated changed
#   packages/web/browser/cursor.ts | this.rest(n); | this.next = n; | spaced changed
#   packages/web/browser/block.ts | if (!got.found || wrong(el, name, fixed[name])) | if (false) | added changed
#   packages/web/browser/block.ts | if (hole.node?.parentNode === null) lost( | if (false) lost( | replaced later
#   packages/web/browser/block.ts | if (p?.nodeType) return p; | if (false) return p; | following later
