// common: makes a script for a page of files that import "velvet". It is a stand-in for what Velt will make of the same sources, and the only
// file that would change then. $COMMON_NODE: a folder with the packages esbuild and typescript (scripts/quick.sh makes it).

import { createRequire } from "node:module";
import { gzipSync } from "node:zlib";
import { readFileSync } from "node:fs";
import { pathToFileURL } from "node:url";

/** `contents`, which imports from `folder`, with the framework's half for a page in `ui`, as the file `outfile`. Gives its size in bytes, and with gzip. */
export async function bundle({ contents, folder, ui, outfile }) {
  const { build } = createRequire(`${process.env.COMMON_NODE}/`)("esbuild");
  const { blocks } = await import(pathToFileURL(`${ui}/transform.mjs`));
  await build({
    stdin: { contents, resolveDir: folder, loader: "ts" }, outfile, bundle: true, minify: !process.env.PLAIN, format: "iife", target: "es2022", charset: "utf8",
    logLevel: "warning", define: { __DEV__: "false" }, plugins: [blocks],
    alias: { "ui/block": `${ui}/block.ts`, "ui/begun": `${ui}/begun.ts`, "ui/model": `${ui}/model.ts`, "ui/part": `${ui}/part.ts`, "ui/props": `${ui}/props.ts`, velvet: `${ui}/lib.ts`, "velvet/core": `${ui}/lib.ts`, "velvet/web/page": `${ui}/lib.ts` },
  });
  const js = readFileSync(outfile);
  return { bytes: js.length, gzip: gzipSync(js, { level: 9 }).length };
}
