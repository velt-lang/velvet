#!/usr/bin/env bash
# scripts/outside-test.sh [folder that isn't there yet, to keep it]: Velvet as somebody uses it who has no checkout to work in. In a new
# folder outside this one it makes a project that names Velvet's packages in its own package.velt, with the first app of README.md, checks
# it, builds it, and draws it off the screen. Nothing of scripts/env.sh is there. Some 30 seconds; the first time more, for our C.
# (By path, so it tests the packages as they lie here. It takes a velt whose package manager follows a path into another workspace.)
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
if [ $# = 0 ]; then app=$(mktemp -d); trap 'rm -rf "$app"' EXIT; else mkdir "$1"; app=$(cd "$1" && pwd); fi
case "$(uname -s)" in
  MINGW*|MSYS*) root=$(cygpath -m "$root") app=$(cygpath -m "$app") library=wgpu_native.dll ;;
  Darwin) library=libwgpu_native.dylib ;;
  *) library=libwgpu_native.so ;;
esac
case "$app/" in "$root"/*) echo "outside-test: $app lies in the checkout" >&2; exit 2 ;; esac
for name in $(env | sed -n 's/^\(VELVET_[A-Z_]*\)=.*/\1/p'); do unset "$name"; done
# (The one thing that a user has to be told of today: the packages don't bring the graphics library yet.)
export VELVET_WGPU_LIB=$root/third_party/bin/$library

mkdir "$app/src"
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

cd "$app"
step() {
  local name=$1 from=$SECONDS; shift
  if "$root/scripts/limit.pl" "${LIMIT:-300}" "$@" > "$app/said.txt" 2>&1; then echo "ok   outside: $name $((SECONDS - from))s"
  else echo "FAIL outside: $name"; grep -v 'unsafe' "$app/said.txt" | head -n 30; exit 1; fi
}
step install velt install
step check velt check src/main.velt
step "debug build" velt build src/main.velt -o counter
step "a picture" velt run src/drawn.velt
