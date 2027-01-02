#!/usr/bin/env bash
# scripts/no-views.sh: velvet/gpu and velvet/3d don't bring it about that an array may be a view of another. One cast of an `any` to
# an `f32[]` anywhere in a program, and each access to any `f32[]` looks whether that is one: World.update of 10,000 objects took twice as
# long (velt #7696; packages/gpu/src/held.velt has the way round). It shows in no test, but in the names of the built program.
# And that an app which uses no regular expression has none.
# (The apps with a <canvas3d> have such views still, by a rule of Velt's about `Proxy`: docs/velt-gaps.md.)
set -uo pipefail
cd "$(dirname "$0")/.."; source scripts/env.sh
work=$(mktemp -d) || exit 1; trap 'rm -rf "$work"' EXIT
# <name> <folder> <file>: the kinds of array of that program that may be views, a line each.
views() {
  mkdir "$work/$1"
  (cd "$2" && "$OLDPWD/scripts/limit.pl" "${LIMIT:-600}" velt build --release --backend cranelift "$3" -o "$work/$1/out") > "$work/$1/said" 2>&1 \
    || { cat "$work/$1/said" >&2; return 1; }
  cat "$work/$1"/*.o "$work/$1"/*.obj 2> /dev/null | grep -aoE 'arrayViewSyncAt_T[A-Za-z0-9_]+' | sort -u
  return 0
}
bad=0
printf 'const held: any[] = [[1.0 as f32] as f32[]];\nconst n = held[0] as f32[];\nconsole.log(n[0]);\n' > "$work/cast.velt"
cast=$(views cast . "$work/cast.velt") || exit 1
if ! grep -q '_T3f32$' <<< "$cast"; then echo "a program with the cast shows no view: Velt names them otherwise now, so this tells nothing"; exit 1; fi
# Any at all, where there are no components.
found=$(views objects . packages/3d/bench/objects.velt) || exit 1
if [ -n "$found" ]; then echo "gpu and velvet/3d (bench/objects.velt): an any is cast to one of these, or to an object with one:"; echo "$found"; bad=1; fi
# A game: water, plants, stones and sound, a `GpuFunction` over arrays, and figures over it, which are components. A field with an `f32[]` that isn't
# private in a class of ours is enough, or an object handed on as another type (packages/3d/src/tables.velt).
found=$(views valley apps/valley src/main.velt) || exit 1
found=$(grep '_T3f32$' <<< "$found")
if [ -n "$found" ]; then echo "a game (apps/valley/src/main.velt):"; echo "$found"; bad=1; fi
# With components there is a Proxy, and a field that isn't private is a cast too. (Core has some of its own, by its styles.)
found=$(views hello apps/hello src/main.velt) || exit 1
found=$(grep -E '_T3(f32|u32)$' <<< "$found")
if [ -n "$found" ]; then echo "a program with components (apps/hello):"; echo "$found"; bad=1; fi
# And as hello is built here: one regular expression in what every app has, and Velt's whole engine for them is in each of them. (packages/native/src/sign-kind.velt)
# The names of that engine in the program <name> that `views` has built: "some" or "none"; nothing when its names can't be read.
expressions() {
  local all=() f found
  for f in "$work/$1"/*.o "$work/$1"/*.obj; do [ ! -e "$f" ] || all+=("$f"); done
  [ ${#all[@]} != 0 ] || { echo "no-views: $1 has left no object file" >&2; return 1; }
  found=$(grep -aohE 'P5regexP|_V3std' "${all[@]}"); [ $? -le 1 ] || return 1
  case $found in *P5regexP*) echo some ;; *_V3std*) echo none ;; *) echo "no-views: $1 has no names of Velt's own" >&2; return 1 ;; esac
}
printf 'const WORD = /^[a-z]+$/;\nconsole.log(WORD.test(process.argv.join("")));\n' > "$work/word.velt"
views word . "$work/word.velt" > /dev/null || exit 1
[ "$(expressions word)" = some ] || { echo "a program with a regular expression shows none: Velt names its engine otherwise now, so this tells nothing"; bad=1; }
[ "$(expressions hello)" = none ] || { echo "apps/hello has a regular expression in it, out of a package that every app has"; bad=1; }
exit $bad
