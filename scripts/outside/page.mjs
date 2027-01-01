// scripts/outside (tool): the outside app's page in a browser without a window. usage: node page.mjs <app's folder> <folder of installed packages> <work>
// The script of the page is made by page-script.mjs, of the app's files and the packages as they were installed. Then the page is opened: the
// caption and the kite of the two packages are read from it, the label that only a page has, and one press changes what a package shows.
// $COMMON_NODE: the folder with esbuild and typescript (scripts/quick.sh tools). $BROWSER: the browser.

import { copyFileSync, mkdirSync, writeFileSync } from "node:fs";
import { join, resolve } from "node:path";
import { until, withBrowser } from "../web/browser.mjs";
import { pageScript } from "./page-script.mjs";

const [app, installed, work] = process.argv.slice(2).map((p) => resolve(p));
const LIMIT = 20000;

mkdirSync(work, { recursive: true });
await pageScript({ app, installed, contents: 'import { start } from "velvet"; import { Page } from "./src/page.velt"; start(Page, document.getElementById("app"));', outfile: join(work, "page.js") });
writeFileSync(join(work, "index.html"), '<!doctype html><meta charset="utf-8"><title>outside</title><link rel="icon" href="data:,"><body><div id="app"></div><script src="page.js"></script>');

// The font of the package glyphs, at the address that the page's rule names, as an app's server would give it there.
copyFileSync(join(installed, "glyphs.font-1.0.0", "src", "assets", "marks.ttf"), join(work, "marks.ttf"));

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
  // The font's file is held back until the page was looked at without it.
  // (A browser may ask for it a second time: all that come after are let through.)
  const held = [];
  let free = false;
  const letGo = (requestId) => tab.send("Fetch.continueRequest", { requestId });
  tab.on("Fetch.requestPaused", ({ requestId }) => { if (free) letGo(requestId).catch((e) => errors.push(e.message)); else held.push(requestId); });
  await tab.send("Fetch.enable", { patterns: [{ urlPattern: "*/marks.ttf" }] });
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
  // A package with two files of the same exports: here the page's is taken, which asks the browser once the page is shown.
  await wait(tab, "what the browser says of the machine", 'document.querySelector("#machine")?.textContent === `${navigator.hardwareConcurrency} processors`');
  // A letter of the package's font: its box is as large before the font is there as after it, and what the browser draws by that name is the ring.
  const box = 'document.querySelector("#letter span")?.getBoundingClientRect().width === 20';
  await wait(tab, "the letter in its box", `${box} && document.querySelector("#letter span").textContent === "\\u{E005}"`);
  await until("the page asks for the font by its rule", () => held.length > 0, LIMIT);
  await wait(tab, "no font of the package while its file is held", `![...document.fonts].some((f) => f.status === "loaded") && ${box}`);
  free = true;
  for (const requestId of held) await letGo(requestId);
  await wait(tab, "the package's font, by the page's rule", `[...document.fonts].some((f) => f.family.replaceAll('"', "") === "glyphs" && f.status === "loaded")`);
  await wait(tab, "the ring as the font's letter: its hole, its band and the corner", `(() => {
    const pen = new OffscreenCanvas(240, 240).getContext("2d");
    pen.font = '240px "glyphs"';
    pen.fillText("\\u{E005}", 0, 240);
    const ink = (x, y) => pen.getImageData(x * 10 + 5, y * 10 + 5, 1, 1).data[3];
    return [ink(12, 12), ink(12, 4), ink(0, 0)].join() === "0,255,0";
  })()`);
  await wait(tab, "the letter's box as large as before", box);
  if (errors.length > 0) throw new Error(`page: the page threw: ${errors.join("; ")}`);
});
console.log("page: caption, kite, the ring as SVG, the page's label and the browser's own word of the machine; a press made the kite and the ring larger");
