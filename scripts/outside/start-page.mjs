// scripts/outside (tool): one step of docs/start.md's app in a browser, behind its own server. usage: node start-page.mjs <app's folder> <folder of
// installed packages> <the server's program> <its address> <the step: 2 to 4, or 7, whose page is step 4's>
// The page's script is made of the app's own files as they were copied, and of Velvet's half for a page out of this checkout: a stand-in for what
// `velt build --js` will make (as common/page/bundle.mjs is), written to page.js in the app's folder, where its server looks for it. Then the server is
// started there and the page is opened at its address: what the server wrote comes alive without being made anew, a press counts, a link leads to
// another page without a new document, and a function on the server changes what the first page shows.
// $COMMON_NODE: the folder with esbuild (scripts/quick.sh tools). $BROWSER: the browser.

import { spawn } from "node:child_process";
import { createRequire } from "node:module";
import { existsSync, readFileSync } from "node:fs";
import { join, resolve } from "node:path";
import { createInterface } from "node:readline";
import { fileURLToPath, pathToFileURL } from "node:url";
import { until, withBrowser } from "../web/browser.mjs";

const [app, installed, program] = process.argv.slice(2, 5).map((p) => resolve(p)), at = process.argv[5], step = Number(process.argv[6]);
const root = fileURLToPath(new URL("../..", import.meta.url));
const ui = join(root, "packages/web/browser"), router = join(root, "packages/router/browser");
const LIMIT = 20000;

/** The packages the app resolved to that aren't Velvet's own, each in the folder `velt install` put it in. */
const packages = JSON.parse(readFileSync(join(app, "velt.lock.json"), "utf8")).packages
  .filter((p) => !p.name.startsWith("velvet/") && !p.name.startsWith("velt/"))
  .map((p) => ({ name: p.name, folder: join(installed, `${p.name.replaceAll("/", ".")}-${p.version}`) }))
  .sort((a, b) => b.name.length - a.name.length);
function moduleOf(name) {
  const p = packages.find((p) => name === p.name || name.startsWith(`${p.name}/`));
  if (p === undefined) return null;
  const file = join(p.folder, "src", `${name === p.name ? "lib" : name.slice(p.name.length + 1)}.velt`);
  if (!existsSync(file)) throw new Error(`start: ${name} is not installed: no ${file}`);
  return file;
}

const { build } = createRequire(`${process.env.COMMON_NODE}/`)("esbuild");
const { transform } = await import(pathToFileURL(join(ui, "transform.mjs")));
const lib = join(ui, "lib.ts");
await build({
  stdin: { contents: 'import { start } from "velvet"; import { App } from "./src/app.velt"; start(App, document.getElementById("app"));', resolveDir: app, loader: "ts" },
  outfile: join(app, "page.js"), bundle: true, minify: true, format: "iife", target: "es2022", charset: "utf8", logLevel: "warning",
  tsconfigRaw: { compilerOptions: { useDefineForClassFields: false } }, define: { __DEV__: "false" },
  resolveExtensions: [".velt", ".ts", ".tsx", ".js"],
  alias: { "ui/jsx": join(ui, "jsx.ts"), "ui/begun": join(ui, "begun.ts"), velvet: lib, "velvet/core": lib, "velvet/core/target": join(ui, "dev.ts"), "velvet/web": lib, "velvet/web/page": lib,
    "velvet/web/html/style": join(root, "packages/web-html/src/style.ts"), "velvet/web/router": join(ui, "routing.ts"), "velvet/router": join(router, "index.ts"),
    "velvet/router/page": join(router, "page.ts"), "velvet/rpc": join(root, "packages/rpc/browser/lib.ts"), "velvet/use": join(root, "packages/use/browser/lib.ts"), "velvet/core/wire": join(root, "packages/core/browser/wire.ts") },
  plugins: [{
    name: "installed",
    setup(build) {
      build.onResolve({ filter: /^[^.]/ }, (args) => { const path = moduleOf(args.path); return path === null ? null : { path }; });
      build.onLoad({ filter: /\.velt$/ }, (args) => ({ contents: transform(args.path, readFileSync(args.path, "utf8")), loader: "ts" }));
    },
  }],
});
const script = readFileSync(join(app, "page.js"), "utf8");
for (const word of ["createServerApp", "We have no such book", "readFile"]) if (script.includes(word)) throw new Error(`start: the page's script has the server's "${word}" in it`);

const said = [];
const server = spawn(program, [], { cwd: app, stdio: ["ignore", "pipe", "inherit"] });
try {
  await new Promise((done, failed) => {
    createInterface({ input: server.stdout }).once("line", done);
    server.once("exit", () => failed(new Error("start: the server ended before it said where it is")));
    server.once("error", failed);
    setTimeout(() => failed(new Error("start: the server didn't say where it is")), LIMIT).unref();
  });
  await withBrowser(app, { path: process.env.BROWSER, flags: process.platform === "linux" ? ["--no-sandbox"] : [] }, async (tab) => {
    const errors = [];
    await tab.send("Runtime.enable");
    tab.on("Runtime.exceptionThrown", ({ exceptionDetails: e }) => errors.push((e.exception?.description ?? e.text).split("\n")[0]));
    const wait = async (what, expression) => {
      try {
        await until(what, () => tab.evaluate(expression), LIMIT);
      } catch (e) {
        throw new Error(`start: ${what}: it never came. The page: ${await tab.evaluate("document.body.innerHTML")}${errors.length > 0 ? `; it threw: ${errors.join("; ")}` : ""}`);
      }
    };
    // What the server wrote, before any script: asked for by hand.
    const written = await (await fetch(`${at}/`)).text();
    const wanted = step === 2 ? ["<title>Books</title>", "<h1>Books</h1>"] : ["<title>Books</title>", '<a href="/books/1">Kindred</a>'];
    for (const part of [...wanted, '<button id="count">Pressed 0 times</button>']) if (!written.includes(part)) throw new Error(`start: the server didn't write ${part}: ${written}`);
    await tab.send("Page.navigate", { url: `${at}/` });
    await wait("the page that the server wrote", 'document.querySelector("#count")?.textContent === "Pressed 0 times"');
    // The very elements stay when the script takes over: marked before the first press, looked at after it. (The script is there when the page has
    // loaded; a press before that would be lost, and is not what is tried here.)
    await tab.evaluate('window.marked = document.querySelector("#count"); window.same = true; 0');
    await wait("the page's script", 'document.readyState === "complete"');
    await tab.evaluate('document.querySelector("#count").click()');
    await wait("the script, which counts a press", 'document.querySelector("#count").textContent === "Pressed 1 times"');
    await wait("the button the server wrote, still the same one", 'document.querySelector("#count") === window.marked');
    said.push("the server's page came alive and counted a press");
    if (step >= 3) {
      await tab.evaluate('document.querySelector("#books a").click()');
      await wait("the book's page, by its link", 'location.pathname === "/books/1" && document.querySelector("#title")?.textContent === "Kindred" && document.title === "A book"');
      await wait("no new document: the count is what it was", 'window.same === true && document.querySelector("#count").textContent === "Pressed 1 times"');
      await tab.evaluate('document.querySelector("#home").click()');
      await wait("the first page again", 'location.pathname === "/" && document.querySelectorAll("#books li").length > 0');
      if (!(await (await fetch(`${at}/books/1`)).text()).includes('<h1 id="title">Kindred</h1>')) throw new Error("start: the server didn't write the book's page at its address");
      said.push("a link led to a book and back without a new document, and the server writes that page too");
    }
    if (step >= 4) {
      await wait("one book, before the change", 'document.querySelectorAll("#books li").length === 1');
      await tab.evaluate('document.querySelector("#add").click()');
      await wait("the list asked anew after the server's function", 'document.querySelectorAll("#books li").length === 2 && document.querySelectorAll("#books a")[1].textContent === "Emma"');
      said.push("a function on the server changed the list");
    }
    if (errors.length > 0) throw new Error(`start: the page threw: ${errors.join("; ")}`);
  });
} finally {
  server.kill();
}
console.log(`start: step ${step}: ${said.join("; ")}`);
