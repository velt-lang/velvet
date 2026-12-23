#!/usr/bin/env bash
# Downloads the people who walk in the city into apps/neon/people, checked against a SHA-256. Without them the city's own
# figures walk alone. They are made from Microsoft's Rocketbox (MIT, see LICENSE.md and NOTICE.txt beside them) by
# people/convert.py. With a file as argument that is taken in place of the download.
set -euo pipefail
out=$(cd "$(dirname "$0")/.." && pwd)/people
sum=88432cf5a4c61dbded24d877b45a9aad1f9199fcf986535b0ddfd8bcbbc77c7d
if [ "$(cat "$out/SUM" 2>/dev/null)" = "$sum" ]; then exit 0; fi
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
if [ $# -gt 0 ]; then
  cp "$1" "$tmp/people.tar.gz"
else
  curl -fsSL https://github.com/velt-lang/velvet/releases/download/saltlight-people-1/saltlight-people.tar.gz > "$tmp/people.tar.gz"
fi
echo "$sum  $tmp/people.tar.gz" | shasum -a 256 -c - >/dev/null
mkdir "$tmp/x"; tar -xzf "$tmp/people.tar.gz" -C "$tmp/x"
rm -rf "$out"; mv "$tmp/x" "$out"
echo "$sum" > "$out/SUM"
