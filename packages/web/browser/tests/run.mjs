// web: runs the page's own tests (*.test.tsx beside this) in a browser. usage: node run.mjs [a part of a test's name]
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
const files = readdirSync(folder).filter((f) => f.endsWith(".test.tsx")).sort();
const contents = `import "ui/begun";\n${files.map((f) => `import "./${f}";`).join("\n")}\nimport { results } from "./kit";\nObject.assign(window, { results });`;
let red = 0, all = [];
try {
  await bundle({ contents, folder, ui: fileURLToPath(new URL("..", import.meta.url)).replace(/\/$/, ""), outfile: join(work, "tests.js") });
  const code = readFileSync(join(work, "tests.js"));
  const server = createServer(({ url }, response) => {
    const script = url === "/tests.js";
    response.writeHead(200, { "content-type": `text/${script ? "javascript" : "html"}; charset=utf-8` }).end(script ? code : '<!doctype html><title>tests</title><script src="/tests.js"></script><body>');
  });
  await new Promise((done) => server.listen(0, "127.0.0.1", done));
  // (Without its guard against a page that writes its history without an end: after some 200 entries it would take no more, and the router's tests need them.)
  await withBrowser(work, { path: process.env.BROWSER, flags: process.platform === "linux" ? ["--no-sandbox", "--disable-ipc-flooding-protection"] : [] }, async (tab) => {
    await tab.send("Page.enable");
    const loaded = new Promise((done) => tab.on("Page.loadEventFired", done));
    await tab.send("Page.navigate", { url: `http://127.0.0.1:${server.address().port}/` });
    await loaded;
    const { result, exceptionDetails: e } = await tab.send("Runtime.evaluate", { expression: `results(${JSON.stringify(process.argv[2] ?? "")})`, returnByValue: true, awaitPromise: true });
    if (e) throw new Error(e.exception?.description ?? e.text);
    all = result.value;
  });
  server.close();
} finally {
  rmSync(work, { recursive: true });
}
for (const [name, why] of all) if (why !== null) console.log(`RED  ${name}\n     ${why}`), red++;
console.log(`the page's own tests: ${all.length - red} green, ${red} red`);
process.exit(red === 0 && all.length > 0 ? 0 : 1);
