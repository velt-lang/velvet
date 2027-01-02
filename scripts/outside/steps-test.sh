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
for it in "start.md scripts/outside/start" "window.md scripts/outside/window" "full-stack.md $full"; do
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
# parts.pl, over the pages and a file for their blocks: one block more, one less.
parts() { # <what> <exit code> <a part of what is said>
  local said code; said=$(perl scripts/outside/parts.pl "$work/out" "$work/root" 2>&1); code=$?
  if [ $code = "$2" ] && [[ $said == *"$3"* ]]; then echo "ok   $1"; else echo "FAIL $1: exit $code, \"${said:0:300}\""; bad=1; fi
}
mkdir -p "$work/root/packages/one" "$work/root/docs/framework" "$work/root/scripts/outside/parts"
printf '%s\n' '```ts' 'first' '```' '```sh' 'velt run' '```' '```tsx' 'second' '```' > "$work/root/packages/one/README.md"
printf '%s\n' 'before' '//= packages/one/README.md 2' 'after' > "$work/root/scripts/outside/parts/one.velt"
parts "a block stands in its program" 0 "2 blocks of code, each in a program"
[ "$(tr '\n' ' ' < "$work/out/one.velt")" = "before second after " ] || { echo "FAIL the program is another: $(cat "$work/out/one.velt")"; bad=1; }
printf '%s\n' '```velt' 'third' '```' >> "$work/root/packages/one/README.md"
parts "a block that no program has is named" 1 "packages/one/README.md 3: no file of scripts/outside/parts has this block"
printf '%s\n' '```ts' 'first' '```' > "$work/root/packages/one/README.md"
parts "a block that isn't there any more is named" 1 "one.velt: there is no block packages/one/README.md 2"
exit $bad
