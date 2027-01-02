#!/usr/bin/env bash
# scripts/lists-test.sh: lists.pl --check says so when a list and the code are two things, whichever of them was changed, and when there is something that it can't read.
set -uo pipefail
cd "$(dirname "$0")/.." || exit 2
work=$(mktemp -d) && [ -n "$work" ] || { echo "lists-test: no new folder" >&2; exit 2; }
trap 'rm -rf "$work"' EXIT
bad=0
anew() { rm -rf "$work/it"; mkdir -p "$work/it/docs"; for p in native kit platform scene; do mkdir -p "$work/it/packages/$p"; cp -R "packages/$p/src" "$work/it/packages/$p/"; done; cp docs/styles.md docs/kit.md "$work/it/docs/"; }
is() { # <what> <exit code> <a part of what is said>
  local said code; said=$(perl scripts/lists.pl --check "$work/it" 2>&1); code=$?
  if [ $code = "$2" ] && [[ $said == *"$3"* ]]; then echo "ok   $1"; else echo "FAIL $1: exit $code, \"${said:0:300}\""; bad=1; fi
}
# <file> <text> <its replacement>: a change that has to hit something.
change() { perl -0pi -e 'BEGIN { ($a, $b) = splice @ARGV, 0, 2 } $n = s/\Q$a\E/$b/; END { exit !$n }' "$2" "$3" "$work/it/$1" || { echo "FAIL there is no \"$2\" in $1"; bad=1; }; }
anew; is "both lists are what the code says" 0 ""
anew; change packages/kit/src/button.velt 'Square, for a picture alone.' 'Round.'; is "another word in the code is told of" 1 "docs/kit.md isn't what the code says"
anew; change packages/native/src/style.velt '  gap?: f64;' '  gap?: f64; hole?: f64;'; is "so is a new field of a style" 1 "docs/styles.md isn't what the code says"
anew; change docs/kit.md '"primary" when not said.' 'blue.'; is "so is a list that somebody wrote in" 1 "docs/kit.md isn't what the code says"
anew; change packages/kit/src/button.velt '  loading?: bool;' '  loading?: bool; } & Nobodys & {'; is "a type that it can't find ends it" 2 'what is the type "Nobodys" in kit/button?'
anew; change packages/kit/src/lib.velt 'export { Button, ButtonProps } from "./button";' ''; is "a component that isn't given out any more is told of" 1 "docs/kit.md"
anew; change packages/kit/src/button.velt 'export const Button = component<ButtonProps>(' 'export const Button = anotherWay<ButtonProps>('; is "a component that it can't read ends it" 2 "what is the kit's Button"
anew; change packages/native/src/jsx-runtime.velt '  text: Common;' '  text: Common; picture: Common;'; is "a tag without a part of the page ends it" 2 "<picture> takes Common"
anew; change packages/native/src/jsx-runtime.velt '  text: Common;' '  text: Valued;'; is "so does one that takes something else" 2 "<text> takes Valued"
anew; change packages/native/src/event.velt '  stop(): void {' $'  /** Far away. */\n  goes(\n    far: f64,\n    away: bool,\n  ): void {\n  }\n  stop(): void {'; is "a new word of an event is told of, also one over several lines" 1 "docs/styles.md isn't"
anew; change packages/native/src/event.velt '  stop(): void {' '  static far = 1; stop(): void {'; is "what an event has that it can't read ends it" 2 "what is this of a class? static far"
# The table and the tree have each a `LookProps` of their own file: what is said of one isn't the other's.
under() { awk -v h="## $1" '/^## / { on = $0 == h } on' "$work/it/docs/kit.md"; }
anew; change packages/kit/src/tree.velt "The tree's name, for a reader." "How the tree is called."; is "a word of the tree's own is told of" 1 "docs/kit.md isn't what the code says"
perl scripts/lists.pl "$work/it" && [[ $(under TreeView) == *"How the tree is called."* ]] && [[ $(under Table) != *"How the tree is called."* ]] && [[ $(under Table) == *'`fixedColumns`'* ]] && [[ $(under TreeView) != *'`fixedColumns`'* ]] \
  && echo "ok   two types of one name are two" || { echo "FAIL the table and the tree have what is the other's"; bad=1; }
exit $bad
