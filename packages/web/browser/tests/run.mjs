// web: runs the page's own tests (*.page.tsx beside this) in a browser, and those of a development build (*.dev.tsx) in a script built as one.
// (Not *.page.tsx: `velt test` looks for these, builds each as a program of Velt and finds no page.)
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
// (The one beside these tests: in a copy with a break in it, the copy's.)
const { transform } = await import(new URL("../transform.mjs", import.meta.url));

const folder = fileURLToPath(new URL("./", import.meta.url)), work = mkdtempSync(join(tmpdir(), "velvet-web-tests-"));
/** The script of the tests whose names end so. */
async function script(ending, dev) {
  const files = readdirSync(folder).filter((f) => f.endsWith(ending)).sort(), outfile = join(work, `${dev ? "dev" : "tests"}.js`);
  const contents = `import "ui/begun";\n${files.map((f) => `import "./${f}";`).join("\n")}\nimport { results } from "./kit";\nObject.assign(window, { results });`;
  await bundle({ contents, folder, ui: fileURLToPath(new URL("..", import.meta.url)).replace(/\/$/, ""), outfile, dev });
  return readFileSync(outfile);
}
/** What only a page that asks for it has in its script: a `model`, a `style` or a spread on a tag, a view, a portal, a modal dialog, `useData`. The others pay nothing for them. */
const ASKED_FOR = ["model.ts", "style.ts", "styled.ts", "spread.ts", "view.ts", "portal.ts", "dialog.ts", "wrong.ts", "data.ts", "trusted.ts"];
async function plain() {
  const { files } = await bundle({ contents: 'import { component, start } from "velvet"; start(component(() => () => "x"), document.body);', folder, ui: fileURLToPath(new URL("..", import.meta.url)).replace(/\/$/, ""), outfile: join(work, "plain.js") });
  const there = ASKED_FOR.filter((f) => files.some((name) => name.endsWith(`/${f}`)));
  return ["a page that asks for none of them has nothing of a model, a style, a view, a portal, a modal dialog or of what loads in its script", files.length < 5 ? `only ${files.length} sources were found in it` : there.length > 0 ? `it has ${there.join(", ")}` : null];
}
/** Pages of their own (takes/), so that what one writes brings nothing into another: what loads is in a page where a file of it writes `useData`, whose file ever that is. */
const TAKES = { library: "a package's component that loads, in an app that loads nothing itself", "hands-on": "a context handed on to another file, which loads through it", "in-page": "the same where the other file lies in a folder `browser` of the app's own", wraps: "a package's own function around useData, in an app that never writes the word", script: "a package that comes built, a script that loads through the context it is handed" };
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
/**
 * Pages with a spread on a tag (takes/): the code for a style as an object is in a page's script when some file of the page writes the word `style`, and not
 * otherwise. What each shows in the browser; the last also as a development build, which says why.
 */
const WARNS = "style: a spread holds a style as an object, and no script of this page writes the word `style`: it is left out. Write style={…} on the tag, or the name where the object is made";
const SPREADS = [
  ["spread", false, false, '<p title="a title" lang="en">x</p>', "a spread that holds no style: nothing of a style is in the page's script"],
  ["spread-look", false, true, '<p title="a title" style="color: red; padding-left: 2px;">x</p>', "a spread whose style another file made and named: the page has the code, and the style"],
  ["spread-made-up", false, false, '<p title="a title">x</p><i style="color: blue">y</i> ', "a spread whose style has a name that is put together: an object is left out, a text is an attribute"],
  ["spread-data", false, false, '<p title="a title" style="color: red;">x</p> 0 <p title="another" style="color: red;">x</p> ', "a spread whose style came as data, in a server's page: what the server wrote stays at the takeover, and a later change of it does nothing"],
  ["spread-data", true, false, `<p title="a title" style="color: red;">x</p> 1 <p title="another" style="color: red;">x</p> ${WARNS}|${WARNS}`, "the same in a development build: said at the takeover, and at the change"],
  ["spread-made-up", true, false, `<p title="a title">x</p><i style="color: blue">y</i> ${WARNS}`, "the same in a development build: it is left out, and said why"],
];
async function spreading() {
  const rows = [], ui = fileURLToPath(new URL("..", import.meta.url)).replace(/\/$/, "");
  for (const [file, dev, styled, , what] of SPREADS) {
    const name = `${file}${dev ? "-dev" : ""}`, outfile = join(work, `${name}.js`), { files } = await bundle({ contents: `import "./takes/${file}";`, folder, ui, outfile, dev });
    takes[`/${name}.js`] = readFileSync(outfile);
    const has = ["/style.ts", "/styled.ts", "web-html/src/style.ts"].filter((end) => files.some((f) => f.endsWith(end))).length;
    rows.push([`${what} (its script)`, has === (styled ? 3 : 0) && files.some((f) => f.endsWith("/spread.ts")) ? null : `${has} of the three files of a style are in it, with ${files.filter((f) => f.endsWith("/spread.ts")).length} of a spread`]);
  }
  return rows;
}
async function spread(tab, open) {
  const rows = [];
  for (const [file, dev, , wanted, what] of SPREADS) {
    await open(`${file}${dev ? "-dev" : ""}`);
    const { result } = await tab.send("Runtime.evaluate", { expression: "globalThis.said", returnByValue: true });
    rows.push([what, result.value === wanted ? null : `it said ${JSON.stringify(result.value)}, wanted ${JSON.stringify(wanted)}`]);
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
/** What the transform refuses when a script is built: `html` beside children. */
function refusals() {
  const said = (source) => { try { transform("x.tsx", source); return "taken"; } catch (e) { return e.message; } };
  const both = said('const a = <div html={h}>more</div>;'), kid = said('const a = <div html={h}><i /></div>;'), alone = said('const a = [<div html={h} />, <div html={h}></div>];');
  return ["html beside children is refused when the script is built", both.includes("this <div> has children as well") && kid.includes("this <div> has children as well") && alone === "taken" ? null : `${both} / ${kid} / ${alone}`];
}
/** The tags that can't have `html` are one list, written twice: the page's and the server's. */
function lists() {
  const page = readFileSync(new URL("../trusted.ts", import.meta.url), "utf8").match(/const REFUSES = \/\^\((.*?)\)\$\//)[1].split("|").sort();
  const velt = readFileSync(here("packages/web-ssr/src/raw.velt"), "utf8"), from = velt.indexOf("function refuses");
  const server = [...velt.slice(from, velt.indexOf("default:", from)).matchAll(/case "([a-z]+)":/g)].map((m) => m[1]).sort();
  return ["the tags that can't have html are the same on a page and on a server", page.length > 5 && `${page}` === `${server}` ? null : `the page has ${page}, the server ${server}`];
}
let red = 0, all = [];
try {
  all.push(await plain(), ...(await taking()), ...(await spreading()));
  all.push(refusals());
  all.push(lists());
  const scripts = { "/tests.js": await script(".page.tsx", false), "/dev.js": await script(".dev.tsx", true), ...takes };
  const server = createServer(({ url }, response) => {
    const code = scripts[url];
    response.writeHead(200, { "content-type": `text/${code ? "javascript" : "html"}; charset=utf-8` }).end(code ?? (takes[`${url}.js`] ? `<!doctype html><title>tests</title><body><main id="app"></main><script src="${url}.js"></script>` : `<!doctype html><title>tests</title><i id="__ui"></i><script src="/${url === "/dev" ? "dev" : "tests"}.js"></script><body>`));
  });
  await new Promise((done) => server.listen(0, "127.0.0.1", done));
  // (Without its guard against a page that writes its history without an end: after some 200 entries it would take no more, and the router's tests need them.)
  await withBrowser(work, { path: process.env.BROWSER, flags: [...(process.platform === "linux" ? ["--no-sandbox"] : []), "--disable-ipc-flooding-protection"], limit: 180000 }, async (tab) => {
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
      const { result, exceptionDetails: e } = await tab.send("Runtime.evaluate", { expression: `results(${JSON.stringify(process.argv[2] ?? "")}, ${process.env.BROWSER === "webkit" ? 40 : null})`, returnByValue: true, awaitPromise: true });
      if (e) throw new Error(e.exception?.description ?? e.text);
      all.push(...result.value);
    }
    // (After the others: the tests of an address go back in the history, and their page is the first in it.)
    all.push(...(await said(tab, open)), ...(await spread(tab, open)));
  });
  server.close();
} finally {
  rmSync(work, { recursive: true });
}
for (const [name, why] of all) if (why !== null) console.log(`RED  ${name}\n     ${why}`), red++;
console.log(`the page's own tests: ${all.length - red} green, ${red} red`);
process.exit(red === 0 && all.length > 0 ? 0 : 1);
