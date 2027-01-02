#!/usr/bin/env bash
# scripts/outside-test.sh --packages [new folder]: the separate trial with a local directory registry.
# scripts/outside-test.sh --start | --full | --window | --game [new folder]: each step of docs/start.md, docs/full-stack.md, docs/window.md or docs/game.md, as scripts/outside/start.sh says.
# scripts/outside-test.sh [folder that isn't there yet, to keep it]: Velvet as somebody uses it who has no checkout to work in, in a new
# folder outside this one, in three parts:
# - the app that README.md begins with, made as its part "Your own app" says it: its files and its commands are taken from there, word by
#   word but for where the clone lies, and `velt run`, for which it is checked, built, and drawn off the screen;
# - our apps that name Velvet by version (velvet-version.pl finds them), their files as Git knows them and one package.local.velt above
#   them that leads to packages/. Each is installed and checked with its tests. One is built too, another one with each commit, and one file of its
#   tests is run and one of its tools or benches checked, by turns as well: all tests of the largest take ten minutes. With $APP (its
#   folder's name) it is that one, with all of them. An import by a path out of it is to be refused.
# - the blocks of code in the packages' pages, in docs/framework and in docs/kit.md that are only a part of something, each in a program (outside/parts.pl), and
#   the first examples of the packages that aren't published, which publish-rehearsal.sh leaves out.
# With $WEB=1 hello is also built for a browser and opened there.
# Nothing of scripts/env.sh is there but the compiler; only tests with pictures get its fonts, as the pictures kept were made with them.
# A minute or two; the first time more, for our C and the graphics library, which takes Rust.
# (It tests the packages as they lie here. It takes a velt whose package manager follows a path into another workspace.)
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
mode=checkout
if [ "${1:-}" = --packages ]; then mode=packages; shift; fi
if [ "${1:-}" = --start ]; then mode=start; shift; fi
if [ "${1:-}" = --full ]; then mode=full; shift; fi
if [ "${1:-}" = --window ]; then mode=window; shift; fi
if [ "${1:-}" = --game ]; then mode=game; shift; fi
if [ $# = 0 ]; then top=$(mktemp -d); trap 'rm -rf "$top"' EXIT; else mkdir "$1"; top=$(cd "$1" && pwd); fi
case "$(uname -s)" in
  MINGW*|MSYS*) root=$(cygpath -m "$root") top=$(cygpath -m "$top") ;;
esac
case "$top/" in "$root"/*) echo "outside-test: $top lies in the checkout" >&2; exit 2 ;; esac
if [ "$mode" = start ] || [ "$mode" = full ] || [ "$mode" = window ] || [ "$mode" = game ]; then
  # (The compiler of this checkout, or the one that $VELVET_TOOLCHAIN names, and Velt's packages.)
  source "$root/scripts/env.sh"
  bash "$root/scripts/outside/start.sh" "$root" "$top" "$mode" & trial=$!
  trap 'kill "$trial"; wait "$trial"; exit 143' INT TERM
  wait "$trial" && exit 0 || exit $?
fi
if [ "$mode" = packages ]; then
  bash "$root/scripts/outside/packages.sh" "$root" "$top"
  exit 0
fi
# (The compiler is the one that README.md's first block names, whatever was chosen before.)
looks=$(source "$root/scripts/env.sh"; echo "VELVET_PICTURES=${VELVET_PICTURES:-}"; echo "FONTCONFIG_FILE=${FONTCONFIG_FILE:-}")
# (But how much a program may take stays: it is the machine's, and where the card is software an app's pictures need more.)
for name in $(env | sed -n 's/^\(VELVET_[A-Z_]*\)=.*/\1/p' | grep -vx VELVET_MEMORY) FONTCONFIG_FILE; do unset "$name"; done
# (No package comes from a registry: one that isn't here is missed.)
export VELT_REGISTRY=http://127.0.0.1:9
app=$top/counter

# readme <which>: that block of code in README.md's part "Your own app", counted from 1.
readme() {
  awk -v n="$1" '/^## / { on = $0 == "## Your own app" } on && /^```/ { in_it = !in_it; if (in_it) i++; next } on && in_it && i == n' "$root/README.md"
}
old() { echo "outside-test: README.md, \"Your own app\": $1" >&2; exit 1; }
readme 1 | grep -qx 'git clone https://github.com/velt-lang/velvet' || old "the first block doesn't clone Velvet"
cd "$top"; eval "$(readme 1 | grep -v '^git clone ')"
[ "$PWD" = "$(cd "$app" && pwd)" ] && [ -d src ] || old "its first block doesn't lead into a folder counter with src"
readme 2 > package.velt; grep -q 'name: "counter"' package.velt || old "the second block isn't package.velt"
readme 3 | sed "s#\"\.\./velvet/#\"$root/#" > package.local.velt; grep -qF "\"$root/packages/" package.local.velt || old "the third block doesn't lead to the clone"
# The app as README.md begins with it, and the same component drawn without a window: the button's colour is to be where the button is.
awk '/^```tsx/ { on = 1; next } /^```/ { if (on) exit } on' "$root/README.md" > "$app/src/main.velt"
grep -q 'const Counter = component' "$app/src/main.velt" || { echo "outside-test: README.md has no Counter any more" >&2; exit 1; }
{
  printf '%s\n' 'import { encodePng, picture } from "velvet/testkit";' 'import { writeFileSync } from "velt/fs";'
  sed '/^async function main/,$d' "$app/src/main.velt" | sed 's/, run,/,/'
  cat <<'V'
async function main() {
  const drawn = picture(320.0, 200.0, () => <Counter />);
  writeFileSync("counter.png", encodePng(drawn));
  const at = (x: i64, y: i64): string => {
    const i = (y * drawn.width + x) * 4;
    return drawn.pixels.slice(i, i + 3).join();
  };
  // (Two pixels a point: near the button's right end, and the window's corner.)
  let button = 0;
  for (let y: i64 = 0; y < drawn.height; y++) {
    button += at(560, y) === "51,85,170" ? 1 : 0;
  }
  let dark = 0;
  for (let x: i64 = 48; x < 200; x++) {
    dark += at(x, 64) === at(4, 4) ? 0 : 1;
  }
  // (Without the text the button would stand there, and be counted as it.)
  if (button < 40 || dark < 10 || at(560, 64) !== "255,255,255" || at(4, 4) !== "255,255,255") {
    console.error(`it isn't the counter: ${button} lines of the button, ${dark} dots of the text, corner ${at(4, 4)}`);
    process.exit(1);
  }
  console.log(`drawn: ${drawn.width} x ${drawn.height}`);
}
V
} > "$app/src/drawn.velt"

said=$top/said; mkdir "$said"
log() { echo "${1//[^a-zA-Z0-9]/-}.txt"; }
step() { # <what> <command …>
  local name=$1 from=$SECONDS; shift
  local log; log=$said/$(log "$name")
  if "$root/scripts/limit.pl" "${LIMIT:-300}" "$@" > "$log" 2>&1; then echo "ok   outside: $name $((SECONDS - from))s"
  else echo "FAIL outside: $name"; grep -v 'unsafe' "$log" | grep -A 12 -E 'error|FAILED|limit:|panic' | head -n 40; return 1; fi
}
cd "$app"
while read -r line; do
  case $line in
    "export "*) eval "$line"; echo "     outside: with $(velt --version)" ;;
    "velt run") step check velt check src/main.velt < /dev/null; step "debug build" velt build < /dev/null; ran=1 ;;
    velt\ *) step "${line#velt }" $line < /dev/null ;;
    *) old "what is to be done with \"$line\"?" ;;
  esac
done <<< "$(readme 4)"
[ -n "${ran:-}" ] || old "the app isn't started"
# (What draws without a window is a package more, which only this test takes.)
sed -i.bak 's#^  dependencies: { #&"velvet/testkit": "^'"$(sed -n 's/^  version: "\(.*\)",$/\1/p' "$root/velt.workspace.velt")"'", #' package.velt
step "a picture" velt run src/drawn.velt

cd "$root"
apps=(); while read -r a; do apps+=("${a#apps/}"); done < <(perl scripts/velvet-version.pl --apps)
[ ${#apps[@]} != 0 ] || { echo "outside-test: no app names Velvet by version" >&2; exit 1; }
turn=$(git rev-list --count HEAD)
one=${APP:-${apps[$((turn % ${#apps[@]}))]}}
case " ${apps[*]} " in *" $one "*) ;; *) echo "outside-test: $one isn't one of ${apps[*]}" >&2; exit 2 ;; esac
mkdir "$top/apps"
cat > "$top/apps/package.local.velt" <<P
import type { LocalPackage } from "velt/package";

export const local: LocalPackage = { dependencies: { "velvet/native": { path: "$root/packages/native" } } };
P
for a in "${apps[@]}"; do (cd apps && git ls-files -z -- "$a" | tar --null -T - -cf - | tar -C "$top/apps" -xf -); done
perl "$root/scripts/outside/parts.pl" "$top/apps/parts" "$root" || { echo "FAIL outside: the docs' blocks"; exit 1; }
# (Of a file of Velt the compiler says that it takes something out of the app's folder; of its other scripts nobody would.)
for a in "${apps[@]}"; do perl "$root/scripts/outside/reaches.pl" "$top/apps/$a" || { echo "FAIL outside: $a takes something out of its folder"; exit 1; }; done
# (What an app is built from that it makes itself, as tune does of the gallery beside it: its tools/copies.velt.)
of() {
  cd "$top/apps/$1" || return; step "$1, install" velt install || return
  [ ! -e tools/copies.velt ] || step "$1, its copies" velt run tools/copies.velt || return
  step "$1, check" velt check
}
# (All at once: limit.pl lets as many begin as there are places.)
# (Each file by itself: in one program they would be a page, a window and a game at once.)
blocks() {
  local f bad=0 n=0 tests=0 said_it; cd "$top/apps/parts" || return; step "the docs' blocks, install" velt install || return
  while read -r f; do
    n=$((n + 1))
    case $f in
      tests/*) tests=$((tests + 1)); said_it=$said/$(log "the docs' blocks, $f")
        step "the docs' blocks, $f" velt test "$f" < /dev/null && grep -q '^test result: ok. [1-9]' "$said_it" || { echo "FAIL outside: no test of $f ran"; bad=1; } ;;
      *) step "the docs' blocks, $f" velt check "$f" < /dev/null || bad=1 ;;
    esac
  done < programs
  [ $n != 0 ] && [ $tests != 0 ] || { echo "FAIL outside: none of the docs' blocks was looked at"; return 1; }
  return $bad
}
# The first example of a package that isn't published: no rehearsal of publishing takes it alone, so it is checked here.
firsts() {
  local p name to needs bad=0 n=0
  for p in $(cd "$root" && grep -l '^  private: true,' packages/*/package.velt); do
    name=$(basename "$(dirname "$p")") to=$top/apps/first-$(basename "$(dirname "$p")"); n=$((n + 1)); mkdir "$to"
    perl "$root/scripts/publish/first-example.pl" "$root/packages/$name" "$to" > "$to/commands" || { echo "FAIL outside: the first example of $name"; bad=1; continue; }
    needs=$(sed -n "s#^add .*\(velvet/[a-z0-9/-]*\)\$#\"\1\": \"^$number\",#p" "$to/commands" | sort -u | tr '\n' ' ')
    NEEDS=$needs perl -pi -e 's/^\};$/  dependencies: { $ENV{NEEDS}},\n};/' "$to/package.velt"
    (cd "$to" && step "the first example of $name, install" velt install && step "the first example of $name" velt check) || bad=1
  done
  [ $n != 0 ] || { echo "FAIL outside: no package is private any more: this goes"; return 1; }
  return $bad
}
number=$(sed -n 's/^  version: "\(.*\)",$/\1/p' "$root/velt.workspace.velt")
at=(); for a in "${apps[@]}"; do (of "$a") & at+=($!); done
blocks & at+=($!)
firsts & at+=($!)
bad=0; for p in "${at[@]}"; do wait "$p" || bad=1; done
[ $bad = 0 ] || exit 1
cd "$top/apps/$one"
# (What apps share is no program: it has no file to begin with.)
if [ -e src/main.velt ] || grep -q '^  entry: ' package.velt; then step "$one, debug build" velt build; fi
# those <file …>: the ones of them that are there, each in a line; only one of them, by turns, unless the app was named.
those() {
  local there=() f; for f in "$@"; do [ ! -e "$f" ] || there+=("$f"); done
  [ ${#there[@]} != 0 ] || return 0
  if [ -n "${APP:-}" ]; then printf '%s\n' "${there[@]}"; else echo "${there[$((turn / ${#apps[@]} % ${#there[@]}))]}"; fi
}
# (`velt check` alone looks at src/ and tests/.)
while read -r f; do [ -z "$f" ] || step "$one, $f" velt check "$f" < /dev/null; done <<< "$(those tools/*.velt bench/*.velt)"
# (One a line, as a path may have a space in it.)
with=(); while read -r v; do case $v in *=) ;; *) with+=("$v") ;; esac; done <<< "$looks"
tests=(tests/*.test.velt)
# (Those of tune that need its copies, so that `velt test` by itself doesn't take them: as in scripts/tune.sh.)
if [ "$one" = tune ]; then
  for f in tests/moves.velt tests/drops.velt tests/adds.velt; do
    [ -f "$f" ] || { echo "FAIL outside: $one has no $f any more"; exit 1; }
    tests+=("$f")
  done
fi
while read -r f; do
  [ -n "$f" ] || continue
  step "$one, $f" env ${with[@]+"${with[@]}"} velt test "$f" < /dev/null
  grep -q '^test result: ok' "$said/$(log "$one, $f")" || { echo "FAIL outside: no test in $f of $one ran"; exit 1; }
done <<< "$(those "${tests[@]}")"
# In a browser ($WEB=1: some minutes, and Chromium): hello, from its folder alone, is built for one, opened, pressed and read.
if [ "${WEB:-}" = 1 ]; then
  cd "$top/apps/hello"
  LIMIT=1800 step "hello, built for a browser" velt build --release --host velvet/wasm
  step "hello, in a browser" node "$root/scripts/web/app-test.mjs" target/velt/hello-web "$root/scripts/web/hello-steps.mjs" "$said"
  grep -v '^web-test' "$said/$(log "hello, in a browser")"
  node "$root/scripts/web/page-folder.mjs" . target/velt/hello-web target/velt/hello-page > /dev/null
  step "hello, while it loads" node "$root/scripts/web/app-test.mjs" target/velt/hello-page "$root/scripts/web/loading-steps.mjs"
  cd "$top/apps/$one"
fi
# Can this fail? What the checkout would find beside the app isn't there.
printf '%s\n' 'import { vec3 } from "../../../packages/math/src/vec3";' 'export const out = vec3(0.0, 0.0, 0.0);' > src/leaves.velt
if "$root/scripts/limit.pl" "${LIMIT:-300}" velt check src/leaves.velt > "$said/leaves.txt" 2>&1; then
  echo "FAIL outside: an import out of $one was found"; exit 1
elif ! grep -q 'packages/math/src/vec3' "$said/leaves.txt"; then echo "FAIL outside: what is wrong with an import out of $one?"; cat "$said/leaves.txt"; exit 1; fi
echo "ok   outside: an import out of $one is refused"
printf '%s\n' 'import { until } from "../../../scripts/web/browser.mjs";' > src/leaves.mjs
if perl "$root/scripts/outside/reaches.pl" "$top/apps/$one" > "$said/reaches.txt"; then echo "FAIL outside: a script that reaches out of $one wasn't seen"; exit 1
elif ! grep -q 'src/leaves.mjs: ../../../scripts/web/browser.mjs leads out' "$said/reaches.txt"; then echo "FAIL outside: what is wrong with a script that reaches out of $one?"; cat "$said/reaches.txt"; exit 1; fi
echo "ok   outside: so is a script that reaches out of it"
