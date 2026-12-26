#!/usr/bin/env bash
# scripts/mutate-test.sh: what mutate.sh says of a break, on a package made for it with a line for each case.
set -uo pipefail
cd "$(dirname "$0")/.."; source scripts/env.sh
work=$(mktemp -d); copies=$(mktemp -d); trap 'rm -rf "$work" "$copies"' EXIT
real=$(command -v velt); export real
t=packages/tiny; mkdir -p "$work/$t/src" "$work/$t/tests" "$work/third_party" "$work/bin"
export TMPDIR=$copies counts=$work/counts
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
let inside: i64 = 0;
export function visit(): i64 {
  inside += 1;
  const now = inside;
  inside -= 1;
  return now;
}
export function unseen(): i64 {
  return 7;
}
END
printf 'import "./sums";\nimport "./rest";\nimport "./needs";\nimport "./visits";\nimport "./after";\n' > "$work/$t/tests/all.test.velt"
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
# Whoever comes second finds what the break left behind: in one program that is `after`, too, which by itself sees nothing of it.
cat > "$work/$t/tests/visits.velt" << 'END'
import { expect, it } from "velt/test";
import { visit } from "../src/lib";

it("leaves nothing behind", () => {
  expect(visit()).toBe(1);
  expect(visit()).toBe(1);
});
END
cat > "$work/$t/tests/after.velt" << 'END'
import { expect, it } from "velt/test";
import { visit } from "../src/lib";

it("begins anew", () => {
  expect(visit()).toBe(1);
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
$l | a < b ? a : b | b \\| b | $t/tests/rest.velt
$l | return a \\| b; | return a \\| 0;
$l | return a | b; | return 0;
$l | a +  | $t/tests/none.velt
$l | a +  |  | $t/tests/sums.velt
$l | a +  | "a" + | $t/tests/sums.velt
$l | inside -= 1; |
$l | return 7; | return 8; | $t/tests/sums.velt
$l | return 7; | return 70; // killed
$l | return 9; | return 8; | $t/tests/sums.velt
END
# A compiler that is ended before it has said anything, for the line that says so.
cat > "$work/bin/velt" << 'END'
#!/usr/bin/env bash
ls -d "$TMPDIR"/*/*/velt.workspace.velt 2> /dev/null | wc -l >> "$counts"
if grep -rqs '// killed' --include=lib.velt "$PWD"; then printf 'running x.test.velt\nFAILED x.test.velt (build failed)\n\ntest result: FAILED. 0 passed; 1 failed\n'; exit 1; fi
exec "$real" "$@"
END
chmod +x "$work/bin/velt"
PATH=$work/bin:$PATH LIMIT=${LIMIT:-90} "$work/scripts/mutate.sh" "$t" > "$work/out" 2>&1; code=$?
bad=0
says() { if grep -qxF -- "$2" "$work/out"; then echo "ok   $1"; else echo "FAIL $1: no line: $2"; bad=1; fi; }
says "the file it names notices it, by itself" "ok    tiny: \"a + b\" -> \"a - b\" is noticed (by $t/tests/sums.velt alone)"
says "one that names the wrong file is noticed by all tests" "ok    tiny: \"a + b\" -> \"a + a\" is noticed, but not by $t/tests/rest.velt"
says "and the line that is right is printed" "LINE  $l | a + b | a + a | $t/tests/sums.velt"
says "a file that fails unchanged is said to" "ALONE $t/tests/needs.velt doesn't pass by itself with nothing changed: for its breaks all tests run"
says "and decides nothing" "ok    tiny: \"a + b\" -> \"b + b\" is noticed"
says "one that names no file gets its line" "LINE  $l | a < b ? a : b | a | $t/tests/rest.velt"
says "that of the test that failed first, not of one in its wake" "LINE  $l | inside -= 1; |  | $t/tests/visits.velt"
says "with the system it is for" "LINE  $here $l | a < b ? a : b | b | $t/tests/rest.velt"
says "what parts the fields may stand in the text and in the replacement, as \\|" "ok    tiny: \"return a | b;\" -> \"return a | 0;\" is noticed"
says "and is printed so" "LINE  $l | return a \\| b; | return a \\| 0; | $t/tests/rest.velt"
says "a line with too many parts is told, not cut" "STALE tiny: it has 4 parts besides the test: write \" \\| \" for a \" | \" that belongs to the code, and look whether that test is there: $l | return a | b; | return 0;"
says "a replacement alone may hold it too" "ok    tiny: \"a < b ? a : b\" -> \"b | b\" is noticed (by $t/tests/rest.velt alone)"
says "a path to no file is a part of the code" "STALE tiny: \"a + \" -> \"$t/tests/none.velt\" does not compile"
says "an empty replacement before a file" "ok    tiny: \"a + \" -> \"\" is noticed (by $t/tests/sums.velt alone)"
says "a break that doesn't build is never noticed" "STALE tiny: \"a + \" -> \"\"a\" +\" does not compile"
says "what no test notices is missed" "MISSED tiny: \"return 7;\" -> \"return 8;\""
says "a run without a result is said to be one" "NONE  tiny: \"return 7;\" -> \"return 70; // killed\": its run ended without a result, twice; it says nothing about the break"
says "a text that is gone" "STALE tiny: no \"return 9;\" in $l"
# (Seen by the compiler above, each time it was called.)
most=$(sort -n "$counts" | tail -1)
if [ "$most" -ge 1 ] && [ "$most" -le 3 ]; then echo "ok   no more copies than breaks at once"; else echo "FAIL there were $most copies at a time, for 3 breaks at once"; bad=1; fi
if [ -z "$(ls -A "$TMPDIR")" ]; then echo "ok   and none afterwards"; else echo "FAIL something is left in $TMPDIR"; bad=1; fi
printf '%s\n' "$l | a + b | a - b | $t/tests/sums.velt" > "$work/$t/mutations.txt"
kept=$(KEEP=1 PATH=$work/bin:$PATH LIMIT=${LIMIT:-90} "$work/scripts/mutate.sh" "$t" 2>&1 | sed -n 's/^KEPT  //p')
if [ -n "$kept" ] && grep -qs 'a - b' "$kept/1/$l"; then echo "ok   KEEP=1 keeps them and says where"; else echo "FAIL KEEP=1 kept nothing at \"$kept\""; bad=1; fi
looked=$("$work/scripts/breaks.pl"); code2=$?
if [ $code2 = 0 ] && [ -z "$looked" ]; then echo "ok   the look at the lines is content with a right one"; else echo "FAIL the look at the lines: $looked"; bad=1; fi
printf '%s\n' "# a word" "$l | a + b | a - b" "$l | a | b | c" "$here $l | gone | a" "$l" "$l | a \\| b |" "$l | a \\| b | | $t/tests/sums.velt" > "$work/$t/mutations.txt"
looked=$("$work/scripts/breaks.pl" | cut -d' ' -f1-5 | tr '\n' ' ')
wanted="$t/mutations.txt:3: it has 4 parts $t/mutations.txt:4: there is no \"gone\" $t/mutations.txt:5: it has no text "
if [ "$looked" = "$wanted" ]; then echo "ok   and names each that can't be tried"; else echo "FAIL the look at the lines says \"$looked\""; bad=1; fi
for empty in '|' '| ' "| | $t/tests/sums.velt" "|  | $t/tests/sums.velt"; do
  if [ "$(cd "$work" && printf '%s\n' "$l | a + b $empty" | perl scripts/breaks.pl --parts | tr '\0' '/')" = "$l/a + b//$(grep -o "$t/tests.*" <<< "$empty")/" ]; then echo "ok   nothing in its place, written \"$empty\""
  else echo "FAIL \"$empty\" isn't read as nothing"; bad=1; fi
done
if [ "$(cd "$work" && printf '%s\n' "$l | | b; | | 0;" | perl scripts/breaks.pl --parts | tr '\0' '/')" = "$l/| b;/| 0;//" ]; then echo "ok   a text that begins with a bar"; else echo "FAIL a text that begins with a bar"; bad=1; fi
if [ $code = 0 ]; then echo "FAIL it ended as if all were well"; bad=1; fi
[ $bad = 0 ] || cat "$work/out"
exit $bad
