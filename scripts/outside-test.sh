#!/usr/bin/env bash
# scripts/outside-test.sh [folder that isn't there yet, to keep it]: Velvet as somebody uses it who has no checkout to work in, in a new
# folder outside this one, in two parts:
# - a project that names Velvet's packages by path, with the first app of README.md: checked, built, and drawn off the screen;
# - our apps that name Velvet by version (velvet-version.pl finds them), their files as Git knows them and one package.local.velt above
#   them that leads to packages/. Each is installed and checked with its tests. One is built too, another one with each commit, and one file of its
#   tests is run and one of its tools or benches checked, by turns as well: all tests of the largest take ten minutes. With $APP (its
#   folder's name) it is that one, with all of them. An import by a path out of it is to be refused.
# Nothing of scripts/env.sh is there but the compiler; only tests with pictures get its fonts, as the pictures kept were made with them.
# A minute or two; the first time more, for our C and the graphics library, which takes Rust.
# (It tests the packages as they lie here. It takes a velt whose package manager follows a path into another workspace.)
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
if [ $# = 0 ]; then top=$(mktemp -d); trap 'rm -rf "$top"' EXIT; else mkdir "$1"; top=$(cd "$1" && pwd); fi
case "$(uname -s)" in
  MINGW*|MSYS*) root=$(cygpath -m "$root") top=$(cygpath -m "$top") ;;
esac
case "$top/" in "$root"/*) echo "outside-test: $top lies in the checkout" >&2; exit 2 ;; esac
looks=$(source "$root/scripts/env.sh"; echo "VELVET_PICTURES=${VELVET_PICTURES:-}"; echo "FONTCONFIG_FILE=${FONTCONFIG_FILE:-}")
for name in $(env | sed -n 's/^\(VELVET_[A-Z_]*\)=.*/\1/p') FONTCONFIG_FILE; do unset "$name"; done
# (No package comes from a registry: one that isn't here is missed.)
export VELT_REGISTRY=http://127.0.0.1:9
app=$top/counter

mkdir -p "$app/src"
cat > "$app/package.velt" <<P
import type { Package } from "velt/package";

export const pkg: Package = {
  name: "counter",
  version: "0.1.0",
  jsx: { importSource: "velvet" },
  allowNative: ["velvet-gpu", "velvet-platform", "velvet-text"],
  dependencies: { velvet: { path: "$root/packages/ui" }, "velvet-testkit": { path: "$root/packages/testkit" } },
};
P
# The app as README.md shows it, and the same component drawn without a window: the button's colour is to be where the button is.
awk '/^```tsx/ { on = 1; next } /^```/ { if (on) exit } on' "$root/README.md" > "$app/src/main.velt"
grep -q 'const Counter = component' "$app/src/main.velt" || { echo "outside-test: README.md has no Counter any more" >&2; exit 1; }
{
  printf '%s\n' 'import { encodePng, picture } from "velvet-testkit";' 'import { writeFileSync } from "velt/fs";'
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
step install velt install
step check velt check src/main.velt
step "debug build" velt build src/main.velt -o counter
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

export const local: LocalPackage = { dependencies: { velvet: { path: "$root/packages/ui" } } };
P
for a in "${apps[@]}"; do (cd apps && git ls-files -z -- "$a" | tar --null -T - -cf - | tar -C "$top/apps" -xf -); done
of() { (cd "$top/apps/$1" && step "$1, install" velt install && step "$1, check" velt check); }
# (All at once: limit.pl lets as many begin as there are places.)
at=(); for a in "${apps[@]}"; do of "$a" & at+=($!); done
bad=0; for p in "${at[@]}"; do wait "$p" || bad=1; done
[ $bad = 0 ] || exit 1
cd "$top/apps/$one"
step "$one, debug build" velt build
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
while read -r f; do
  step "$one, $f" env ${with[@]+"${with[@]}"} velt test "$f" < /dev/null
  grep -q '^test result: ok' "$said/$(log "$one, $f")" || { echo "FAIL outside: no test in $f of $one ran"; exit 1; }
done <<< "$(those tests/*.test.velt)"
# Can this fail? What the checkout would find beside the app isn't there.
printf '%s\n' 'import { vec3 } from "../../../packages/math/src/vec3";' 'export const out = vec3(0.0, 0.0, 0.0);' > src/leaves.velt
if "$root/scripts/limit.pl" "${LIMIT:-300}" velt check src/leaves.velt > "$said/leaves.txt" 2>&1; then
  echo "FAIL outside: an import out of $one was found"; exit 1
elif ! grep -q 'packages/math/src/vec3' "$said/leaves.txt"; then echo "FAIL outside: what is wrong with an import out of $one?"; cat "$said/leaves.txt"; exit 1; fi
echo "ok   outside: an import out of $one is refused"
