#!/usr/bin/env bash
# Downloads the people who walk in the city into the folder assets/people of the app, checked against a SHA-256. Without them the city's own
# figures walk alone. They are made from Microsoft's Rocketbox (MIT, see LICENSE.md and NOTICE.txt beside them) by
# people/convert.py. With a file as argument that is taken in place of the download.
set -euo pipefail
app=$(cd "$(dirname "$0")/.." && pwd)
out=$app/assets/people
mkdir -p "$app/assets"
# (They lay beside it before.)
if [ -e "$app/people/SUM" ] && [ ! -e "$out" ]; then mv "$app/people" "$out"; fi
sum=1469589da80c7bb665d07fd04d5ba5d7078e43300eab753a4d0f9841bf9ceaf3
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
