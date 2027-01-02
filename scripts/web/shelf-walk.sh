#!/usr/bin/env bash
# scripts/web/shelf-walk.sh: builds apps/shelf as its user would and walks through the running program in a browser: without scripts, and once more with the
# page's script, which shelf-script.mjs makes (shelf-walk.mjs).
# $WORKERS: the server's workers, 4. $BROWSER: the Chromium to use.
set -uo pipefail
cd "$(dirname "$0")/../.." || exit 1
source scripts/env.sh
root=$PWD; mkdir -p target/common
(cd apps/shelf && "$root/scripts/limit.pl" "${LIMIT:-400}" velt build -o "$root/target/common/shelf.program") || exit 1
scripts/limit.pl 120 node scripts/web/shelf-walk.mjs "$root/target/common/shelf.program" || exit 1
scripts/quick.sh tools > /dev/null && export COMMON_NODE=$root/target/common/node || exit 1
node scripts/web/shelf-script.mjs "$root/target/common/shelf-files" || exit 1
scripts/limit.pl 120 node scripts/web/shelf-walk.mjs "$root/target/common/shelf.program" "$root/target/common/shelf-files"
