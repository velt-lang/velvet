#!/usr/bin/env bash
# scripts/web/shop-walk.sh [the shop's folder]: builds the shop as its user would and goes the way through it in a browser without scripts (shop-walk.mjs). The
# folder: another copy than apps/shop, as scripts/outside-test.sh keeps one in <folder>/apps/shop. $BROWSER: the Chromium to use.
set -uo pipefail
cd "$(dirname "$0")/../.." || exit 1
source scripts/env.sh
root=$PWD; mkdir -p target/common
shop=$(cd "${1:-apps/shop}" && pwd) || exit 1
(cd "$shop" && "$root/scripts/limit.pl" "${LIMIT:-400}" velt build -o "$root/target/common/shop.program") || exit 1
# (It reads its files from the folder that it is started in, whatever this shell has set for another shop.)
unset SHOP_FILES
cd "$shop" && "$root/scripts/limit.pl" 120 node "$root/scripts/web/shop-walk.mjs" "$root/target/common/shop.program"
