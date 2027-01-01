// velvet/core/wire, a page's half, with the cases of the server's: node --test (scripts/quick.sh core). It needs a Node that reads TypeScript by itself, 22.18 or newer.

import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { test } from "node:test";
import { readTrusted, write, WireError } from "../browser/wire.ts";

const cases = JSON.parse(readFileSync(new URL("wire-cases.json", import.meta.url), "utf8"));

/** A value in words, with what it is. */
function shown(x) {
  if (typeof x === "bigint") return `${x}n`;
  if (typeof x === "string") return JSON.stringify(x);
  if (typeof x !== "object" || x === null) return `${x}`;
  if (x instanceof Date) return `Date(${x.toISOString()})`;
  if (x instanceof Uint8Array) return `Uint8Array(${x})`;
  if (x instanceof Set) return `Set(${[...x].map(shown).join(", ")})`;
  if (x instanceof Map) return `Map(${[...x].map(([k, v]) => `${shown(k)} => ${shown(v)}`).join(", ")})`;
  if (Array.isArray(x)) return `[${x.map(shown).join(", ")}]`;
  assert.equal(Object.getPrototypeOf(x), Object.prototype, "what it is was changed");
  return `{${Object.entries(x).map(([k, v]) => `${k}: ${shown(v)}`).join(", ")}}`;
}

for (const [name, sent, is] of cases) {
  test(`there and back: ${name}`, () => {
    assert.equal(shown(readTrusted(sent)), is);
    const { v } = JSON.parse(sent);
    assert.equal(write(readTrusted(sent)), v === undefined ? "{}" : `{"v":${JSON.stringify(v)}}`);
  });
}

const refused = (value, says) => assert.throws(() => write(value), (e) => e instanceof WireError && e.message.startsWith(says) || assert.equal(e.message, says));

test("what can't be written names its field", () => {
  const no = "NaN can't be written; say null, or leave it out";
  refused([1, 2, NaN], `\`2\`: ${no}`);
  refused({ a: [{ b: NaN }] }, `\`a.0.b\`: ${no}`);
  refused(new Map([["x", NaN]]), `\`0\`: ${no}`);
  refused(new Set([NaN]), `\`0\`: ${no}`);
  refused(new Date(NaN), "this Date is no date");
  refused(10n ** 4000n, "it has more than 4000 digits");
  refused(-(10n ** 4000n), "it has more than 4000 digits");
  assert.equal(write(1n - 10n ** 4000n), `{"v":"-${"9".repeat(4000)}"}`);
  refused({ of: new (class Account {})() }, "`of`: `Account` is a class");
  refused({ run: () => {} }, "`run`: a function can't travel");
  const ring = {};
  ring.of = [ring];
  assert.throws(() => write(ring), /more than 100 lists and objects/);
});

test("a Map's pair counts as a list, as a server counts", () => {
  const nest = (n) => (n === 0 ? new Map() : new Map([["a", nest(n - 1)]]));
  assert.doesNotThrow(() => write(nest(49)));
  assert.throws(() => write(nest(50)), /more than 100/);
});

test("a field without a value isn't sent, minus nought is nought", () => {
  assert.equal(write({ a: undefined, b: -0 }), '{"v":{"b":0}}');
  assert.equal(write([, 1]), '{"v":[null,1]}');
});

test("what isn't of the app's server throws", () => {
  for (const text of ["<html>", "5", "null", "[1]", ""]) {
    assert.throws(() => readTrusted(text), WireError);
  }
});
