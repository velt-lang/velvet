#!/usr/bin/env bash
# scripts/outside/steps-test.sh: what steps.pl notices in a guide, and that it says so when it couldn't compare; and that parts.pl misses no block.
set -uo pipefail
cd "$(dirname "$0")/../.." || exit 2
work=$(mktemp -d) && [ -n "$work" ] || { echo "steps-test: no new folder" >&2; exit 2; }
trap 'rm -rf "$work"' EXIT
bad=0 full="scripts/outside/full scripts/outside/start/4"
is() { # <what> <exit code> <a part of what is said> <page> <folders …>
  local what=$1 want=$2 part=$3 said code; shift 3
  said=$(perl scripts/outside/steps.pl "$@" 2>&1); code=$?
  if [ $code = "$want" ] && [[ $said == *"$part"* ]]; then echo "ok   $what"; else echo "FAIL $what: exit $code, \"${said:0:300}\""; bad=1; fi
}
for it in "start.md scripts/outside/start" "window.md scripts/outside/window" "game.md scripts/outside/game" "full-stack.md $full"; do
  # shellcheck disable=SC2086
  set -- $it; page=docs/$1; shift; is "$page shows all" 0 "each shows all" "$page" "$@"
done
# One link less at the step that goes on from the first hour's: its new file is named nowhere.
sed 's#(../scripts/outside/full/1/public/books.css)#(elsewhere)#' docs/full-stack.md > "$work/page.md"
# shellcheck disable=SC2086
is "a new file that no link leads to is named" 1 "of public/books.css" "$work/page.md" $full
# shellcheck disable=SC2016
sed 's/`src\/main.velt` has done/It has done/' docs/start.md > "$work/page.md"
is "a file that goes without a word is named" 1 "doesn't say that src/main.velt goes" "$work/page.md" scripts/outside/start
# A find or a diff that fails says nothing, which is no word for "the same".
mkdir "$work/bin"
for it in find diff; do
  printf '#!/bin/sh\nexit 2\n' > "$work/bin/$it"; chmod +x "$work/bin/$it"
  PATH="$work/bin:$PATH" is "a $it that fails is told of" 2 "ended with 2, so nothing is known" docs/start.md scripts/outside/start
  rm "$work/bin/$it"
done
# parts.pl, over a page and a program for its blocks: each way in which a block could get past it.
fence='```' page=$work/root/packages/one/README.md own=$work/root/scripts/outside/parts
parts() { # <what> <exit code> <a part of what is said>
  local said code; said=$(perl scripts/outside/parts.pl "$work/out" "$work/root" 2>&1); code=$?
  if [ $code = "$2" ] && [[ $said == *"$3"* ]]; then echo "ok   $1"; else echo "FAIL $1: exit $code, \"${said:0:300}\""; bad=1; fi
}
# The page with two blocks, of which the second is in src/one.velt, and what is given besides.
anew() {
  rm -rf "$work/root"; mkdir -p "$(dirname "$page")" "$work/root/docs/framework" "$own/src"
  printf '%s\n' "${fence}ts" 'first' "$fence" "${fence}sh" 'velt run' "$fence" "${fence}tsx" 'second' "$fence" "$@" > "$page"
  printf '%s\n' 'before' '//= packages/one/README.md 2' 'after' > "$own/src/one.velt"
}
anew; parts "a block stands in its program" 0 "2 blocks of code, each in a program"
[ "$(tr '\n' ' ' < "$work/out/src/one.velt")" = "before second after " ] && [ "$(cat "$work/out/programs")" = src/one.velt ] || { echo "FAIL the program is another: $(cat "$work/out/src/one.velt")"; bad=1; }
missed="packages/one/README.md 3: no program of scripts/outside/parts has this block"
anew "${fence}velt" third "$fence"; parts "a block that no program has is named" 1 "$missed"
anew " ${fence}ts" third " $fence"; parts "one that is set in by a space too" 1 "$missed"
anew "${fence}ts " third "$fence "; parts "one with a space behind its kind too" 1 "$missed"
anew "${fence}ts title=\"a\"" third "$fence"; parts "one with more behind its kind too" 1 "$missed"
anew '~~~ts' third '~~~'; parts "one between other signs too" 1 "$missed"
anew "${fence}typescript" third "$fence"; parts "one of a kind that nobody tries is told of" 1 'a block of "typescript", which nobody tries'
anew "$fence" third "$fence"; parts "one without a kind too" 1 'a block of "", which nobody tries'
anew "${fence}ts" third; parts "one that doesn't end too" 1 "line 10: a block that doesn't end"
# (A package's first example is a block of ts or tsx, as first-example.pl takes it. Before it, or where there is none, a block of velt is a part as any other.)
anew; printf '%s\n' "${fence}velt" 'first' "$fence" > "$page"; rm "$own/src/one.velt"; echo 'nothing' > "$own/src/none.velt"
parts "a package without an example has none that is left out" 1 "packages/one/README.md 1: no program"
anew; printf '%s\n' "${fence}ts" 'first' "$fence" > "$page"; parts "a block that isn't there any more is named" 1 "src/one.velt: there is no block packages/one/README.md 2"
# What nobody compiles tries nothing.
anew; mv "$own/src/one.velt" "$own/notes.txt"; echo 'nothing' > "$own/src/none.velt"; parts "a block in a file that is no program is named" 1 "notes.txt: nobody compiles this file"
anew; mv "$own/src/one.velt" "$own/src/one.ts"; echo 'nothing' > "$own/src/none.velt"; parts "so is one in a .ts that no program takes in" 1 "src/one.ts: nobody compiles this file"
echo 'import { one } from "./one";' > "$own/src/none.velt"; parts "one in a .ts that a program takes in is tried" 0 "each in a program"
echo '// import { one } from "./one";' > "$own/src/none.velt"; parts "one that only a comment takes in isn't" 1 "src/one.ts: nobody compiles this file"
anew; rm "$own/src/one.velt"; parts "without a program nothing is tried" 1 "there is no program at all"
anew; rm -r "$own"; parts "nor without their folder" 2 "can't read"
exit $bad
