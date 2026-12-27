#!/usr/bin/env bash
# scripts/no-editor.sh: that no app which is given to people lets an editor change its values while it runs. That end of the connection
# (packages/tune/src/live/app-end.velt) belongs to the runtime for development alone. Two looks at it: nobody else imports it, and
# a text that only it has isn't in the built programs, neither in an app nor in the editor, which has the other end.
set -uo pipefail
cd "$(dirname "$0")/.."; source scripts/env.sh
bad=0
found=$(git grep -nE 'live/app-end"' -- 'apps/*.velt' 'packages/*.velt' ':!apps/tune/*' ':!packages/tune/src/*' ':!packages/tune/bench/*' ':!packages/tune/tests/*')
found+=$(git grep -nE '/app-end"' -- 'packages/tune/src/*.velt')
if [ -n "$found" ]; then echo "the app's end of live editing is imported by"; echo "$found"; bad=1; fi
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
mark="this editor didn't start the app"
# has <name> <folder> <file>: whether that program has the text. Ends all of it when it can't be built.
has() {
  (cd "$2" && "$OLDPWD/scripts/limit.pl" "${LIMIT:-900}" velt build --release --backend cranelift "$3" -o "$work/$1") > "$work/$1.said" 2>&1 \
    || { echo "$1 can't be built:"; tail -n 20 "$work/$1.said"; exit 1; }
  grep -qaF "$mark" "$work/$1" "$work/$1.exe" 2> /dev/null
}
if ! has running packages/tune bench/live-app.velt; then
  echo "a program with the app's end doesn't show it: its text is another by now, so this tells nothing"; exit 1
fi
if has hello apps/hello src/main.velt; then echo "apps/hello lets an editor in"; bad=1; fi
if has code apps/code src/main.velt; then echo "apps/code lets an editor in"; bad=1; fi
exit $bad
