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
/** What only a page that asks for it has in its script: a `model`, a `style` or a spread on a tag, a view, a portal, a modal dialog. The others pay nothing for them. */
const ASKED_FOR = ["model.ts", "style.ts", "view.ts", "portal.ts", "dialog.ts", "wrong.ts", "trusted.ts"];
async function plain() {
  const { files } = await bundle({ contents: 'import { component, start } from "velvet"; start(component(() => () => "x"), document.body);', folder, ui: fileURLToPath(new URL("..", import.meta.url)).replace(/\/$/, ""), outfile: join(work, "plain.js") });
  const there = ASKED_FOR.filter((f) => files.some((name) => name.endsWith(`/${f}`)));
  return ["a page that asks for none of them has nothing of a model, a style, a view, a portal or a modal dialog in its script", files.length < 5 ? `only ${files.length} sources were found in it` : there.length > 0 ? `it has ${there.join(", ")}` : null];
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
  all.push(await plain());
  all.push(refusals());
  all.push(lists());
  const scripts = { "/tests.js": await script(".test.tsx", false), "/dev.js": await script(".dev.tsx", true) };
  const server = createServer(({ url }, response) => {
    const code = scripts[url];
    response.writeHead(200, { "content-type": `text/${code ? "javascript" : "html"}; charset=utf-8` }).end(code ?? `<!doctype html><title>tests</title><script src="/${url === "/dev" ? "dev" : "tests"}.js"></script><body>`);
  });
  await new Promise((done) => server.listen(0, "127.0.0.1", done));
  // (Without its guard against a page that writes its history without an end: after some 200 entries it would take no more, and the router's tests need them.)
  await withBrowser(work, { path: process.env.BROWSER, flags: process.platform === "linux" ? ["--no-sandbox", "--disable-ipc-flooding-protection"] : [] }, async (tab) => {
    await tab.send("Page.enable");
    let loaded = () => {};
    tab.on("Page.loadEventFired", () => loaded());
    for (const page of ["", "dev"]) {
      const there = new Promise((done) => { loaded = done; });
      await tab.send("Page.navigate", { url: `http://127.0.0.1:${server.address().port}/${page}` });
      await there;
      const { result, exceptionDetails: e } = await tab.send("Runtime.evaluate", { expression: `results(${JSON.stringify(process.argv[2] ?? "")})`, returnByValue: true, awaitPromise: true });
      if (e) throw new Error(e.exception?.description ?? e.text);
      all.push(...result.value);
    }
  });
  server.close();
} finally {
  rmSync(work, { recursive: true });
}
for (const [name, why] of all) if (why !== null) console.log(`RED  ${name}\n     ${why}`), red++;
console.log(`the page's own tests: ${all.length - red} green, ${red} red`);
process.exit(red === 0 && all.length > 0 ? 0 : 1);
