// common: the tests of velvet/reactive/frame and of velvet/core's `ownPath`, run on the page's half: the two promise the same. usage: node signals.mjs <folder of the
// framework's half for a page, with frame.ts>. $COMMON_NODE as in build.mjs.

import { createRequire } from "node:module";
import { existsSync, readFileSync } from "node:fs";
import { resolve } from "node:path";
import assert from "node:assert/strict";
import { fileURLToPath } from "node:url";

const { build } = createRequire(`${process.env.COMMON_NODE}/`)("esbuild");
const ui = resolve(process.argv[2]), packages = fileURLToPath(new URL("../../packages/", import.meta.url));
const read = (file) => readFileSync(`${packages}${file}`, "utf8");
// The page's signals and its core, in their packages beside `ui` once they have moved; before, files of `ui`.
const pages = (name) => resolve(ui, `../../${name}/src/page`), at = (name, file) => (existsSync(`${pages(name)}/${file}.ts`) ? `${pages(name)}/${file}` : `${ui}/${file}`);
const tests = read("reactive/tests/frame.test.velt"), paths = read("core/tests/own-path.test.velt").replace('"../src/own-path"', JSON.stringify(at("core", "own-path"))).replace(/^import .*"velt\/test";$/m, "");
const { outputFiles } = await build({
  stdin: { contents: `${tests}\n${paths}`.replace(/"\.\.\/src\/frame(\/objects)?"/g, JSON.stringify(at("reactive", "frame"))), resolveDir: ui, loader: "ts" }, bundle: true, write: false, format: "iife", target: "es2022", logLevel: "warning",
  define: { __DEV__: "false" }, external: ["velt/test"], alias: { "velvet/core/page": pages("core"), "velvet/reactive/page": pages("reactive") },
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
console.log(`the page's half, by the packages' tests: ${all.length - red} green, ${red} red`);
process.exit(red === 0 ? 0 : 1);
