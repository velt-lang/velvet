#!/usr/bin/env bash
# scripts/web/cabins-walk.sh: builds apps/cabins as its user would and walks through the running program in a browser: without scripts, and once more with the
# page's script, which cabins-script.mjs makes (cabins-walk.mjs). $BROWSER: the Chromium to use.
set -uo pipefail
cd "$(dirname "$0")/../.." || exit 1
source scripts/env.sh
root=$PWD; mkdir -p target/common
(cd apps/cabins && "$root/scripts/limit.pl" "${LIMIT:-600}" velt build -o "$root/target/common/cabins.program") || exit 1
scripts/quick.sh tools > /dev/null && export COMMON_NODE=$root/target/common/node || exit 1
node scripts/web/cabins-script.mjs "$root/target/common/cabins-files" || exit 1
bad=0
scripts/limit.pl 120 node scripts/web/cabins-walk.mjs "$root/target/common/cabins.program" "$root/apps/cabins/public" plain || bad=1
scripts/limit.pl 120 node scripts/web/cabins-walk.mjs "$root/target/common/cabins.program" "$root/target/common/cabins-files" scripted || bad=1
exit $bad
