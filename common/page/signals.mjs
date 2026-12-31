// common: the tests of velvet/reactive/frame, run on the page's signals: the two halves promise the same. usage: node signals.mjs <folder of the
// framework's half for a page, with frame.ts>. $COMMON_NODE as in build.mjs.

import { createRequire } from "node:module";
import { readFileSync } from "node:fs";
import { resolve } from "node:path";
import assert from "node:assert/strict";

const { build } = createRequire(`${process.env.COMMON_NODE}/`)("esbuild");
const ui = resolve(process.argv[2]), tests = new URL("../../packages/reactive/tests/frame.test.velt", import.meta.url).pathname;
const { outputFiles } = await build({
  stdin: { contents: readFileSync(tests, "utf8").replace(/"\.\.\/src\/frame(\/objects)?"/g, '"./frame"'), resolveDir: ui, loader: "ts" }, bundle: true, write: false, format: "iife", target: "es2022", logLevel: "warning",
  define: { __DEV__: "false" }, external: ["velt/test"],
});
const all = [];
let around = "";
const kit = {
  describe: (name, run) => { around = name; run(); },
  it: (name, run) => all.push([`${around} > ${name}`, run]),
  expect: (seen) => ({
    toBe: (wanted) => assert.equal(seen, wanted),
    toThrow: (why) => assert.throws(seen, (e) => why === undefined || e.message.includes(why)),
  }),
};
globalThis.reportError ??= (e) => console.log(`     also reported: ${e.message}`);
new Function("require", outputFiles[0].text)((name) => { assert.equal(name, "velt/test"); return kit; });
let red = 0;
for (const [name, run] of all) {
  try {
    run();
  } catch (e) {
    red++;
    console.log(`RED  ${name}\n     ${e.message.split("\n").slice(0, 6).join("\n     ")}`);
  }
}
console.log(`signals of the page: ${all.length - red} green, ${red} red`);
process.exit(red === 0 ? 0 : 1);
