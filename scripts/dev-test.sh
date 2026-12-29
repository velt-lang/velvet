#!/usr/bin/env bash
# scripts/dev-test.sh: what dev.sh and mutate.sh say of tests that don't build and of programs left running, on packages
# made for it, and what they keep.
set -uo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
mkdir -p "$work/packages" "$work/third_party"; cp -R scripts "$work/scripts"
cat > "$work/velt.workspace.velt" << 'END'
import type { Workspace } from "velt/package";

export const workspace: Workspace = { members: ["packages/*"] };
END
# <name> <what sum returns>: a package with two programs of tests, of which only one uses sum.
package() {
  local d=$work/packages/$1; mkdir -p "$d/src" "$d/tests"
  printf 'import type { Package } from "velt/package";\n\nexport const pkg: Package = {\n  name: "%s",\n  version: "0.1.0",\n};\n' "$1" > "$d/package.velt"
  printf 'export function sum(a: i64, b: i64): i64 {\n  return %s;\n}\n' "$2" > "$d/src/lib.velt"
  printf 'import { expect, it } from "velt/test";\nimport { sum } from "../src/lib";\n\nit("adds", () => {\n  expect(sum(2, 3)).toBe(5);\n});\n' > "$d/tests/sum.test.velt"
  printf 'import { expect, it } from "velt/test";\n\nit("is there", () => {\n  expect(1).toBe(1);\n});\n' > "$d/tests/other.test.velt"
}
package whole 'a + b'; package wrong 'a - b'; package unbuilt '"a" + b'; package half '"a" + b'
rm "$work/packages/unbuilt/tests/other.test.velt"
# One program that only names the files of its tests: when that doesn't build, the compiler we pin says nothing of it.
package silent '"a" + b'; package names 'a + b'
for p in silent names; do
  d=$work/packages/$p/tests; rm "$d/other.test.velt"; mv "$d/sum.test.velt" "$d/sum.velt"; echo 'import "./sum";' > "$d/all.test.velt"
  printf "packages/$p/src/lib.velt | a + b | %s\n" '"a" + b' 'a - b' > "$work/packages/$p/mutations.txt"
done
# Nor of one that has no test for this system, which is well.
package elsewhere 'a + b'; printf 'import { it } from "velt/test";\n\nif (false) {\n  it("is elsewhere", () => {});\n}\n' > "$work/packages/elsewhere/tests/none.test.velt"
# Two without a test that `velt test` finds: one has none, the other has a script of its own for them.
package bare 'a + b'; rm -r "$work/packages/bare/tests"
package tune 'a + b'; rm "$work/packages/tune/tests/other.test.velt"; mv "$work/packages/tune/tests/sum.test.velt" "$work/packages/tune/tests/sum.velt"
# One whose break leaves a program running, in its group or out of it.
package leaves 'a + b'
# And one whose break is noticed and leaves nothing.
package clean 'a + b'; echo 'packages/clean/src/lib.velt | a + b | a - b' > "$work/packages/clean/mutations.txt"
cat > "$work/packages/leaves/tests/other.test.velt" << 'END'
import { expect, it } from "velt/test";
import { spawn } from "velt/process/child";
import { sum } from "../src/lib";

it("starts one", () => {
  const n = sum(2, 3);
  if (n !== 5) {
    const own = n < 0 ? "setpgrp;" : "";
    const _ = spawn("perl", ["-e", `${own} sleep 60`, process.argv[0]], { stdout: "ignore", stderr: "ignore" });
  }
  expect(n).toBe(5);
});
END
printf 'packages/leaves/src/lib.velt | a + b | %s\n' 'a - b' 'b - a' > "$work/packages/leaves/mutations.txt"
# Also when the test file that notices it runs alone.
echo 'packages/leaves/src/lib.velt | a + b | a * b | packages/leaves/tests/other.test.velt' >> "$work/packages/leaves/mutations.txt"
# One where a test fails and another is left out.
package lacks 'a - b'
printf 'import { it } from "velt/test";\n\nconsole.log("skipped (no cat) purrs");\nit("is there", () => {});\n' > "$work/packages/lacks/tests/other.test.velt"
bad=0
# <name> <exit code wanted> <lines it says, a pattern each …>, of what is in $work/out with exit code $code.
is() {
  local name=$1 want=$2 p; shift 2
  [ "$code" = "$want" ] || { echo "FAIL $name: exit $code, not $want"; cat "$work/out"; bad=1; return; }
  for p; do grep -qE -- "$p" "$work/out" || { echo "FAIL $name: nothing like $p"; cat "$work/out"; bad=1; return; }; done
  echo "ok   $name"
}
dev() { "$work/scripts/dev.sh" "$@" > "$work/out" 2>&1; code=$?; }
dev test whole; is "tests that pass" 0 '^ok   test whole' '^whole: ok\. 2 passed'
dev test wrong; is "a test that fails" 1 '^FAIL test wrong' '^FAILED adds'
dev test lacks; is "what is left out beside a test that fails" 1 '^FAILED adds' '^lacks: FAILED\. 1 passed; 1 failed.*; 1 LEFT OUT: no cat'
dev test unbuilt; is "tests that don't build" 1 '^FAIL test unbuilt' '^FAILED .*sum\.test\.velt \(build failed\)' 'error: mismatched types'
dev test half; is "tests that don't build beside some that pass" 1 '^FAIL test half' '^FAILED .*sum\.test\.velt \(build failed\)'
dev test silent; is "one of which the compiler says nothing" 1 '^FAIL test silent' '^FAILED .*all\.test\.velt \(build failed\)'
dev test whole silent; is "one good package doesn't hide it" 1 '^ok   test whole' '^FAIL test silent'
dev test elsewhere; is "one without a test for this system is well" 0 '^elsewhere: ok\. 2 passed'
dev test bare; is "a package without tests" 1 '^FAIL test bare' '^FAILED no test ran'
dev test whole tune; is "one whose tests another script runs" 1 '^ok   test whole' '^FAIL test tune' '^Its tests: scripts/tune\.sh test'
dev test; is "of all packages, those are only named" 1 '^none test bare' '^none test tune' '^ok   test whole' '^FAIL test wrong'
dev check bare; is "its types are checked all the same" 0 '^ok   check bare'
dev check unbuilt; is "a package that doesn't build" 1 '^FAIL check unbuilt'
"$work/scripts/mutate.sh" packages/names > "$work/out" 2>&1; code=$?
is "a break that doesn't build" 1 '^STALE names: "a \+ b" -> ""a" \+ b" does not compile' '^ok    names: "a \+ b" -> "a - b" is noticed'
"$work/scripts/mutate.sh" packages/clean > "$work/out" 2>&1; code=$?
is "breaks that are all noticed and leave nothing" 0 '^ok    clean: "a \+ b" -> "a - b" is noticed'
# On Windows neither is seen yet (limit-windows.cs).
case "$(uname -s)" in MINGW*|MSYS*) ;; *)
  "$work/scripts/mutate.sh" packages/leaves > "$work/out" 2>&1; code=$?
  is "a break that leaves a program running" 1 '^LEFT  leaves: "a \+ b" -> "b - a": left running: [0-9]+, for [0-9:]+, perl -e  sleep 60' '^LEFT  [0-9]+, perl -e setpgrp; sleep 60' '^LEFT  leaves: "a \+ b" -> "a \* b": left running: '
  if ps -axo command= | grep -F ' sleep 60 ' | grep -qF '/tests/other_test'; then echo "FAIL it still runs"; bad=1; else echo "ok   none of them still runs"; fi ;;
esac
keeps() { if grep -qE -- "$2" "$work/target/logs/$1" 2> /dev/null; then echo "ok   keeps $1"; else echo "FAIL keeps no $1 with $2"; bad=1; fi; }
keeps test-whole.log '^ok adds'; keeps test-silent.log 'error: mismatched types'; keeps check-unbuilt.log 'error: mismatched types'
exit $bad
