#!/usr/bin/env bash
# scripts/package.sh <app>: makes what somebody without Velt and without this repository can start, for the system it runs on:
# target/package/<Title>-<version>-<system> and its archives. <app> is a folder of apps/. Nothing is uploaded. The plan:
# docs/epics/E15-packaging.md.
# It packs the current commit, not what is only in the checkout, and builds it in one fixed folder outside anybody's home:
# a program of Velt's holds the whole paths of its sources. VELVET_PACKAGE_TOOLCHAIN (velvet) must have Velt's own linker.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd); cd "$root"
[ $# = 1 ] && [ -f "apps/$1/app.txt" ] || { echo "usage: scripts/package.sh <app>, one of:" apps/*/app.txt >&2; exit 2; }
app=$1
case "$(uname -s)" in
  Linux) system=linux ;;
  *) echo "package: only on Linux so far; for a Mac there is scripts/app.sh" >&2; exit 1 ;;
esac
# What the app says of itself: a line of app.txt, a text of package.velt.
says() { sed -n "s/^$1: *//p" "apps/$app/app.txt"; }
named() { sed -n "s/^  $1: \"\(.*\)\",\$/\1/p" "apps/$app/package.velt" | head -n 1; }
name=$(named name) version=$(named version) about=$(named description)
title=$(says title) category=$(says category) opens=$(says opens)
for it in name version about title category; do
  [ -n "${!it}" ] || { echo "package: apps/$app doesn't say its $it (app.txt, package.velt)" >&2; exit 1; }
done
[ -z "$(git status --porcelain)" ] || echo "package: what isn't committed doesn't go along"

work=/tmp/velvet-package
[ -d "$work" ] || mkdir -m 700 "$work"
[ -O "$work" ] && [ ! -L "$work" ] || { echo "package: $work is somebody else's" >&2; exit 1; }
source=$work/source
if [ -e "$source" ]; then rm -r "$source"; fi
mkdir "$source"
git archive HEAD | tar -x -C "$source"
(cd "$source" && scripts/fetch-native.sh > /dev/null)

echo "package: building $title $version"
built=$work/$name
(
  cd "$source"; source scripts/env.sh
  export VELT_TOOLCHAIN=${VELVET_PACKAGE_TOOLCHAIN:-velvet} VELT_LINKER=bundled
  velt install > /dev/null
  cd "apps/$app"; velt build --release --backend llvm -o "$built"
)

out=$root/target/package
mkdir -p "$out"
export root source built out app name version about title category opens
"scripts/package/$system.sh"
