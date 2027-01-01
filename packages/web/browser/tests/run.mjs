// web: runs the page's own tests (*.test.tsx beside this) in a browser, and those of a development build (*.dev.tsx) in a script built as one.
// usage: node run.mjs [a part of a test's name]
// $COMMON_NODE: a folder with esbuild and typescript (scripts/quick.sh makes it). $BROWSER: the Chromium to use. No network: all comes from here.

import { mkdtempSync, readdirSync, readFileSync, rmSync } from "node:fs";
import { createServer } from "node:http";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { fileURLToPath, pathToFileURL } from "node:url";

// (A copy with a break in it is tried from the repository's folder: common/breaks.mjs.)
const here = (path) => pathToFileURL(join(process.env.VELVET_ROOT ?? fileURLToPath(new URL("../../../../", import.meta.url)), path));
const { bundle } = await import(here("common/page/bundle.mjs"));
const { withBrowser } = await import(here("scripts/web/browser.mjs"));

const folder = fileURLToPath(new URL("./", import.meta.url)), work = mkdtempSync(join(tmpdir(), "velvet-web-tests-"));
/** The script of the tests whose names end so. */
async function script(ending, dev) {
  const files = readdirSync(folder).filter((f) => f.endsWith(ending)).sort(), outfile = join(work, `${dev ? "dev" : "tests"}.js`);
  const contents = `import "ui/begun";\n${files.map((f) => `import "./${f}";`).join("\n")}\nimport { results } from "./kit";\nObject.assign(window, { results });`;
  await bundle({ contents, folder, ui: fileURLToPath(new URL("..", import.meta.url)).replace(/\/$/, ""), outfile, dev });
  return readFileSync(outfile);
}
/** What only a page that asks for it has in its script: a `model`, a `style` or a spread on a tag, a view, a portal, a modal dialog, `useData`. The others pay nothing for them. */
const ASKED_FOR = ["model.ts", "style.ts", "view.ts", "portal.ts", "dialog.ts", "wrong.ts", "data.ts"];
async function plain() {
  const { files } = await bundle({ contents: 'import { component, start } from "velvet"; start(component(() => () => "x"), document.body);', folder, ui: fileURLToPath(new URL("..", import.meta.url)).replace(/\/$/, ""), outfile: join(work, "plain.js") });
  const there = ASKED_FOR.filter((f) => files.some((name) => name.endsWith(`/${f}`)));
  return ["a page that asks for none of them has nothing of a model, a style, a view, a portal, a modal dialog or of what loads in its script", files.length < 5 ? `only ${files.length} sources were found in it` : there.length > 0 ? `it has ${there.join(", ")}` : null];
}
/** Pages of their own (takes/), so that what one writes brings nothing into another: what loads is in a page where a file of it writes `useData`, whose file ever that is. */
const TAKES = { library: "a package's component that loads, in an app that loads nothing itself", "hands-on": "a context handed on to another file, which loads through it", wraps: "a package's own function around useData, in an app that never writes the word", script: "a package that comes built, a script that loads through the context it is handed" };
const SENTENCE = "useData: write its name out, so that the page takes in what loads";
/** The same page that makes the name up, joined with whole.ts: as `velt build --js` gives it, which adds no import by the word. */
const WHOLE = 'import "../whole"; import "./takes/made-up";';
const takes = {};
async function taking() {
  const rows = [], ui = fileURLToPath(new URL("..", import.meta.url)).replace(/\/$/, "");
  for (const file of [...Object.keys(TAKES), "made-up", "whole"]) {
    const outfile = join(work, `${file}.js`), { files } = await bundle({ contents: file === "whole" ? WHOLE : `import "./takes/${file}";`, folder, ui, outfile });
    takes[`/${file}.js`] = readFileSync(outfile);
    const has = files.some((name) => name.endsWith("/data.ts"));
    const name = file in TAKES ? `${TAKES[file]}: what loads is in the page's script` : file === "whole" ? "the whole half, for a writer that adds no import: what loads is in the page's script" : "a page that makes the name up has nothing of what loads in its script";
    rows.push([name, has === (file !== "made-up") ? null : has ? "data.ts is in it" : "data.ts is not in it"]);
  }
  return rows;
}
/** What each of those pages said of its load, in the browser. */
async function said(tab, open) {
  const rows = [];
  for (const file of [...Object.keys(TAKES), "made-up", "whole"]) {
    await open(file);
    const { result } = await tab.send("Runtime.evaluate", { expression: "globalThis.said", returnByValue: true });
    const wanted = file in TAKES ? "pending" : file === "whole" ? "it loaded" : SENTENCE;
    rows.push([file in TAKES ? `${TAKES[file]}: it loads` : file === "whole" ? "the whole half: a page loads by a name that no file of it writes" : "a page that makes the name up is told so in a sentence", result.value === wanted ? null : `it said ${JSON.stringify(result.value)}, wanted ${JSON.stringify(wanted)}`]);
  }
  return rows;
}
let red = 0, all = [];
try {
  all.push(await plain(), ...(await taking()));
  const scripts = { "/tests.js": await script(".test.tsx", false), "/dev.js": await script(".dev.tsx", true), ...takes };
  const server = createServer(({ url }, response) => {
    const code = scripts[url];
    response.writeHead(200, { "content-type": `text/${code ? "javascript" : "html"}; charset=utf-8` }).end(code ?? (takes[`${url}.js`] ? `<!doctype html><title>tests</title><body><main id="app"></main><script src="${url}.js"></script>` : `<!doctype html><title>tests</title><script src="/${url === "/dev" ? "dev" : "tests"}.js"></script><body>`));
  });
  await new Promise((done) => server.listen(0, "127.0.0.1", done));
  // (Without its guard against a page that writes its history without an end: after some 200 entries it would take no more, and the router's tests need them.)
  await withBrowser(work, { path: process.env.BROWSER, flags: process.platform === "linux" ? ["--no-sandbox", "--disable-ipc-flooding-protection"] : [] }, async (tab) => {
    await tab.send("Page.enable");
    let loaded = () => {};
    tab.on("Page.loadEventFired", () => loaded());
    const open = async (page) => {
      const there = new Promise((done) => { loaded = done; });
      await tab.send("Page.navigate", { url: `http://127.0.0.1:${server.address().port}/${page}` });
      await there;
    };
    for (const page of ["", "dev"]) {
      await open(page);
      const { result, exceptionDetails: e } = await tab.send("Runtime.evaluate", { expression: `results(${JSON.stringify(process.argv[2] ?? "")})`, returnByValue: true, awaitPromise: true });
      if (e) throw new Error(e.exception?.description ?? e.text);
      all.push(...result.value);
    }
    // (After the others: the tests of an address go back in the history, and their page is the first in it.)
    all.push(...(await said(tab, open)));
  });
  server.close();
} finally {
  rmSync(work, { recursive: true });
}
for (const [name, why] of all) if (why !== null) console.log(`RED  ${name}\n     ${why}`), red++;
console.log(`the page's own tests: ${all.length - red} green, ${red} red`);
process.exit(red === 0 && all.length > 0 ? 0 : 1);
