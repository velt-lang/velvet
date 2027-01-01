// scripts/outside (tool): the outside app's page in a browser without a window. usage: node page.mjs <app's folder> <folder of installed packages> <work>
// The script of the page is made by page-script.mjs, of the app's files and the packages as they were installed. Then the page is opened: the
// caption and the kite of the two packages are read from it, the label that only a page has, and one press changes what a package shows.
// $COMMON_NODE: the folder with esbuild and typescript (scripts/quick.sh tools). $BROWSER: the browser.

import { mkdirSync, writeFileSync } from "node:fs";
import { join, resolve } from "node:path";
import { until, withBrowser } from "../web/browser.mjs";
import { pageScript } from "./page-script.mjs";

const [app, installed, work] = process.argv.slice(2).map((p) => resolve(p));
const LIMIT = 20000;

mkdirSync(work, { recursive: true });
await pageScript({ app, installed, contents: 'import { start } from "velvet"; import { Page } from "./src/page.velt"; start(Page, document.getElementById("app"));', outfile: join(work, "page.js") });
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
  // A package with two files of the same exports: here the page's is taken, which asks the browser once the page is shown.
  await wait(tab, "what the browser says of the machine", 'document.querySelector("#machine")?.textContent === `${navigator.hardwareConcurrency} processors`');
  if (errors.length > 0) throw new Error(`page: the page threw: ${errors.join("; ")}`);
});
console.log("page: caption, kite, the ring as SVG, the page's label and the browser's own word of the machine; a press made the kite and the ring larger");
