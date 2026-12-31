// common: the script of all common apps for a page, in one file. usage: node build.mjs <folder of the framework's half for a page> <out>
// It is a stand-in for what Velt will make of the same sources, and the only file that would change then.
// $COMMON_NODE: a folder with the packages esbuild and typescript (scripts/common.sh makes it).

import { createRequire } from "node:module";
import { gzipSync } from "node:zlib";
import { readdirSync, readFileSync } from "node:fs";
import { basename, resolve } from "node:path";
import { pathToFileURL } from "node:url";

const { build } = createRequire(`${process.env.COMMON_NODE}/`)("esbuild");
const [ui, outfile] = process.argv.slice(2).map((p) => resolve(p));
const { blocks } = await import(pathToFileURL(`${ui}/transform.mjs`));
const apps = new URL("../apps/", import.meta.url).pathname;
const names = readdirSync(apps).filter((f) => f.endsWith(".tsx")).map((f) => basename(f, ".tsx"));
const contents = [
  ...names.map((n) => `import { App as ${n} } from "./${n}.tsx";`),
  'import { start } from "velvet"; import { taken } from "./said"; import { answer, refuse } from "./outside";',
  `Object.assign(window, { apps: { ${names.join(", ")} }, start, taken, answer, refuse }); window.ready?.();`,
].join("\n");
await build({
  stdin: { contents, resolveDir: apps, loader: "ts" }, outfile, bundle: true, minify: !process.env.PLAIN, format: "iife", target: "es2022", charset: "utf8",
  logLevel: "warning", define: { __DEV__: "false" }, plugins: [blocks], alias: { "ui/block": `${ui}/block.ts`, "ui/part": `${ui}/part.ts`, "ui/props": `${ui}/props.ts`, velvet: `${ui}/index.ts` },
});
const js = readFileSync(outfile);
console.log(`the common apps' script: ${js.length} bytes, ${gzipSync(js, { level: 9 }).length} with gzip`);
