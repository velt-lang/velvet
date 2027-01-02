// velvet/core/wire: what `writeScript` writes is, once it has run as a script, what the page's reader makes of `writeShaped`: for the cases of the wire, and for
// answers by chance with names and texts that somebody means ill with. node --test (scripts/quick.sh core). It needs a Node that reads TypeScript by itself,
// 22.18 or newer, and `velt`.

import assert from "node:assert/strict";
import { spawnSync } from "node:child_process";
import { readFileSync } from "node:fs";
import { test } from "node:test";
import { fileURLToPath } from "node:url";
import { runInThisContext } from "node:vm";
import { readTrusted } from "../browser/wire.ts";

// (Also in what order, and what is there though it is undefined.)
const names = (x) => (typeof x !== "object" || x === null ? typeof x : x instanceof Map || x instanceof Set ? `${[...x].flat().map(names)}` : Object.keys(x).map((n) => `${JSON.stringify(n)}:${names(Object.getOwnPropertyDescriptor(x, n).value)}`).join());

function same(script, sent) {
  // As it stands in a page: nothing in it ends the script, or begins a comment.
  const text = script.replaceAll("<", "\\u003c");
  let is;
  try {
    is = runInThisContext(`(${text})`);
  } catch (e) {
    assert.fail(`${e}: ${text}\nof ${sent}`);
  }
  const wanted = readTrusted(sent);
  assert.deepStrictEqual(is, wanted, `${text}\nof ${sent}`);
  assert.equal(names(is), names(wanted), sent);
}

test("the cases of the wire", () => {
  const cases = JSON.parse(readFileSync(new URL("wire-cases.json", import.meta.url), "utf8"));
  for (const [, sent, , script] of cases) if (script !== undefined) same(script, sent);
  assert.ok(cases.filter((c) => c.length === 4).length > 20);
});

// (A Node may read a name of one escaped character as a backslash, where a backslash was a name before: 24.11.1 does. Then JSON.parse, which the page's
// reader is made of, gives another answer than the script, and the fault is neither's.)
JSON.parse('{"a":1,"\\\\":2}');
const misread = Object.keys(JSON.parse('{"a":1,"\\n":2}'))[1] !== "\n" && "this Node reads a name of one escaped character wrongly";

test("answers by chance", { skip: misread }, () => {
  let now = 7;
  const below = (n) => Math.floor(((now = (now * 16807) % 2147483647) / 2147483647) * n);
  const PIECES = ["__proto__", "\"", "\\", "\":", "{", "}", ",", "[", "]", "(", ")", "</script>", "<!--", "\u2028", "\u2029", "\0", "${x}", "`", "'", "constructor", "é", "😀", "\n", ";bad=1//", "new Date(", "v", "s"];
  const text = () => (below(4) === 0 ? "__proto__" : Array.from({ length: below(5) }, () => PIECES[below(PIECES.length)]).join(""));
  const some = (make, most = 4) => Array.from({ length: below(most) }, make);
  const by = (make) => Object.fromEntries(some(() => [text(), make()]));
  const date = () => new Date(below(2 ** 31) * 1000 - 10 ** 12).toISOString();
  const digits = (n) => `${below(2) === 0 ? "-" : ""}${1 + below(10 ** 9)}${"7".repeat(n)}`;
  const wild = (deep) => ({
    day: date(), maybe: below(2) === 0 ? null : date(), ...(below(2) === 0 ? { gone: date() } : {}), texts: some(text), holes: some(() => (below(2) === 0 ? null : text())),
    big: digits(below(30)), id: digits(below(9)), part: below(1000) / 8 - 50, bytes: Buffer.from(some(() => below(256), 9)).toString("base64"), days: some(date), names: [...new Set(some(text))],
    map: [...new Map(some(() => [text(), [...new Map(some(() => [text(), below(2) === 0 ? null : date()]))]]))], by: by(date), plain: by(() => by(text)),
    pair: [text(), date(), below(2) === 0 ? null : 1.5], one: [date, () => below(9), () => some(text)][below(3)](), kids: deep === 0 ? [] : some(() => wild(deep - 1), 3),
  });
  const input = Array.from({ length: 1500 }, () => JSON.stringify({ v: wild(2) })).join("\n");
  const { status, stdout, stderr } = spawnSync("velt", ["run", fileURLToPath(new URL("script.velt", import.meta.url))], { input: `${input}\n`, encoding: "utf8", maxBuffer: 1 << 29 });
  assert.equal(status, 0, stderr);
  const all = stdout.split("\n").slice(0, -1);
  assert.equal(all.length, 1500);
  for (const line of all) {
    const [sent, script, plain, short] = JSON.parse(line);
    same(script, sent);
    same(short, plain);
  }
  assert.equal(globalThis.bad, undefined, "a text ran");
});
