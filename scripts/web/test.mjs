// web: runs one built Velt module in Chromium through its debugging WebSocket.

import { existsSync, mkdtempSync, readFileSync, rmSync } from "node:fs";
import { createServer } from "node:http";
import { execFileSync, spawn } from "node:child_process";
import { join, relative, resolve } from "node:path";
import { tmpdir } from "node:os";
import net from "node:net";

const [root, chosenBrowser, limitText = "60"] = process.argv.slice(2);
const base = resolve(root);
const programLimit = Number(limitText) * 1000;
const startupLimit = 30000;
const browser = chosenBrowser || findBrowser();
const profile = mkdtempSync(join(tmpdir(), "velvet-web-profile-"));
const port = await freePort();
const server = createServer((request, response) => {
  const name = request.url === "/" ? "index.html" : request.url.slice(1);
  const file = resolve(base, name);
  if (relative(base, file).startsWith("..")) {
    console.error(`web-test: 404 ${request.url}`);
    return response.writeHead(404).end("not found");
  }
  try {
    const body = readFileSync(file);
    const type = name.endsWith(".wasm") ? "application/wasm" : name.endsWith(".mjs") ? "text/javascript" : "text/html";
    response.writeHead(200, { "content-type": type });
    response.end(body);
  } catch {
    console.error(`web-test: 404 ${request.url}`);
    response.writeHead(404).end("not found");
  }
});
server.listen(port, "127.0.0.1");
const child = spawn(browser, ["--headless", "--remote-debugging-port=0", `--user-data-dir=${profile}`,
  // (A page that is left is gone then, and not kept for Back.)
  ...(process.env.VELVET_WEB_LEAVE === "1" ? ["--disable-features=BackForwardCache"] : []), "--no-first-run", "--no-default-browser-check", "about:blank"], { stdio: "ignore" });
let spawnError;
child.on("error", (error) => { spawnError = error; });
let socket;
let failed = false;
try {
  const debugging = await until("Chrome debugging port", () => {
    const file = join(profile, "DevToolsActivePort");
    if (!existsSync(file)) return null;
    const [portText] = readFileSync(file, "utf8").trim().split(/\r?\n/);
    const value = Number(portText);
    return Number.isInteger(value) && value > 0 ? value : null;
  }, startupLimit);
  const page = await until("browser page", async () => {
    const pages = await fetch(`http://127.0.0.1:${debugging}/json/list`).then((r) => r.json());
    return pages.find((item) => item.type === "page");
  }, startupLimit);
  socket = new WebSocket(page.webSocketDebuggerUrl);
  const pending = new Map();
  let next = 0;
  socket.onmessage = ({ data }) => {
    const message = JSON.parse(data);
    if (message.method === "Runtime.exceptionThrown") {
      failed = true;
      console.error(message.params.exceptionDetails.exception?.description ?? "uncaught browser exception");
    }
    if (message.method === "Runtime.bindingCalled") act(message.params.payload);
    pending.get(message.id)?.(message);
  };
  let socketTimer;
  try {
    await Promise.race([
      new Promise((resolve, reject) => { socket.onopen = resolve; socket.onerror = reject; }),
      new Promise((_, reject) => { socketTimer = setTimeout(() => reject(new Error("web-test: deadline opening browser WebSocket")), startupLimit); }),
    ]);
  } finally { clearTimeout(socketTimer); }
  const send = (method, params = {}) => new Promise((resolve, reject) => {
    const id = ++next;
    pending.set(id, (message) => message.error ? reject(new Error(JSON.stringify(message.error))) : resolve(message.result));
    socket.send(JSON.stringify({ id, method, params }));
  });
  const evaluate = async (expression) => (await send("Runtime.evaluate", { expression, returnByValue: true })).result?.value;
  // What a test asks the browser itself for (`act` in test.velt): real input, another size, a permission. The answer goes back to it.
  const act = async (asked) => {
    const { id, method, params } = JSON.parse(asked);
    const answer = await send(method, params).then((r) => ({ id, ok: true, value: JSON.stringify(r.result?.value ?? null) }),
      (error) => ({ id, ok: false, value: `${error.message}` }));
    await evaluate(`velvetWebTest.answered(${JSON.stringify(answer)})`);
  };
  await send("Runtime.enable");
  await send("Runtime.addBinding", { name: "velvetAct" });
  await send("Page.enable");
  await send("Page.bringToFront"); // it has the keyboard, as the tab somebody looks at
  await send("Page.navigate", { url: `http://127.0.0.1:${port}/` });
  if (process.env.VELVET_WEB_LEAVE === "1") {
    // The page is left while its program runs, which says so at its end (platform-leave.test.velt).
    const said = (what) => until(what, () => evaluate(`sessionStorage.velvetSaid?.includes("${what}")`), programLimit);
    await said("READY");
    await send("Page.navigate", { url: `http://127.0.0.1:${port}/elsewhere` });
    await until("another page", () => evaluate("location.pathname === '/elsewhere'"), programLimit);
    await said("LEFT");
    console.log("the page was left, and its program was told\ntest result: 1 passed; 0 failed");
  } else {
    await until("Velt program", async () => evaluate("globalThis.velvetWebTest?.done"), programLimit).catch(async (late) => {
      // How far it came. (One that never waits gives no answer to this either.)
      const said = await until("its output", () => evaluate("velvetWebTest.lines.join('')"), 2000).catch(() => "");
      console.log(said);
      throw late;
    });
    const state = JSON.parse(await evaluate("JSON.stringify({ done: velvetWebTest.done, exit: velvetWebTest.exit, error: velvetWebTest.error, lines: velvetWebTest.lines })"));
    console.log(state.lines.join(""));
    if (process.env.VELVET_TEST_RESULT === "1" && !state.lines.some((line) => line.includes("test result:"))) {
      throw new Error("web-test: no test result");
    }
    if (failed || state.error || state.exit !== 0) process.exitCode = 1;
  }
} catch (error) {
  console.error(error.stack ?? error);
  process.exitCode = 1;
} finally {
  socket?.close();
  server.close();
  if (child.pid > 1 && child.exitCode === null) {
    if (process.platform === "win32") {
      try { execFileSync("taskkill", ["/PID", String(child.pid), "/T", "/F"], { stdio: "ignore" }); } catch {}
    } else {
      const gone = new Promise((resolve) => child.once("exit", resolve));
      child.kill();
      await Promise.race([gone, new Promise((resolve) => setTimeout(resolve, 5000))]); // its folder is in use until then
    }
  }
  try { rmSync(profile, { recursive: true, force: true, maxRetries: 5, retryDelay: 200 }); } catch (error) {
    console.error(`web-test: could not remove Chrome profile: ${error.message}`);
  }
}

async function until(what, ask, milliseconds) {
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

function findBrowser() {
  for (const name of ["chromium", "chromium-browser", "google-chrome", "chrome"]) {
    try { execFileSync("sh", ["-c", `command -v ${name}`], { stdio: "ignore" }); return name; } catch {}
  }
  throw new Error("web-test: set BROWSER to Chromium");
}

function freePort() {
  return new Promise((resolve, reject) => {
    const probe = net.createServer();
    probe.on("error", reject);
    probe.listen(0, "127.0.0.1", () => {
      const selected = probe.address().port;
      probe.close(() => resolve(selected));
    });
  });
}
