// router: a page's script that is released: no long text of an error is in it, and each error says its number, which docs/epics/E38-router.md explains.
// usage: node released.mjs. $COMMON_NODE: the folder with esbuild (scripts/quick.sh makes it).

import { mkdtempSync, readdirSync, readFileSync, rmSync } from "node:fs";
import { tmpdir } from "node:os";
import { createContext, runInContext } from "node:vm";
import { bundle } from "../../../common/page/bundle.mjs";
import { fileURLToPath } from "node:url";

const root = fileURLToPath(new URL("../../../", import.meta.url)), router = `${root}packages/router/`, ui = `${root}packages/web/browser`;
const work = mkdtempSync(`${tmpdir()}/released-`), outfile = `${work}/script.js`;
let red = 0;
const must = (is, what) => { if (!is) { red++; console.log(`RED  ${what}`); } };

// Whatever reads like a sentence in the router's sources.
const texts = ["src", "browser"].flatMap((folder) => readdirSync(router + folder).filter((f) => f.endsWith(".ts")).flatMap((f) => {
  const code = readFileSync(`${router}${folder}/${f}`, "utf8").replace(/\/\*[^]*?\*\/|^\s*\/\/.*$/gm, "");
  return (code.match(/"(?:[^"\\\n]|\\.)*"|`[^`]*`/g) ?? []).flatMap((t) => t.slice(1, -1).split(/\$\{[^}]*\}|\\?"/)).map((t) => t.trim()).filter((t) => t.split(" ").length > 2);
}));
must(texts.length >= 10, `the sources have only ${texts.length} long texts: are they still found?`);
await bundle({ contents: `import { start } from "velvet"; import { App } from "./routed.tsx"; start(App, document.body);`, folder: `${root}common/bench/`, ui, outfile });
const script = readFileSync(outfile, "utf8");
for (const text of texts) must(!script.includes(text), `a page's script has a text that only a developer needs: ${text}`);

// Each error is one still, with the app's own path and its number. (The last one, guards that send on without end, needs a page.)
await bundle({ contents: `import * as all from "velvet/router"; globalThis.router = all;`, folder: router, ui, outfile });
const page = createContext({ URLSearchParams, queueMicrotask, setTimeout });
runInContext(readFileSync(outfile, "utf8"), page);
const { route, page: shows, layout, pages } = page.router, rest = route("/files/:path*"), book = route("/books/:id");
const wrong = [
  [() => route("books"), 'route: "books" 1'], [() => route("/a?b"), 'route: "/a?b" 1'], [() => route("/a//b"), 'route: "/a//b" 2'], [() => route("/:a*/b"), 'route: "/:a*/b" 3'],
  [() => route("/a:b"), 'route: "/a:b" 4'], [() => route("/:a-b"), 'route: "/:a-b" 4'], [() => route("/:a/:a"), 'route: "/:a/:a" 5'],
  [() => book.to({ id: "" }), 'route "/books/:id": 6'], [() => rest.to({ path: "a//b" }), 'route "/files/:path*": 7'], [() => book.to({ id: ".." }), 'route "/books/:id": 8'],
  [() => pages([shows(book), shows(route("/books/:no"))]), 'pages: "/books/:no" 9'], [() => pages([layout(book, null, [shows(rest)])]), 'pages: "/files/:path*" 10'],
];
for (const [run, says] of wrong) {
  let said = "nothing";
  try { run(); } catch (e) { said = e.message; }
  must(said === says, `a released script says ${said}, wanted ${says}`);
}
rmSync(work, { recursive: true });
console.log(`a released script: ${texts.length} long texts looked for, ${wrong.length} errors tried, ${red} red`);
process.exit(red === 0 ? 0 : 1);
