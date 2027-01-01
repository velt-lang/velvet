// scripts/outside (tool): the outside app's page in a browser without a window. usage: node page.mjs <app's folder> <folder of installed packages> <work>
// The script of the page is made of the app's own files and of the packages as they were INSTALLED (by the app's velt.lock.json, out of the
// cache that `velt install` filled), never of a folder of this checkout but for Velvet's own half for a page. Then the page is opened: the
// caption and the kite of the two packages are read from it, the label that only a page has, and one press changes what a package shows.
// $COMMON_NODE: the folder with esbuild and typescript (scripts/quick.sh tools). $BROWSER: the browser.

import { createRequire } from "node:module";
import { existsSync, mkdirSync, readFileSync, writeFileSync } from "node:fs";
import { join, resolve } from "node:path";
import { fileURLToPath, pathToFileURL } from "node:url";
import { until, withBrowser } from "../web/browser.mjs";

const [app, installed, work] = process.argv.slice(2).map((p) => resolve(p));
const root = fileURLToPath(new URL("../..", import.meta.url));
const ui = join(root, "packages/web/browser");
const LIMIT = 20000;

/** The packages the app resolved to, but Velvet's own: name and the folder `velt install` put it in. */
const packages = JSON.parse(readFileSync(join(app, "velt.lock.json"), "utf8")).packages
  .filter((p) => !p.name.startsWith("velvet/"))
  .map((p) => ({ name: p.name, folder: join(installed, `${p.name.replaceAll("/", ".")}-${p.version}`) }))
  .sort((a, b) => b.name.length - a.name.length);

/** Where `name` leads: the package with the longest name that begins it, and the module in its `src` that the rest names. */
function moduleOf(name) {
  const p = packages.find((p) => name === p.name || name.startsWith(`${p.name}/`));
  if (p === undefined) return null;
  const file = join(p.folder, "src", `${name === p.name ? "lib" : name.slice(p.name.length + 1)}.velt`);
  if (!existsSync(file)) throw new Error(`page: ${name} is not installed: no ${file}`);
  return file;
}

// (The options are those of common/page/bundle.mjs, which makes the common apps' script; here files end in .velt and packages come from a cache.)
const { build } = createRequire(`${process.env.COMMON_NODE}/`)("esbuild");
const { transform } = await import(pathToFileURL(join(ui, "transform.mjs")));
const lib = join(ui, "lib.ts");
mkdirSync(work, { recursive: true });
await build({
  stdin: { contents: 'import { start } from "velvet"; import { Page } from "./src/page.velt"; start(Page, document.getElementById("app"));', resolveDir: app, loader: "ts" },
  outfile: join(work, "page.js"), bundle: true, format: "iife", target: "es2022", charset: "utf8", logLevel: "warning",
  tsconfigRaw: { compilerOptions: { useDefineForClassFields: false } }, define: { __DEV__: "false" },
  // (A file of the app is named without its ending, as Velt reads it.)
  resolveExtensions: [".velt", ".ts", ".tsx", ".js"],
  alias: { "ui/jsx": join(ui, "jsx.ts"), "ui/begun": join(ui, "begun.ts"), velvet: lib, "velvet/core": lib, "velvet/web": lib, "velvet/web/page": lib,
    "velvet/web/html/style": join(root, "packages/web-html/src/style.ts") },
  plugins: [{
    name: "installed",
    setup(build) {
      build.onResolve({ filter: /^[^.]/ }, (args) => { const path = moduleOf(args.path); return path === null ? null : { path }; });
      build.onLoad({ filter: /\.velt$/ }, (args) => ({ contents: transform(args.path, readFileSync(args.path, "utf8")), loader: "ts" }));
    },
  }],
});
writeFileSync(join(work, "index.html"), '<!doctype html><meta charset="utf-8"><title>outside</title><link rel="icon" href="data:,"><body><div id="app"></div><script src="page.js"></script>');

/** The page says it, or this ends with what the page has instead. */
async function wait(tab, what, expression) {
  try {
    await until(what, () => tab.evaluate(expression), LIMIT);
  } catch (e) {
    throw new Error(`page: ${what}: it never came. The page: ${await tab.evaluate("document.body.innerHTML")}`);
  }
}

await withBrowser(work, { path: process.env.BROWSER, flags: process.platform === "linux" ? ["--no-sandbox"] : [] }, async (tab) => {
  const errors = [];
  await tab.send("Runtime.enable");
  tab.on("Runtime.exceptionThrown", ({ exceptionDetails: e }) => errors.push((e.exception?.description ?? e.text).split("\n")[0]));
  await tab.send("Page.navigate", { url: `${tab.origin}/` });
  await wait(tab, "the caption, escaped by the page", 'document.querySelector("main")?.textContent.includes("Fly & land")');
  await wait(tab, "the kite's thirteen squares", 'document.querySelectorAll("main .ink").length === 13');
  await wait(tab, "the label that only a page has", '[...document.querySelectorAll("#app > span")].some((s) => s.textContent === "DIV")');
  // One press: a component of the page gives a package's component another prop, and that package shows it.
  await wait(tab, "the second kite at its first size", 'document.querySelector("#more [aria-hidden]")?.style.width === "20px"');
  await tab.evaluate('document.querySelector("#grow").click()');
  await wait(tab, "the second kite larger after a press", 'document.querySelector("#more [aria-hidden]")?.style.width === "24px" && document.querySelector("#more").textContent.includes("Size 24")');
  // An outline is a picture the browser draws itself: a real element of SVG, its path filled in the colour of the text around it, 20 of the
  // box's 24 units wide, and larger with the same press (24 points now, so a unit is a pixel).
  await wait(tab, "the ring as a picture of SVG", 'document.querySelector("#ring svg")?.namespaceURI === "http://www.w3.org/2000/svg" && document.querySelector("#ring path")?.getBBox().width === 20');
  await wait(tab, "the ring in the colour of its text", 'getComputedStyle(document.querySelector("#ring path")).fill === "rgb(0, 128, 128)"');
  await wait(tab, "the ring larger after the press", 'Math.abs(document.querySelector("#ring path").getBoundingClientRect().width - 20) < 0.01 && document.querySelector("#ring svg").getBoundingClientRect().width === 24');
  if (errors.length > 0) throw new Error(`page: the page threw: ${errors.join("; ")}`);
});
console.log("page: caption, kite, the ring as SVG and the page's label; a press made the kite and the ring larger");
