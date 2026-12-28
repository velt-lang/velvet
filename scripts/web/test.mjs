// web: runs one built Velt module in Chromium through its debugging WebSocket.

import { existsSync, mkdtempSync, readFileSync, rmSync } from "node:fs";
import { createServer } from "node:http";
import { execFileSync, spawn } from "node:child_process";
import { join } from "node:path";
import { tmpdir } from "node:os";
import net from "node:net";

const [root, chosenBrowser, limitText = "60"] = process.argv.slice(2);
const limit = Number(limitText) * 1000;
const browser = chosenBrowser || findBrowser();
const profile = mkdtempSync(join(tmpdir(), "velvet-web-profile-"));
const port = await freePort();
const server = createServer((request, response) => {
  const name = request.url === "/" ? "index.html" : request.url.slice(1);
  const file = join(root, name);
  if (!file.startsWith(`${root}${process.platform === "win32" ? "\\" : "/"}`)) return response.writeHead(404).end();
  try {
    const body = readFileSync(file);
    const type = name.endsWith(".wasm") ? "application/wasm" : name.endsWith(".mjs") ? "text/javascript" : "text/html";
    response.writeHead(200, { "content-type": type });
    response.end(body);
  } catch { response.writeHead(404).end("not found"); }
});
server.listen(port, "127.0.0.1");
const child = spawn(browser, ["--headless", "--remote-debugging-port=0", `--user-data-dir=${profile}`,
  "--no-first-run", "--no-default-browser-check", "about:blank"], { stdio: ["ignore", "ignore", "pipe"] });
child.stderr.on("data", (data) => process.stderr.write(`chrome: ${data}`));
let socket;
let failed = false;
try {
  const debugging = await until("Chrome debugging port", () => {
    const file = join(profile, "DevToolsActivePort");
    if (!existsSync(file)) return null;
    const [portText] = readFileSync(file, "utf8").trim().split(/\r?\n/);
    const value = Number(portText);
    return Number.isInteger(value) && value > 0 ? value : null;
  }, limit);
  const page = await until("browser page", async () => {
    const pages = await fetch(`http://127.0.0.1:${debugging}/json/list`).then((r) => r.json());
    return pages.find((item) => item.type === "page");
  }, limit);
  socket = new WebSocket(page.webSocketDebuggerUrl);
  const pending = new Map();
  let next = 0;
  socket.onmessage = ({ data }) => {
    const message = JSON.parse(data);
    if (message.method === "Runtime.exceptionThrown") {
      failed = true;
      console.error(message.params.exceptionDetails.exception?.description ?? "uncaught browser exception");
    }
    pending.get(message.id)?.(message);
  };
  await new Promise((resolve, reject) => { socket.onopen = resolve; socket.onerror = reject; });
  const send = (method, params = {}) => new Promise((resolve, reject) => {
    const id = ++next;
    pending.set(id, (message) => message.error ? reject(new Error(JSON.stringify(message.error))) : resolve(message.result));
    socket.send(JSON.stringify({ id, method, params }));
  });
  const evaluate = async (expression) => (await send("Runtime.evaluate", { expression, returnByValue: true })).result?.value;
  await send("Runtime.enable");
  await send("Page.enable");
  await send("Page.navigate", { url: `http://127.0.0.1:${port}/` });
  await until("Velt program", async () => evaluate("globalThis.velvetWebTest?.done"), limit);
  const state = JSON.parse(await evaluate("JSON.stringify({ done: velvetWebTest.done, exit: velvetWebTest.exit, error: velvetWebTest.error, lines: velvetWebTest.lines })"));
  console.log(state.lines.join(""));
  if (failed || state.error || state.exit !== 0) process.exitCode = 1;
} catch (error) {
  console.error(error.stack ?? error);
  process.exitCode = 1;
} finally {
  socket?.close();
  server.close();
  if (child.pid > 1 && child.exitCode === null) {
    child.kill();
    await new Promise((resolve) => child.once("exit", resolve));
  }
  try { rmSync(profile, { recursive: true, force: true }); } catch (error) {
    console.error(`web-test: could not remove Chrome profile: ${error.message}`);
  }
}

async function until(what, ask, milliseconds) {
  const end = Date.now() + milliseconds;
  for (;;) {
    const value = await Promise.resolve().then(ask).catch(() => null);
    if (value) return value;
    if (Date.now() >= end) throw new Error(`web-test: deadline waiting for ${what}`);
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
