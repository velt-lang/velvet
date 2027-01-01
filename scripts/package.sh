#!/usr/bin/env bash
# scripts/package.sh <app>: makes what somebody without Velt and without this repository can start, for the system it runs on:
# target/package/<Title>-<version>-<system> and its archives. <app> is a folder of apps/. Nothing is uploaded. The plan:
# docs/epics/E15-packaging.md.
# It takes Rust, for the graphics library (docs/wgpu-native.md). It packs the current commit, not what is only in the checkout, and builds it in one fixed folder outside anybody's home:
# a program of Velt's holds the whole paths of its sources. VELVET_PACKAGE_TOOLCHAIN (velvet) must have Velt's own linker, as on
# Linux the system's makes a program for that system and newer ones only; VELVET_PACKAGE_LINKER=system takes that one all the same.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd); cd "$root"
[ $# = 1 ] && { [ -f "apps/$1/app.config.velt" ] || [ -f "apps/$1/app.txt" ]; } || {
  echo "usage: scripts/package.sh <app>, one of:" apps/*/app.config.velt apps/*/app.txt >&2; exit 2; }
app=$1
# What the system knows about the app: app.config.velt (docs/epics/E15-app-config.md), or app.txt while an app still has that one.
[ ! -f "apps/$app/app.config.velt" ] || [ ! -f "apps/$app/app.txt" ] || {
  echo "package: apps/$app has app.config.velt and app.txt both. Keep one." >&2; exit 1; }
# $VELVET_VARIANT_PACKED: which copy of the app is packed, store when none is named. Another copy lands in a folder of its own.
variant=${VELVET_VARIANT_PACKED:-store}
case "$(uname -s)" in
  Linux) system=linux work=/tmp/velvet-package exe= ;;
  # The system's linker, as Velt's own can't link a large program for a Mac yet (velt #4905).
  Darwin) system=mac work=/tmp/velvet-package exe= VELVET_PACKAGE_LINKER=${VELVET_PACKAGE_LINKER:-system}
    export MACOSX_DEPLOYMENT_TARGET=11.0 ;;
  MINGW*|MSYS*) system=win work=/c/velvet-package exe=.exe ;; # (Git Bash's /tmp is in the user's own folder)
  *) echo "package: not on this system yet" >&2; exit 1 ;;
esac
[ -z "$(git status --porcelain)" ] || echo "package: what isn't committed doesn't go along"

# (Not by mkdir -m: Git Bash makes the folder and then says that it may not give it rights.)
[ -d "$work" ] || (umask 077; mkdir "$work")
# (Windows may say that the administrators own what one of them made.)
{ [ -O "$work" ] || [ $system = win ]; } && [ ! -L "$work" ] || { echo "package: $work is somebody else's" >&2; exit 1; }
source=$work/source
if [ -e "$source" ]; then rm -r "$source"; fi
mkdir "$source"
git archive HEAD | tar -x -C "$source"

# What the app says of itself. With an app.config.velt: its plan for this system and variant, whose files velvet-files writes
# (packages/app; nothing of the app is run for it, and nothing is written when something stops the plan). With an app.txt: a
# line of that, and a text of package.velt.
written=
if [ -f "apps/$app/app.config.velt" ]; then
  written=$work/written
  if [ -e "$written" ]; then rm -r "$written"; fi
  (
    cd "$source"; source scripts/env.sh
    velt install > /dev/null
    velt run packages/app/tools/velvet-files.velt -- "apps/$app" "${system/#win/windows}" --variant "$variant" --within "$source" \
      --out "$written" > /dev/null
  ) || { echo "package: apps/$app has no whole plan for $system / $variant" >&2; exit 1; }
  says() { sed -n "s/^$1: *//p" "$written/packed.txt"; }
  name=$(says name) version=$(says version) about=$(says about)
else
  [ "$variant" = store ] || { echo "package: apps/$app has an app.txt, which knows no variants" >&2; exit 1; }
  says() { sed -n "s/^$1: *//p" "apps/$app/app.txt"; }
  named() { sed -n "s/^  $1: \"\(.*\)\",\$/\1/p" "apps/$app/package.velt" | head -n 1; }
  name=$(named name) version=$(named version) about=$(named description)
  # (Its own number, or the one that all members of the workspace have.)
  [ "$version" != workspace ] || version=$(sed -n 's/^  version: "\(.*\)",$/\1/p' velt.workspace.velt)
fi
title=$(says title) id=$(says id) category=$(says category) opens=$(says opens)
for it in name version about title id category; do
  [ -n "${!it}" ] || { echo "package: apps/$app doesn't say its $it (app.config.velt or app.txt, package.velt)" >&2; exit 1; }
done

echo "package: building $title $version"
built=$work/$name$exe
(
  cd "$source"; source scripts/env.sh
  export VELT_TOOLCHAIN=${VELVET_PACKAGE_TOOLCHAIN:-velvet} VELT_LINKER=${VELVET_PACKAGE_LINKER:-bundled}
  velt install > /dev/null
  cd "apps/$app"; velt build --release --backend llvm -o "$built"
)

out=$root/target/package
# (The store's copy where it always was; another one apart, so that none is taken for it.)
[ "$variant" = store ] || out=$out/$variant
mkdir -p "$out"
export root source built out app name version about title id category opens written variant
"scripts/package/$system.sh"
