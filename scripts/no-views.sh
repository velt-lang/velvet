#!/usr/bin/env bash
# scripts/no-views.sh: no array of a program with velvet-gpu and velvet-scene3d may be a view of another. One cast of an `any` to an
# `f32[]` anywhere in it, and each access to any `f32[]` looks whether that is one: World.update of 10,000 objects took twice as long
# (velt #7696; packages/gpu/src/held.velt has the way round). It shows in no test, but in the names of the built program.
set -uo pipefail
cd "$(dirname "$0")/.."; source scripts/env.sh
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
scripts/limit.pl "${LIMIT:-600}" velt build --release --backend cranelift packages/scene3d/bench/objects.velt -o "$work/objects" > "$work/said" 2>&1 \
  || { cat "$work/said"; exit 1; }
objects=("$work"/*.o "$work"/*.obj)
# (World.update is in it: these are the files with the names.)
cat "${objects[@]}" 2> /dev/null > "$work/all"
grep -qa 'WorldM6update' "$work/all" || { echo "no names of functions in the built program: $(ls "$work")"; exit 1; }
views=$(grep -aoE 'arrayViewSyncAt_T[A-Za-z0-9_]+' "$work/all" | sort -u)
if [ -n "$views" ]; then
  echo "these arrays may be views (the type is behind _T and its length): somewhere an any is cast to one, or to an object with one"
  echo "$views"; exit 1
fi
