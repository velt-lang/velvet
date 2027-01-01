// velvet/web/ssr: what the server writes of a load is, once it has run as a script, what the page's own reader of answers makes of it: for the cases of
// velvet/core/wire, and for answers by chance with names and texts that somebody means ill with. node --test (scripts/quick.sh web-ssr).
// It needs a Node that reads TypeScript by itself, 22.18 or newer.

import assert from "node:assert/strict";
import { spawnSync } from "node:child_process";
import { readFileSync } from "node:fs";
import { test } from "node:test";
import { fileURLToPath } from "node:url";
import { runInThisContext } from "node:vm";
import { readTrusted } from "../../core/browser/wire.ts";

/** The expressions for these answers. */
function written(answers) {
  const { status, stdout, stderr } = spawnSync("velt", ["run", fileURLToPath(new URL("script.velt", import.meta.url))], { input: `${answers.join("\n")}\n`, encoding: "utf8", maxBuffer: 1 << 28 });
  assert.equal(status, 0, stderr);
  const all = stdout.split("\n").slice(0, -1);
  assert.equal(all.length, answers.length);
  return all;
}
function same(answers) {
  written(answers).forEach((text, i) => {
    let is;
    try {
      is = runInThisContext(`(${text})`);
    } catch (e) {
      assert.fail(`${e}: ${text}\nof ${answers[i]}`);
    }
    const wanted = readTrusted(answers[i]);
    assert.deepStrictEqual(is, wanted, `${text}\nof ${answers[i]}`);
    // (Also in what order, and what is there though it is undefined.)
    assert.equal(names(is), names(wanted), answers[i]);
  });
}
const names = (x) => (typeof x !== "object" || x === null ? typeof x : x instanceof Map || x instanceof Set ? `${[...x].flat().map(names)}` : Object.keys(x).map((n) => `${JSON.stringify(n)}:${names(Object.getOwnPropertyDescriptor(x, n).value)}`).join());

test("the cases of the wire", () => {
  const cases = JSON.parse(readFileSync(new URL("../../core/tests/wire-cases.json", import.meta.url), "utf8"));
  same(cases.map(([, sent]) => sent));
});

test("answers by chance", () => {
  let now = 7;
  const below = (n) => Math.floor(((now = (now * 16807) % 2147483647) / 2147483647) * n);
  const PIECES = ["__proto__", "\"", "\\", "\":", "{", "}", ",", "[", "]", "</script>", "<!--", "\u2028", "\u2029", "\0", "${x}", "`", "'", "constructor", "é", "😀", "\n", ";alert(1)//", "v", "s"];
  const text = () => (below(4) === 0 ? "__proto__" : Array.from({ length: below(5) }, () => PIECES[below(PIECES.length)]).join(""));
  const some = (make) => Array.from({ length: below(4) }, make);
  const plain = (deep) => [text, () => below(1000) / 8, () => below(2) === 0, () => null, () => some(() => plain(deep - 1)), () => Object.fromEntries(some(() => [text(), plain(deep - 1)]))][below(deep > 0 ? 6 : 4)]();
  /** A value as it is sent, with its shape. */
  const made = (deep) => {
    const list = (count, one) => Array.from({ length: count }, one);
    // All that stands in a list is of one shape: the first says it, and the others are that one again or null.
    const alike = () => { const [v, s] = made(deep - 1); return [list(below(4), () => (below(5) === 0 ? null : v)), s]; };
    switch (below(deep > 0 ? 11 : 4)) {
      case 0: return [plain(1), 0];
      case 1: return [new Date(below(2 ** 31) * 1000).toISOString(), "d"];
      case 2: return [`${below(2) === 0 ? "-" : ""}${below(10 ** 9)}123456789012`, "n"];
      case 3: return [Buffer.from(list(below(6), () => below(256))).toString("base64"), "b"];
      case 4: { const [v, s] = made(deep - 1); return [below(2) === 0 ? null : v, ["u", s]]; }
      case 5: { const [v, s] = alike(); return [v, ["a", s]]; }
      case 6: { const [v, s] = alike(); return [v, ["s", s]]; }
      case 7: { const [v, s] = alike(); return [v.map((x) => [text(), x]), ["m", 0, s]]; }
      case 8: { const all = list(below(4), () => made(deep - 1)); return [all.map(([v]) => v), ["t", ...all.map(([, s]) => s)]]; }
      case 9: { const [v, s] = alike(); return [Object.fromEntries(v.map((x) => [text(), x])), ["r", s]]; }
      default: {
        const all = new Map(list(1 + below(3), () => [text(), made(deep - 1)]));
        return [Object.fromEntries([...[...all].map(([n, [v]]) => [n, v]), ["as it is", plain(1)]]), ["o", ...[...all].flatMap(([n, [, s]]) => [n, s])]];
      }
    }
  };
  const answers = Array.from({ length: 6000 }, (_, i) => {
    const [v, s] = i % 3 === 0 ? [plain(3)] : made(3);
    return JSON.stringify(s === undefined ? { v } : { v, s: [s] });
  });
  same(answers);
});
