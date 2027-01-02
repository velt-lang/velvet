// web: whether what other-browsers.mjs says in another engine's words does there what it does in Chromium: a small page writes down what it gets. Without it a test
// could pass in an engine in which its press, its finger or its `scripts: false` never came. usage: BROWSER=firefox node engines-test.mjs

import { spawn } from "node:child_process";
import { existsSync, mkdirSync, mkdtempSync, rmSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { Cannot, until, withBrowser } from "./browser.mjs";
import { arrive, endStarted, webkit } from "./webkit.mjs";

const path = process.env.BROWSER, folder = mkdtempSync(join(tmpdir(), "velvet-engines-"));
writeFileSync(join(folder, "index.html"), `<!doctype html><title>no script ran</title><body style="margin:0"><button id="b" style="width:100px;height:40px">b</button><input id="i"><script src="page.js"></script>`);
for (const name of ["never.png", "favicon.ico", "gone.html"]) writeFileSync(join(folder, name), "");
writeFileSync(join(folder, "page.js"), `document.title = "ran"; window.got = []; window.first = window.before ?? "nothing";
  for (const type of ["click", "touchstart", "touchend", "keydown", "input", "wheel", "focus", "blur"]) addEventListener(type, (e) => got.push(type + (e.key ? " " + e.key : "") + (e.target.id ? " " + e.target.id : "")), true);
  console.log("said", 1); setTimeout(() => { throw new Error("thrown"); });`);

let red = 0;
function same(what, seen, wanted) {
  const [a, b] = [seen, wanted].map((one) => JSON.stringify(one));
  if (a !== b) red++;
  console.log(a === b ? `ok   ${what}` : `RED  ${what}: seen ${a}, wanted ${b}`);
}
/** What the driver of an engine in `lacking` can't do is said, and is no fault; in any other it is one. */
async function tried(what, run, wanted, lacking = []) {
  try {
    same(what, await run(), wanted);
  } catch (error) {
    if (!(error instanceof Cannot) || !lacking.includes(path)) throw error;
    console.log(`left out ${what}: ${error.message}`);
  }
}
/** A page takes a while to go, and its driver may not answer meanwhile: neither is to be taken for the next one. What `look` gives comes from a list here. */
async function arrives() {
  const all = [null, null, [1, "complete"], "sent", [1, "complete"], null, [1, "loading"], [2, "loading"], [3, "complete"]], seen = [];
  const next = () => { seen.push(all[0]); return all.shift(); };
  await arrive("the next page", async () => next(), async ([old]) => { seen.push(`left ${old}`); next(); }, 5000, until);
  same("it is sent off once the old page is known, and there is the first that isn't it", seen, [null, null, [1, "complete"], "left 1", "sent", [1, "complete"], null, [1, "loading"], [2, "loading"]]);
  const silent = await arrive("nowhere", async () => null, () => seen.push("sent blindly"), 300, until).then(() => "there", () => "an error");
  same("  and where the old one is never known, that is an error", [silent, seen.includes("sent blindly")], ["an error", false]);
}
/** Two pages that never get ready: one whose server doesn't end it, and one that has all come and waits for a picture. */
const odd = (at, body, request, response) => {
  if (at === "/never.png") return true;
  // (As an app answers that has a page of its own for what isn't there.)
  if (["/favicon.ico", "/gone.html"].includes(at)) return response.writeHead(404, { "content-type": "text/html" }).end("<!doctype html>nothing"), true;
  if (!["/unended", "/unready"].includes(new URL(request.url, "http://a").search.replace("?", "/"))) return false;
  const unended = request.url.endsWith("unended");
  response.writeHead(200, { "content-type": "text/html" }).write(`<!doctype html><title>${unended ? "unended" : "unready"}</title><body><!--${" ".repeat(5000)}-->some${unended ? "" : '<img src="/never.png">'}`);
  if (!unended) response.end();
  return true;
};
const use = (scripts, run, keeps = true) => withBrowser(folder, { path, flags: process.platform === "linux" ? ["--no-sandbox"] : [], scripts, keeps, odd, limit: 15000 }, run);
/** How a press ends: well, in what is left out, or in an error. */
const pressed = (tab) => tab.send("Input.dispatchMouseEvent", { type: "mousePressed", x: 5, y: 5, button: "left", clickCount: 1 })
  .then(() => "pressed", (error) => (error instanceof Cannot ? "left out" : "an error"));
const open = async (tab) => {
  await tab.send("Page.navigate", { url: `${tab.origin}/index.html` });
  await until("the page", () => tab.evaluate("location.pathname === '/index.html' && document.readyState === 'complete'"), 10000);
};

/** What of WebKit's is ended afterwards: the browser of this very run, and no other process that has its number by then. */
async function ends() {
  const file = join(folder, "browser.pid"), wait = ["-e", "console.log(1); setInterval(() => {}, 1000)"];
  const [ours, others] = [folder, `${folder}-another`].map((XDG_DATA_HOME) => spawn(process.execPath, wait, { stdio: ["ignore", "pipe", "ignore"], env: { ...process.env, XDG_DATA_HOME } }));
  try {
    await Promise.all([ours, others].map((child) => new Promise((runs) => child.stdout.once("data", runs))));
    const ended = (text) => {
      const all = [];
      writeFileSync(file, text);
      endStarted(file, folder, (...one) => all.push(one.join(" ")));
      return all;
    };
    same("the browser of this run is ended", ended(`${ours.pid}\n`), [`${ours.pid} SIGKILL`]);
    same("a number that is another's by now is left alone", ended(`${others.pid}\n`), []);
    for (const text of ["", "0", "1", "-1", `-${ours.pid}`, `${ours.pid} ${ours.pid}`, "a"]) same(`"${text.replaceAll(ours.pid, "n")}" is no number of a browser`, ended(text), []);
    const over = new Promise((gone) => ours.once("exit", gone));
    ours.kill("SIGKILL");
    await over;
    same("one that has ended is left alone", ended(`${ours.pid}\n`), []);
  } finally { ours.kill("SIGKILL"); others.kill("SIGKILL"); }
}
/** A browser whose folder can't be written to starts nothing: a driver of ours, which comes before the true one, writes down each start. */
async function unwritten() {
  const ours = join(folder, "drivers"), starts = join(folder, "starts"), { PATH } = process.env;
  mkdirSync(ours);
  writeFileSync(join(ours, "WebKitWebDriver"), `#!/bin/sh\necho start >> "${starts}"\n`, { mode: 0o755 });
  const wait = async () => { await until("a start", () => existsSync(starts), 5000); throw new Error("started"); };
  const run = (profile) => webkit(profile, 5000, wait, { scripts: true }).then(() => "it runs", (error) => error.code ?? error.message);
  process.env.PATH = `${ours}:${PATH}`;
  try {
    same("a folder that can't be written is an error, and no driver starts", [await run(join(folder, "nowhere")), existsSync(starts)], ["ENOENT", false]);
    same("  which would have been seen", [await run(folder), existsSync(starts)], ["started", true]);
  } finally { process.env.PATH = PATH; }
}

try {
  if (path === "webkit") {
    await ends();
    await unwritten();
    await arrives();
  }
  await use(true, async (tab) => {
    const told = [];
    tab.on("Page.loadEventFired", () => told.push("loaded"));
    tab.on("Runtime.consoleAPICalled", ({ args }) => told.push(args.map(({ value }) => value).join(" ")));
    tab.on("Runtime.exceptionThrown", ({ exceptionDetails: e }) => told.push((e.exception?.description ?? e.text).split("\n")[0]));
    tab.on("Network.responseReceived", ({ type, response }) => type !== "Other" && told.push(`${type} ${response.status}`));
    for (const what of ["Page", "Runtime", "Network"]) await tab.send(`${what}.enable`);
    // (In an empty page on the way it would be thrown, and told below.)
    await tab.send("Page.addScriptToEvaluateOnNewDocument", { source: "if (!isSecureContext) throw new Error('in no page')" }).catch((error) => { if (!(error instanceof Cannot) || path !== "webkit") throw error; });
    await open(tab);
    await until("all that is told", () => told.length >= 5, 5000).catch(() => {});
    same("tells of the page, its script, what it says and throws, and that it has loaded", told.toSorted(), ["Document 200", "Error: thrown", "Script 200", "loaded", "said 1"]);
    // (Sound, and what else a browser keeps until somebody presses something, would be tried without it.)
    same("to ask the page is no press of its user", await tab.evaluate("navigator.userActivation.hasBeenActive"), false);
    await tried(path === "webkit" ? "nor where the test says so: WebKit's driver can't say it" : "and it is one where the test says so", async () => (await tab.send("Runtime.evaluate", { expression: "navigator.userActivation.isActive", userGesture: true, returnByValue: true })).result.value, path !== "webkit");
    const got = () => tab.evaluate("got.splice(0)"), mouse = (type, more) => tab.send("Input.dispatchMouseEvent", { type, x: 20, y: 20, button: "left", clickCount: 1, ...more });
    await got();
    await tried("a press, and the focus with it", async () => (await mouse("mousePressed"), await mouse("mouseReleased"), (await got()).filter((one) => one !== "focus" && one !== "blur")), ["focus b", "click b"]);
    // (What a robot can't do lets go of all that it holds, and then it doesn't know any more where its mouse was.)
    const gives = (method, params) => tab.send(method, params).then(() => "done", (error) => { if (!(error instanceof Cannot)) throw error; return "left out"; });
    const other = ["firefox", "webkit"].includes(path) ? "left out" : "done";
    same("a key that has no place is left out where every key gets one", await gives("Input.dispatchKeyEvent", { type: "keyDown", key: "b", code: "", windowsVirtualKeyCode: 229 }), other);
    await got();
    await tried("  and a press after it is where the last one was", async () => (await tab.evaluate("addEventListener('click', (e) => { window.where = [e.clientX, e.clientY]; }, { once: true }), 0"), await mouse("mousePressed"), await mouse("mouseReleased"), await got(), await tab.evaluate("where")), [20, 20]);
    await tried("a text at once", async () => (await tab.evaluate("document.querySelector('#i').focus()"), await tab.send("Input.insertText", { text: "añ" }), [(await got()).includes("input i"), await tab.evaluate("document.querySelector('#i').value")]), [true, "añ"]);
    await tried("a key", async () => (await tab.send("Input.dispatchKeyEvent", { type: "rawKeyDown", key: "ArrowLeft", code: "ArrowLeft", windowsVirtualKeyCode: 37 }), await tab.send("Input.dispatchKeyEvent", { type: "keyUp", key: "ArrowLeft", code: "ArrowLeft", windowsVirtualKeyCode: 37 }), await got()), ["keydown ArrowLeft i"]);
    await tried("a wheel", async () => (await mouse("mouseWheel", { button: "none", deltaX: 0, deltaY: 50 }), await until("the wheel", async () => (await tab.evaluate("got.length")) > 0, 3000).catch(() => {}), await got()), ["wheel b"]);
    await tried("a finger", async () => {
      await tab.send("Input.dispatchTouchEvent", { type: "touchStart", touchPoints: [{ x: 20, y: 20 }] });
      await tab.send("Input.dispatchTouchEvent", { type: "touchEnd", touchPoints: [] });
      return (await got()).filter((one) => one.startsWith("touch"));
    }, ["touchstart b", "touchend b"], ["webkit"]);
    await tried("a size", async () => (await tab.send("Emulation.setDeviceMetricsOverride", { width: 640, height: 400, deviceScaleFactor: 1, mobile: false }), await tab.evaluate("[innerWidth, innerHeight]")), [640, 400]);
    await tried("  and its own again", async () => (await tab.send("Emulation.clearDeviceMetricsOverride"), await until("its own size", () => tab.evaluate("innerWidth !== 640"), 5000).catch(() => false)), true, ["webkit"]);
    told.length = 0;
    await tab.evaluate("new Promise((go) => { const b = document.querySelector('#b'), to = document.body.appendChild(document.createElement('div')); let n = 0; const all = new ResizeObserver(() => { to.style.width = `${++n}px`; b.style.width = `${100 + n}px`; if (n > 3) { all.disconnect(); requestAnimationFrame(() => setTimeout(go)); } }); all.observe(b); all.observe(to); })");
    await got();
    same("a size that changes while it is told is nobody's error", told, []);
    await tried("a cookie is seen, and all are gone when they are cleared", async () => {
      await tab.evaluate("document.cookie = 'kept=1; max-age=600'");
      const { cookies } = await tab.send("Network.getCookies");
      await tab.send("Network.clearBrowserCookies");
      return [cookies.map((one) => one.name), (await tab.send("Network.getCookies")).cookies.length, await tab.evaluate("document.cookie")];
    }, [["kept"], 0, ""]);
    await tried("a script before the page's own, until it is taken away", async () => {
      const { identifier } = await tab.send("Page.addScriptToEvaluateOnNewDocument", { source: "window.before = 'something'" }), seen = [];
      for (const over of [false, true]) {
        if (over) await tab.send("Page.removeScriptToEvaluateOnNewDocument", { identifier });
        await open(tab);
        seen.push(await tab.evaluate("first"));
      }
      return seen;
    }, ["something", "nothing"], ["webkit"]);
    const wrong = await tab.send("Runtime.evaluate", { expression: "nobody.there" });
    same("an error is one", /ReferenceError: .*nobody/.test(wrong.exceptionDetails?.exception?.description), true);
    same("several statements come to the last", await tab.evaluate("{ const a = 2; a + 1; }"), 3);
  });
  // The words of a 404 are HTML too, whoever asked: only where somebody goes there it is a document.
  await use(true, async (tab) => {
    const answers = [];
    tab.on("Network.responseReceived", ({ type, response }) => answers.push([new URL(response.url).search, type === "Document", response.status].join(" ")));
    await tab.send("Network.enable");
    await open(tab);
    const answered = (what) => until(`the answer to ${what}`, () => answers.find((one) => one.startsWith(`?${what} `)), 10000);
    await tab.evaluate("new Image().src = 'gone.html?image'; fetch('gone.html?asked', { headers: { accept: 'text/html' } }), 0");
    same("a picture that isn't there is no document", await answered("image"), "?image false 404");
    same("  nor is what a script asks for as HTML", await answered("asked"), "?asked false 404");
    await tab.send("Page.navigate", { url: `${tab.origin}/gone.html?went` });
    same("  and a page that isn't there is one", await answered("went"), "?went true 404");
  });
  // What is left out counts as nothing wrong: so it may be only what is known, and never a browser that is gone or a page that doesn't get ready.
  await use(true, async (tab) => {
    const at = async (name) => {
      await tab.send("Page.navigate", { url: `${tab.origin}/index.html?${name}` });
      await until("the page", () => tab.evaluate(`document.title === "${name}"`), 10000);
    };
    await at("unended");
    same("a page that still comes: a press is left out where the driver waits for its end", await pressed(tab), path === "webkit" ? "left out" : "pressed");
    await at("unready");
    same("one that has all come and doesn't get ready is no such case", await pressed(tab), path === "webkit" ? "an error" : "pressed");
    if (tab.child) {
      tab.child.kill("SIGKILL");
      await new Promise((gone) => tab.child.once("exit", gone));
      same("a browser that is gone is an error", await pressed(tab), "an error");
    }
  }).catch((error) => same("it ends well though its browser has gone", error.message, ""));
  await use(true, async (tab) => {
    await open(tab);
    await tab.evaluate("addEventListener('pagehide', (e) => { sessionStorage.kept = e.persisted; }), 0");
    await tab.send("Page.navigate", { url: `${tab.origin}/index.html?next` });
    await until("the next page", () => tab.evaluate("location.search === '?next' && sessionStorage.kept !== undefined"), 10000);
    same("a page that is left is gone, where the test wants it", await tab.evaluate("sessionStorage.kept"), "false");
  }, false);
  await use(false, async (tab) => {
    await open(tab);
    same("without scripts the page's own don't run, and it can be asked all the same", await tab.evaluate("document.title"), "no script ran");
    // (Without scripts WebKit's driver sometimes never answers what it is asked while one address goes and another comes: it was met after 1 to 33 pages.)
    const documents = [];
    tab.on("Network.responseReceived", ({ type, response }) => type === "Document" && documents.push(response.status));
    await tab.send("Network.enable");
    let pages = 0;
    for (; pages < 90; pages++) {
      await tab.send("Page.navigate", { url: `${tab.origin}/index.html?${pages % 3}` });
      await until("the page", () => tab.evaluate(`location.search === "?${pages % 3}" && document.readyState === "complete"`), 10000);
    }
    same("ninety pages one after the other, each told of once", documents, Array(pages).fill(200));
  });
} finally {
  rmSync(folder, { recursive: true, force: true });
}
process.exit(red === 0 ? 0 : 1);
