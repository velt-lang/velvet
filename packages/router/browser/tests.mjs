// router: this package's tests on the page's half: the two promise the same. usage: node tests.mjs. $COMMON_NODE: the folder with esbuild
// (scripts/quick.sh makes it).

import assert from "node:assert/strict";
import { existsSync, readdirSync, readFileSync } from "node:fs";
import { createRequire } from "node:module";
import { resolve } from "node:path";
import { fileURLToPath } from "node:url";

const { build } = createRequire(`${process.env.COMMON_NODE}/`)("esbuild");
const here = fileURLToPath(new URL("./", import.meta.url)), tests = resolve(here, "../tests"), core = resolve(here, "../../web/browser/lib.ts");
const all = [];
let around = "";
const told = (seen, wanted) => ({ message: `seen ${JSON.stringify(seen)}, wanted ${JSON.stringify(wanted)}` });
const kit = {
  describe: (name, run) => { around = `${name} > `; run(); around = ""; },
  it: (name, run) => all.push([`${around}${name}`, run]),
  expect: (seen) => ({
    toBe: (wanted) => assert.equal(seen, wanted),
    toContain: (part) => assert.ok(seen.includes(part), told(seen, part).message),
    toBeGreaterThan: (least) => assert.ok(seen > least, told(seen, least).message),
    toThrow: (why) => assert.throws(seen, (e) => why === undefined || e.message.includes(why)),
  }),
};
// (view.test.velt is for a target of Velt's; the page's own is packages/web/browser/tests. A test in Velt's words is TypeScript as well, but for how it names our own files.)
const files = {
  name: "files",
  setup(b) {
    b.onResolve({ filter: /^velvet\/core$/ }, () => ({ path: core }));
    // (The page's core and signals, in their packages once they have moved; before, dev.ts is beside lib.ts.)
    const pages = (name) => resolve(here, `../../${name}/src/page`);
    b.onResolve({ filter: /^velvet\/core\/target$/ }, () => ({ path: existsSync(`${pages("core")}/dev.ts`) ? `${pages("core")}/dev.ts` : resolve(core, "../dev.ts") }));
    b.onResolve({ filter: /^velvet\/(core|reactive)\/page\// }, ({ path }) => ({ path: `${pages(path.split("/")[1])}/${path.split("/")[3]}.ts` }));
    b.onResolve({ filter: /^\.\.\/src\/lib$/ }, () => ({ path: `${here}index.ts` }));
    b.onResolve({ filter: /^\.\.\/src\/pages$/ }, () => ({ path: `${here}pages.ts` }));
    // (What a guard finds stores with is a page's own; nothing in these tests asks for one.)
    b.onResolve({ filter: /^\.\/finds$/ }, () => ({ path: "finds", namespace: "page" }));
    b.onLoad({ filter: /.*/, namespace: "page" }, () => ({ contents: "export const storesOf = () => null;" }));
  },
};
/** Of what a page's script has none of: a target of Velt's, a table's paths as texts, and tabs. */
const VELT_ONLY = ["view.test.velt", "listed.test.velt", "tabs.test.velt"];
let red = 0;
for (const file of readdirSync(tests).filter((f) => f.endsWith(".test.velt") && !VELT_ONLY.includes(f)).sort()) {
  const { outputFiles } = await build({
    stdin: { contents: readFileSync(`${tests}/${file}`, "utf8"), resolveDir: tests, loader: "ts" },
    bundle: true, write: false, format: "iife", target: "es2022", logLevel: "warning", define: { __DEV__: "true" }, resolveExtensions: [".ts", ".velt"], loader: { ".velt": "ts" }, external: ["velt/test"], plugins: [files],
  });
  new Function("require", outputFiles[0].text)(() => kit);
}
for (const [name, run] of all) {
  try {
    await run();
  } catch (e) {
    red++;
    console.log(`RED  ${name}\n     ${e.message.split("\n").slice(0, 6).join("\n     ")}`);
  }
}
console.log(`the page's half, by the package's tests: ${all.length - red} green, ${red} red`);
process.exit(red === 0 && all.length > 0 ? 0 : 1);
