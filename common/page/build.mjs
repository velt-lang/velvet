// common: the script of all common apps for a page, in one file. usage: node build.mjs <folder of the framework's half for a page> <out>

import { readdirSync } from "node:fs";
import { basename, resolve } from "node:path";
import { bundle } from "./bundle.mjs";
import { fileURLToPath } from "node:url";

const [ui, outfile] = process.argv.slice(2).map((p) => resolve(p));
const folder = fileURLToPath(new URL("../apps/", import.meta.url));
const names = readdirSync(folder).filter((f) => f.endsWith(".tsx")).map((f) => basename(f, ".tsx"));
const contents = [
  ...names.map((n) => `import { App as ${n} } from "./${n}.tsx";`),
  'import "ui/begun"; import { start } from "velvet"; import { taken } from "./said"; import { answer, refuse } from "./outside";',
  `Object.assign(window, { apps: { ${names.join(", ")} }, start, taken, answer, refuse });`,
].join("\n");
const { bytes, gzip } = await bundle({ contents, folder, ui, outfile });
console.log(`the common apps' script: ${bytes} bytes, ${gzip} with gzip`);
