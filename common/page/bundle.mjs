// common: makes a script for a page of files that import "velvet". It is a stand-in for what Velt will make of the same sources, and the only
// file that would change then. $COMMON_NODE: a folder with the packages esbuild and typescript (scripts/quick.sh makes it).

import { createRequire } from "node:module";
import { gzipSync } from "node:zlib";
import { existsSync, readFileSync } from "node:fs";
import { resolve } from "node:path";
import { fileURLToPath, pathToFileURL } from "node:url";

/** (Of this repository, also where `ui` is a copy with a break in it.) */
const router = fileURLToPath(new URL("../../packages/router/browser", import.meta.url));
const packages = fileURLToPath(new URL("../../packages", import.meta.url));

/** `contents`, which imports from `folder`, with the framework's half for a page in `ui`, as the file `outfile`. Gives its size in bytes, and with gzip, and `files`: the sources of which something is in it. `dev`: a development build, which says more when something is wrong. `files`, `endings`: for an app whose files aren't the common apps': the plugin that reads them, and how their names may end. */
export async function bundle({ contents, folder, ui, outfile, dev = false, files: reader, endings }) {
  const { build } = createRequire(`${process.env.COMMON_NODE}/`)("esbuild");
  // The page's signals and its core, once they have moved to their packages: beside `ui`, also where that is a copy. Before, they are files of `ui`.
  const pages = (name) => resolve(ui, `../../${name}/src/page`), inCore = (file) => (existsSync(`${pages("core")}/${file}`) ? `${pages("core")}/${file}` : `${ui}/${file}`);
  const { blocks } = await import(pathToFileURL(`${ui}/transform.mjs`));
  const { metafile } = await build({
    metafile: true,
    stdin: { contents, resolveDir: folder, loader: "ts" }, outfile, bundle: true, minify: !process.env.PLAIN, format: "iife", target: "es2022", charset: "utf8",
    logLevel: "warning",
    // (A field without a first value is a type and no more, as in Velt: else each costs its name once more.)
    tsconfigRaw: { compilerOptions: { useDefineForClassFields: false } }, define: { __DEV__: `${dev}` }, plugins: [reader ?? blocks], resolveExtensions: endings,
    alias: { "ui/jsx": `${ui}/jsx.ts`, "ui/begun": `${ui}/begun.ts`, "ui/data": `${ui}/answer.ts`, "ui/style": `${ui}/styled.ts`, velvet: `${ui}/lib.ts`, "velvet/core": `${ui}/lib.ts`, "velvet/core/target": inCore("dev.ts"), "velvet/web/page": `${ui}/lib.ts`, "velvet/web": `${ui}/lib.ts`,
      "velvet/web/html/style": fileURLToPath(new URL("../../packages/web-html/src/style.ts", import.meta.url)), "velvet/web/html/raw": fileURLToPath(new URL("../../packages/web-html/src/raw.ts", import.meta.url)), "velvet/web/router": `${ui}/routing.ts`, "velvet/router": `${router}/index.ts`, "velvet/router/page": `${router}/page.ts`,
      "velvet/rpc": `${packages}/rpc/browser/lib.ts`, "velvet/use": `${packages}/use/browser/lib.ts`, "velvet/core/wire": `${packages}/core/browser/wire.ts`,
      "velvet/core/page": pages("core"), "velvet/reactive/page": pages("reactive") },
  });
  const js = readFileSync(outfile);
  const files = Object.values(metafile.outputs).flatMap((o) => Object.entries(o.inputs)).filter(([, { bytesInOutput }]) => bytesInOutput > 0).map(([name]) => name);
  return { bytes: js.length, gzip: gzipSync(js, { level: 9 }).length, files };
}
