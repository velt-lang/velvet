// web: Chromium without a window, driven through its debugging WebSocket: what the runner of the packages' tests (test.mjs) and that of
// whole apps (app-test.mjs) share.

import { execFileSync, spawn } from "node:child_process";
import { existsSync, mkdtempSync, readFileSync, rmSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { firefox } from "./firefox.mjs";
import { asChromium, Cannot } from "./other-browsers.mjs";
import { serve } from "./serve.mjs";
import { webkit } from "./webkit.mjs";

const STARTUP = 30000;
let spawnError;

/** Asks until the answer is something, or throws after so many milliseconds. */
export async function until(what, ask, milliseconds) {
  const end = Date.now() + milliseconds;
  for (;;) {
    if (spawnError) throw new Error(`web-test: browser: ${spawnError.message}`);
    const remaining = end - Date.now();
    if (remaining <= 0) throw new Error(`web-test: deadline waiting for ${what}`);
    let timer;
    let value;
    try {
      value = await Promise.race([
        Promise.resolve().then(ask).catch(() => null),
        new Promise((_, reject) => { timer = setTimeout(() => reject(new Error(`web-test: deadline waiting for ${what}`)), remaining); }),
      ]);
    } finally { clearTimeout(timer); }
    if (value) return value;
    await new Promise((resolve) => setTimeout(resolve, 100));
  }
}

/** What a page is told that its user wants: light colours, and motion. */
export const CALM = [{ name: "prefers-color-scheme", value: "light" }, { name: "prefers-reduced-motion", value: "no-preference" }];

export { Cannot };

/** The other engines that a test may run in, by the word that $BROWSER has for them. */
const OTHERS = { firefox, webkit };

/** The same in one of them. (`flags` are Chromium's.) */
async function withOther(folder, { name, odd, below, limit, scripts, keeps }, use) {
  const server = await serve(folder, 0, (missing) => console.error(`web-test: 404 ${missing}`), odd, below, process.env.VELVET_WEB_THREADS === "1");
  const profile = mkdtempSync(join(tmpdir(), "velvet-web-profile-"));
  let driver, tab;
  try {
    driver = await OTHERS[name](profile, limit, until, { scripts, keeps });
    tab = asChromium(driver, name, CALM);
    const { send, evaluate, on } = tab;
    await use({ origin: `http://127.0.0.1:${server.address().port}`, send, evaluate, on, child: driver.child });
  } finally {
    if (driver) await end(driver.child, tab?.leave);
    driver?.free();
    server.close();
    server.closeAllConnections();
    await removed(profile);
  }
}

/**
 * Serves `folder` (`odd`, `below`: serve.mjs) and starts a browser (`path`, else the one that is found) for `use(tab)`, and ends both after it. VELVET_WEB_THREADS=1: with the headers for threads. `tab`: `origin`;
 * `path` may be the word "firefox" or "webkit" too (other-browsers.mjs); `scripts: false`: the pages' own scripts don't run; `keeps: false`: a page that is left is gone, and not kept for Back.
 * `send(method, params)`, a call of the protocol, which throws when there is no answer within `limit` ms; `evaluate(code)`, a value of the page's; `on(method, fn)`, an event of the protocol.
 */
export async function withBrowser(folder, { path, flags = [], odd, below, limit = 60000, scripts = true, keeps = true }, use) {
  if (Object.hasOwn(OTHERS, path ?? "")) return withOther(folder, { name: path, odd, below, limit, scripts, keeps }, use);
  const server = await serve(folder, 0, (missing) => console.error(`web-test: 404 ${missing}`), odd, below, process.env.VELVET_WEB_THREADS === "1");
  const profile = mkdtempSync(join(tmpdir(), "velvet-web-profile-"));
  // (A stand-in for a browser is a script, which Windows doesn't start by its name.)
  const [program, ...first] = path?.endsWith(".mjs") ? [process.execPath, path] : [path || findBrowser()];
  const child = spawn(program, [...first, "--headless", "--remote-debugging-port=0", `--user-data-dir=${profile}`, ...flags, ...(keeps ? [] : ["--disable-features=BackForwardCache"]),
    "--no-first-run", "--no-default-browser-check", "--mute-audio", "about:blank"], { stdio: "ignore" });
  child.on("error", (error) => { spawnError = error; });
  let socket, leave;
  try {
    const debugging = await until("Chrome debugging port", () => {
      const file = join(profile, "DevToolsActivePort");
      if (!existsSync(file)) return null;
      const [portText] = readFileSync(file, "utf8").trim().split(/\r?\n/);
      const value = Number(portText);
      return Number.isInteger(value) && value > 0 ? value : null;
    }, STARTUP);
    const page = await until("browser page", async () => {
      const pages = await fetch(`http://127.0.0.1:${debugging}/json/list`).then((r) => r.json());
      return pages.find((item) => item.type === "page");
    }, STARTUP);
    socket = new WebSocket(page.webSocketDebuggerUrl);
    const [pending, heard] = [new Map(), new Map()];
    let next = 0;
    socket.onmessage = ({ data }) => {
      const message = JSON.parse(data);
      heard.get(message.method)?.(message.params);
      pending.get(message.id)?.(message);
      pending.delete(message.id);
    };
    // One that has gone answers nothing any more: whoever waits for it is told, and no deadline holds this program up. (It also goes without an answer when it is asked to.)
    const gone = "the browser has gone";
    socket.onclose = () => {
      for (const tell of pending.values()) tell(gone);
      pending.clear();
    };
    let opened = false;
    socket.onopen = () => { opened = true; };
    await until("the browser's WebSocket", () => opened, STARTUP);
    const send = (method, params = {}) => new Promise((resolve, reject) => {
      if (socket.readyState !== WebSocket.OPEN) return void reject(new Error(`web-test: ${gone}: ${method}`));
      const id = ++next;
      const late = setTimeout(() => {
        pending.delete(id);
        reject(new Error(`web-test: deadline waiting for the browser's answer to ${method}`));
      }, limit);
      pending.set(id, (message) => {
        clearTimeout(late);
        if (message === gone) reject(new Error(`web-test: ${gone}: ${method}`));
        else if (message.error) reject(new Error(JSON.stringify(message.error)));
        else resolve(message.result);
      });
      socket.send(JSON.stringify({ id, method, params }));
    });
    leave = () => send("Browser.close").catch(() => {});
    const evaluate = async (expression) => (await send("Runtime.evaluate", { expression, returnByValue: true, awaitPromise: true })).result?.value;
    // The same on every machine, whatever its user wants. (A test may set others.)
    await send("Emulation.setEmulatedMedia", { features: CALM });
    if (!scripts) await send("Emulation.setScriptExecutionDisabled", { value: true });
    await use({ origin: `http://127.0.0.1:${server.address().port}`, send, evaluate, on: (method, fn) => heard.set(method, fn) });
  } finally {
    // Asked to go it ends its other processes first, and nothing writes into its folder any more; a browser that is killed leaves them to end by themselves.
    await end(child, leave);
    socket?.close();
    server.close();
    server.closeAllConnections(); // or this would go on for as long as somebody holds one
    await removed(profile);
  }
}

/** Takes the browser's folder away: again while something of a killed browser still writes there. (`rmSync`'s own `maxRetries` doesn't see that.) */
async function removed(profile) {
  let why = "";
  const gone = () => {
    try { rmSync(profile, { recursive: true, force: true }); } catch (error) { why = error.message; }
    return !existsSync(profile);
  };
  try { await until("the browser's folder to go", gone, 10000); } catch { console.error(`web-test: could not remove Chrome profile: ${why}`); }
}

/** Ends the browser that was started here, by asking it (`leave`) when it answers, and waits until it is gone, as its folder is in use until then. */
async function end(child, leave) {
  if (!(child.pid > 1) || child.exitCode !== null) return;
  const gone = new Promise((resolve) => child.once("exit", () => resolve(true)));
  const within = (ms) => new Promise((resolve) => { const late = setTimeout(() => resolve(false), ms); gone.then(() => { clearTimeout(late); resolve(true); }); });
  if (leave !== undefined) {
    void leave();
    if (await within(5000)) return;
  }
  if (process.platform === "win32") {
    try { execFileSync("taskkill", ["/PID", String(child.pid), "/T", "/F"], { stdio: "ignore" }); } catch {}
    return;
  }
  child.kill();
  if (await within(5000)) return;
  child.kill("SIGKILL"); // (Firefox that waits for a page doesn't hear the first one)
  await within(5000);
}

function findBrowser() {
  const { PROGRAMFILES, "PROGRAMFILES(X86)": older, LOCALAPPDATA } = process.env;
  const usual = process.platform === "win32"
    ? [PROGRAMFILES, older, LOCALAPPDATA].filter(Boolean).flatMap((at) => [join(at, "Google/Chrome/Application/chrome.exe"), join(at, "Microsoft/Edge/Application/msedge.exe")])
    : ["/Applications/Google Chrome.app/Contents/MacOS/Google Chrome", "/Applications/Chromium.app/Contents/MacOS/Chromium"];
  for (const path of usual) if (existsSync(path)) return path;
  for (const name of ["chromium", "chromium-browser", "google-chrome", "chrome"]) {
    try { execFileSync("sh", ["-c", `command -v ${name}`], { stdio: "ignore" }); return name; } catch {}
  }
  throw new Error("web-test: no Chrome was found: set BROWSER to one");
}
