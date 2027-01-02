// web: whether what other-browsers.mjs says in another engine's words does there what it does in Chromium: a small page writes down what it gets. Without it a test
// could pass in an engine in which its press, its finger or its `scripts: false` never came. usage: BROWSER=firefox node engines-test.mjs

import { mkdtempSync, rmSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { Cannot, until, withBrowser } from "./browser.mjs";

const path = process.env.BROWSER, folder = mkdtempSync(join(tmpdir(), "velvet-engines-"));
writeFileSync(join(folder, "index.html"), `<!doctype html><title>no script ran</title><body style="margin:0"><button id="b" style="width:100px;height:40px">b</button><input id="i"><script src="page.js"></script>`);
writeFileSync(join(folder, "page.js"), `document.title = "ran"; window.got = [];
  for (const type of ["click", "touchstart", "touchend", "keydown", "input", "wheel", "focus", "blur"]) addEventListener(type, (e) => got.push(type + (e.key ? " " + e.key : "") + (e.target.id ? " " + e.target.id : "")), true);
  console.log("said", 1); setTimeout(() => { throw new Error("thrown"); });`);

let red = 0;
function same(what, seen, wanted) {
  const [a, b] = [seen, wanted].map((one) => JSON.stringify(one));
  if (a !== b) red++;
  console.log(a === b ? `ok   ${what}` : `RED  ${what}: seen ${a}, wanted ${b}`);
}
/** What can't be tried is said, and is no fault. */
async function tried(what, run, wanted) {
  try {
    same(what, await run(), wanted);
  } catch (error) {
    if (!(error instanceof Cannot)) throw error;
    console.log(`left out ${what}: ${error.message}`);
  }
}
const use = (scripts, run) => withBrowser(folder, { path, flags: process.platform === "linux" ? ["--no-sandbox"] : [], scripts }, run);
const open = async (tab) => {
  await tab.send("Page.navigate", { url: `${tab.origin}/index.html` });
  await until("the page", () => tab.evaluate("location.pathname === '/index.html' && document.readyState === 'complete'"), 10000);
};

try {
  await use(true, async (tab) => {
    const told = [];
    tab.on("Page.loadEventFired", () => told.push("loaded"));
    tab.on("Runtime.consoleAPICalled", ({ args }) => told.push(args.map(({ value }) => value).join(" ")));
    tab.on("Runtime.exceptionThrown", ({ exceptionDetails: e }) => told.push((e.exception?.description ?? e.text).split("\n")[0]));
    tab.on("Network.responseReceived", ({ type, response }) => type !== "Other" && told.push(`${type} ${response.status}`));
    for (const what of ["Page", "Runtime", "Network"]) await tab.send(`${what}.enable`);
    await open(tab);
    await until("all that is told", () => told.length >= 5, 5000).catch(() => {});
    same("tells of the page, its script, what it says and throws, and that it has loaded", told.toSorted(), ["Document 200", "Error: thrown", "Script 200", "loaded", "said 1"]);
    const got = () => tab.evaluate("got.splice(0)"), mouse = (type, more) => tab.send("Input.dispatchMouseEvent", { type, x: 20, y: 20, button: "left", clickCount: 1, ...more });
    await got();
    await tried("a press, and the focus with it", async () => (await mouse("mousePressed"), await mouse("mouseReleased"), (await got()).filter((one) => one !== "focus" && one !== "blur")), ["focus b", "click b"]);
    await tried("a text at once", async () => (await tab.evaluate("document.querySelector('#i').focus()"), await tab.send("Input.insertText", { text: "añ" }), [(await got()).includes("input i"), await tab.evaluate("document.querySelector('#i').value")]), [true, "añ"]);
    await tried("a key", async () => (await tab.send("Input.dispatchKeyEvent", { type: "rawKeyDown", key: "ArrowLeft", code: "ArrowLeft", windowsVirtualKeyCode: 37 }), await tab.send("Input.dispatchKeyEvent", { type: "keyUp", key: "ArrowLeft", code: "ArrowLeft", windowsVirtualKeyCode: 37 }), await got()), ["keydown ArrowLeft i"]);
    await tried("a wheel", async () => (await mouse("mouseWheel", { button: "none", deltaX: 0, deltaY: 50 }), await until("the wheel", async () => (await tab.evaluate("got.length")) > 0, 3000).catch(() => {}), await got()), ["wheel b"]);
    await tried("a finger", async () => {
      await tab.send("Input.dispatchTouchEvent", { type: "touchStart", touchPoints: [{ x: 20, y: 20 }] });
      await tab.send("Input.dispatchTouchEvent", { type: "touchEnd", touchPoints: [] });
      return (await got()).filter((one) => one.startsWith("touch"));
    }, ["touchstart b", "touchend b"]);
    await tried("a size", async () => (await tab.send("Emulation.setDeviceMetricsOverride", { width: 640, height: 400, deviceScaleFactor: 1, mobile: false }), await tab.evaluate("[innerWidth, innerHeight]")), [640, 400]);
    const wrong = await tab.send("Runtime.evaluate", { expression: "nobody.there" });
    same("an error is one", /ReferenceError: .*nobody/.test(wrong.exceptionDetails?.exception?.description), true);
    same("several statements come to the last", await tab.evaluate("{ const a = 2; a + 1; }"), 3);
  });
  await use(false, async (tab) => {
    await open(tab);
    same("without scripts the page's own don't run, and it can be asked all the same", await tab.evaluate("document.title"), "no script ran");
  });
} finally {
  rmSync(folder, { recursive: true, force: true });
}
process.exit(red === 0 ? 0 : 1);
