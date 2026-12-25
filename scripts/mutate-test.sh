#!/usr/bin/env bash
# scripts/mutate-test.sh: what mutate.sh says of a break, on a package made for it with a line for each case.
set -uo pipefail
cd "$(dirname "$0")/.."; source scripts/env.sh
work=$(mktemp -d) aside=$(mktemp -d); trap 'rm -rf "$work" "$aside"' EXIT # (aside: copies made in what is copied would never end)
real=$(command -v velt); export real
t=packages/tiny; mkdir -p "$work/$t/src" "$work/$t/tests" "$work/third_party" "$work/bin"
cp -R scripts "$work/scripts"
cat > "$work/velt.workspace.velt" << 'END'
import type { Workspace } from "velt/package";

export const workspace: Workspace = { members: ["packages/*"] };
END
cat > "$work/$t/package.velt" << 'END'
import type { Package } from "velt/package";

export const pkg: Package = {
  name: "tiny",
  version: "0.1.0",
};
END
cat > "$work/$t/src/lib.velt" << 'END'
export function sum(a: i64, b: i64): i64 {
  return a + b;
}
export function bits(a: i64, b: i64): i64 {
  return a | b;
}
export function least(a: i64, b: i64): i64 {
  return a < b ? a : b;
}
export function unseen(): i64 {
  return 7;
}
END
printf 'import "./sums";\nimport "./rest";\nimport "./needs";\n' > "$work/$t/tests/all.test.velt"
cat > "$work/$t/tests/sums.velt" << 'END'
import { expect, it } from "velt/test";
import { sum } from "../src/lib";

it("adds", () => {
  expect(sum(2, 3)).toBe(5);
});
END
cat > "$work/$t/tests/rest.velt" << 'END'
import { describe, expect, it } from "velt/test";
import { bits, least } from "../src/lib";

describe("rest", () => {
  it("puts bits together", () => {
    expect(bits(1, 6)).toBe(7);
  });
  it("finds the least", () => {
    expect(least(1, 6)).toBe(1);
    expect(least(6, 1)).toBe(1);
  });
});
END
# Fails by itself, so that nothing it says of a break counts.
cat > "$work/$t/tests/needs.velt" << 'END'
import { expect, it } from "velt/test";
import { sum } from "../src/lib";

it("fails always", () => {
  expect(sum(1, 1)).toBe(3);
});
END
l=$t/src/lib.velt
case "$(uname -s)" in Darwin) here=@mac ;; Linux) here=@linux ;; *) here=@win ;; esac
cat > "$work/$t/mutations.txt" << END
$l | a + b | a - b | $t/tests/sums.velt
$l | a + b | a + a | $t/tests/rest.velt
$l | a + b | b + b | $t/tests/needs.velt
$l | a < b ? a : b | a
$here $l | a < b ? a : b | b
$l | a < b ? a : b | b | b | $t/tests/rest.velt
$l | a +  | $t/tests/none.velt
$l | a +  |  | $t/tests/sums.velt
$l | a +  | "a" + | $t/tests/sums.velt
$l | return 7; | return 8; | $t/tests/sums.velt
$l | return 7; | return 70; // killed
$l | return 9; | return 8; | $t/tests/sums.velt
END
# A compiler that is ended before it has said anything, for the line that says so. It also counts the copies of breaks that
# are there, and waits for its end when it is told to.
cat > "$work/bin/velt" << 'END'
#!/usr/bin/env bash
ls "$WORK" | grep -c '^[0-9]' >> "$COPIES"
if [ -n "${WAITS:-}" ]; then echo $$ >> "$WAITS"; exec sleep 600; fi
if grep -rqs '// killed' --include=lib.velt "$PWD"; then printf 'running x.test.velt\nFAILED x.test.velt (build failed)\n\ntest result: FAILED. 0 passed; 1 failed\n'; exit 1; fi
exec "$real" "$@"
END
chmod +x "$work/bin/velt"
export PATH=$work/bin:$PATH LIMIT=${LIMIT:-90} TMPDIR=$aside COPIES=$aside/copies
JOBS=2 "$work/scripts/mutate.sh" "$t" > "$work/out" 2>&1; code=$?
bad=0
says() { if grep -qxF -- "$2" "$work/out"; then echo "ok   $1"; else echo "FAIL $1: no line: $2"; bad=1; fi; }
says "the file it names notices it, by itself" "ok    tiny: \"a + b\" -> \"a - b\" is noticed (by $t/tests/sums.velt alone)"
says "one that names the wrong file is noticed by all tests" "ok    tiny: \"a + b\" -> \"a + a\" is noticed, but not by $t/tests/rest.velt"
says "and the line that is right is printed" "LINE  $l | a + b | a + a | $t/tests/sums.velt"
says "a file that fails unchanged is said to" "ALONE $t/tests/needs.velt doesn't pass by itself with nothing changed: for its breaks all tests run"
says "and decides nothing" "ok    tiny: \"a + b\" -> \"b + b\" is noticed"
says "one that names no file gets its line" "LINE  $l | a < b ? a : b | a | $t/tests/rest.velt"
says "with the system it is for" "LINE  $here $l | a < b ? a : b | b | $t/tests/rest.velt"
says "a replacement may hold what parts the fields" "ok    tiny: \"a < b ? a : b\" -> \"b | b\" is noticed (by $t/tests/rest.velt alone)"
says "a path to no file is a part of the code" "STALE tiny: \"a + \" -> \"$t/tests/none.velt\" does not compile"
says "an empty replacement before a file" "ok    tiny: \"a + \" -> \"\" is noticed (by $t/tests/sums.velt alone)"
says "a break that doesn't build is never noticed" "STALE tiny: \"a + \" -> \"\"a\" +\" does not compile"
says "what no test notices is missed" "MISSED tiny: \"return 7;\" -> \"return 8;\""
says "a run without a result is said to be one" "NONE  tiny: \"return 7;\" -> \"return 70; // killed\": its run ended without a result, twice; it says nothing about the break"
says "a text that is gone" "STALE tiny: no \"return 9;\" in $l"
if [ $code = 0 ]; then echo "FAIL it ended as if all were well"; bad=1; fi
holds() { if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1: $2, not $3"; bad=1; fi; }
kept() { ls "$TMPDIR" | grep -c '^velvet-breaks'; }
holds "a break's copy goes when it is done" "$(sort -n "$COPIES" | tail -1)" 2
holds "nothing is left at the end" "$(kept)" 0
# Stopped (TERM) or killed (KILL) while its first compiler runs.
halfway() {
  rm -f "$aside/waits"
  WAITS=$aside/waits "$work/scripts/mutate.sh" "$t" > "$aside/halfway" 2>&1 & local run=$! i
  for i in $(seq 300); do [ -s "$aside/waits" ] && break; sleep 0.1; done
  kill "-$1" $run; wait $run 2> /dev/null
}
halfway TERM
holds "nor when it is stopped halfway" "$(kept)" 0
holds "and its compiler is ended" "$(kill -0 "$(cat "$aside/waits")" 2> /dev/null && echo runs || echo ended)" ended
halfway KILL
holds "one that is killed can't clean up" "$(kept)" 1
kill "$(cat "$aside/waits")"
mkdir "$TMPDIR/velvet-breaks.$$.others"
"$work/scripts/mutate.sh" packages/none > /dev/null 2>&1
holds "the next one does, and lets be what is in use" "$(ls "$TMPDIR" | grep '^velvet-breaks')" "velvet-breaks.$$.others"
[ $bad = 0 ] || cat "$work/out"
exit $bad
