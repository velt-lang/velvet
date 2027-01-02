// velvet/use, a page's half, in a real browser: a button under a field whose long message comes when the field is left. One press of the button has to
// reach it, with a mouse and with a finger; by the keyboard the message comes at once. usage: node press.browser.mjs
// $COMMON_NODE: the folder with esbuild (scripts/quick.sh tools). $BROWSER: the browser. The page is written here and has nothing of Velvet but this half:
// the order in which a browser hands out a press's events is what is tested.

import { createRequire } from "node:module";
import { mkdirSync, writeFileSync } from "node:fs";
import { fileURLToPath } from "node:url";
import { Cannot, until, withBrowser } from "../../../scripts/web/browser.mjs";

const root = fileURLToPath(new URL("../../..", import.meta.url));
const { buildSync } = createRequire(`${process.env.COMMON_NODE}/`)("esbuild");
const folder = `${root}target/common/press`;
const LIMIT = 10000;
mkdirSync(folder, { recursive: true });
buildSync({ entryPoints: [`${root}packages/use/browser/lib.ts`], bundle: true, format: "iife", globalName: "use", target: "es2022", outfile: `${folder}/use.js`, logLevel: "warning" });
// `?at-once` is the page as it was before: what a field says comes the moment it is left. It shows that this test can fail.
writeFileSync(`${folder}/index.html`, `<!doctype html><meta name="viewport" content="width=device-width"><body style="margin:0">
<form id="form"><input id="title" style="display:block"><div id="wrong"></div><button id="send" style="display:block;height:40px">Add</button></form>
<input id="other">
<script src="/use.js"></script>
<script>
  let draw = () => {};
  const signal = (value) => { let now = value; return { get value() { return now; }, set value(next) { now = next; draw(); } }; };
  const adding = use.useForm({ signal }, { first: { title: "" }, rules: (book, issues) => { if (book.title === "") issues.wrong("title", "A book has a title."); }, send: async () => {} });
  window.submits = 0;
  const title = document.querySelector("#title"), wrong = document.querySelector("#wrong"), field = adding.field("title");
  draw = () => { const says = adding.shown("title"); wrong.textContent = says ?? ""; wrong.style.height = says === null ? "0" : "300px"; };
  title.addEventListener("blur", () => (location.search === "?at-once" ? field.model.wasAt() : field.onBlur()));
  document.querySelector("#form").addEventListener("submit", (event) => { window.submits += 1; adding.form.onSubmit(event); });
  window.again = () => { adding.reset(); window.submits = 0; title.focus(); };
</script>`);

const must = (ok, what) => { if (!ok) throw new Error(`press: ${what}`); };

let fingers = "by finger";
await withBrowser(folder, { path: process.env.BROWSER, flags: process.platform === "linux" ? ["--no-sandbox"] : [] }, async (tab) => {
  const open = async (query) => {
    await tab.send("Page.navigate", { url: `${tab.origin}/index.html${query}` });
    await until("the page", () => tab.evaluate('document.readyState === "complete" && typeof window.again === "function"'), LIMIT);
  };
  /** The button's middle, where it stands now. */
  const button = async () => JSON.parse(await tab.evaluate('(() => { const r = document.querySelector("#send").getBoundingClientRect(); return JSON.stringify({ x: r.x + r.width / 2, y: r.y + r.height / 2 }); })()'));
  const state = async () => JSON.parse(await tab.evaluate('JSON.stringify({ submits: window.submits, says: document.querySelector("#wrong").textContent })'));
  const mouse = async () => {
    await tab.evaluate("window.again()");
    const at = await button();
    for (const type of ["mousePressed", "mouseReleased"]) await tab.send("Input.dispatchMouseEvent", { type, ...at, button: "left", clickCount: 1 });
  };
  const finger = async () => {
    await tab.evaluate("window.again()");
    const at = await button();
    await tab.send("Input.dispatchTouchEvent", { type: "touchStart", touchPoints: [at] });
    await tab.send("Input.dispatchTouchEvent", { type: "touchEnd", touchPoints: [] });
  };
  const said = () => until("what the field says after the press", async () => (await state()).says !== "", LIMIT);

  await tab.send("Page.enable");
  // (A browser without a window hands out blur only to a page that is told it has the focus.)
  await tab.send("Emulation.setFocusEmulationEnabled", { enabled: true });
  await open("");
  // By the keyboard the field speaks at once, in the same turn: the focus goes on, and no press is under way.
  const atOnce = await tab.evaluate('(() => { window.again(); document.querySelector("#other").focus(); return document.querySelector("#wrong").textContent; })()');
  must(atOnce === "A book has a title.", `left by the keyboard, the field said "${atOnce}" at once`);

  await mouse();
  await said();
  must((await state()).submits === 1, `a mouse's press on the button under the field reached it ${(await state()).submits} times, not once`);

  await tab.send("Emulation.setTouchEmulationEnabled", { enabled: true, maxTouchPoints: 1 });
  await tab.send("Emulation.setEmitTouchEventsForMouse", { enabled: false });
  await open("");
  try {
    await finger();
    await said();
    must((await state()).submits === 1, `a finger's tap on the button under the field reached it ${(await state()).submits} times, not once`);
  } catch (error) {
    if (!(error instanceof Cannot)) throw error;
    fingers = `not by finger: ${error.message}`;
  }
  await tab.send("Emulation.setTouchEmulationEnabled", { enabled: false });

  // The page as it was: the message comes with the blur, the button is gone from under the mouse, and the press misses.
  await open("?at-once");
  await mouse();
  await said();
  must((await state()).submits === 0, "with the message at the blur the press still reached the button: this test can't see the fault");
});
console.log(`press: one press reaches a button under a field's long message, by mouse and ${fingers}; by the keyboard the field speaks at once`);
