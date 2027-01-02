// web: WebKitGTK, by the driver that its makers bring with it (WebKitWebDriver, Ubuntu's package webkit2gtk-driver; https://w3c.github.io/webdriver/). For other-browsers.mjs.
// It is WebKit and not Safari: Apple's own parts, the system's keyboard, its fingers and its graphics card aren't in it. It needs a screen: xvfb-run where there is none.
//
// This protocol tells nothing by itself. So what goes over the net passes through a proxy here, and the page is looked at: whether another one is there, and what it said since.
// The listening stands before each script that comes as a file, and is there from the first look on: what a script in the page's own text says before that is missed.

import { execFileSync, spawn } from "node:child_process";
import { existsSync, readFileSync, writeFileSync } from "node:fs";
import { createServer, request as ask } from "node:http";
import { createServer as createSecure } from "node:https";
import { join } from "node:path";
import { Cannot } from "./other-browsers.mjs";

const PLACES = ["x86_64-linux-gnu", "aarch64-linux-gnu"].flatMap((at) => ["4.1", "4.0"].map((v) => `/usr/lib/${at}/webkit2gtk-${v}/MiniBrowser`)).concat("/usr/libexec/webkit2gtk-4.1/MiniBrowser");

/** The code as the body of a function that gives what the code comes to: WebDriver runs bodies, and a page's policy may forbid `eval`. */
export function bodyOf(code) {
  const Body = Object.getPrototypeOf(async () => {}).constructor;
  const reads = (body) => { try { new Body(body); return true; } catch { return false; } };
  const whole = code.trim().replace(/;+$/, "");
  if (reads(`return (${whole}\n)`)) return `return (${whole}\n)`;
  // Several statements, perhaps in a block: the last one is what it comes to, if that is a value.
  const inner = /^\{[\s\S]*\}$/.test(whole) && reads(whole.slice(1, -1)) ? whole.slice(1, -1).trim().replace(/;+$/, "") : whole;
  for (let at = inner.length; at > 0; at = Math.max(inner.lastIndexOf(";", at - 1), inner.lastIndexOf("\n", at - 1), inner.lastIndexOf("}", at - 1))) {
    const [before, last] = [inner.slice(0, at + 1), inner.slice(at + 1)];
    if (last.trim() !== "" && reads(before) && reads(`return (${last}\n)`)) return `${before}\nreturn (${last}\n)`;
  }
  return inner;
}

/** Runs in the page before all else that is run there: from the first time on it keeps what the page says and throws. */
const LISTENS = `if (globalThis.document && !globalThis.velvetSaid) {
    Object.defineProperty(globalThis, "velvetSaid", { value: [] });
    for (const type of ["log", "info", "debug", "warn", "error"]) {
      const own = console[type];
      console[type] = (...all) => { velvetSaid.push({ type: type === "warn" ? "warning" : type, args: all.map((one) => (typeof one === "object" && one !== null ? String(one) : one)) }); own.apply(console, all); };
    }
    /* (That a size changed once more while it was told is a notice of the browser's, and nobody threw it. Chromium's protocol has none either.) */
    addEventListener("error", (e) => { if (e.message && !e.message.startsWith("ResizeObserver loop")) velvetSaid.push({ threw: String(e.error ?? e.message) }); });
    addEventListener("unhandledrejection", (e) => velvetSaid.push({ threw: String(e.reason) }));
  }`;

/** A certificate that nobody has signed, for this run. */
function paper(folder) {
  const [key, cert] = ["key.pem", "cert.pem"].map((name) => join(folder, name));
  execFileSync("openssl", ["req", "-x509", "-newkey", "ec", "-pkeyopt", "ec_paramgen_curve:prime256v1", "-nodes", "-days", "2", "-subj", "/CN=localhost", "-addext", "subjectAltName=DNS:localhost", "-keyout", key, "-out", cert], { stdio: "ignore" });
  return { key: readFileSync(key), cert: readFileSync(cert) };
}

/**
 * Passes on all that the browser asks for, and tells of it. What it asks for by https goes on as http, so that a page is served safely by a server that isn't: WebKit
 * keeps no `Secure` cookie of http://localhost, as the other two do.
 */
async function proxy(tell, folder) {
  const coming = new Set(); // pages that a server hasn't ended yet
  const pass = (request, response) => {
    const safe = request.socket.encrypted === true;
    if (safe) request.url = `http://${request.headers.host}${request.url}`;
    const seen = safe ? request.url.replace("http:", "https:") : request.url;
    tell("asked", { method: request.method, url: seen });
    const { "accept-encoding": _, ...headers } = request.headers; // (what is written before a script is no gzip)
    const on = ask(request.url, { method: request.method, headers }, (answer) => {
      const mimeType = (answer.headers["content-type"] ?? "").split(";")[0];
      // (What it is for says the browser. Where it says nothing, what it asks for, as it does for a page.)
      const of = request.headers["sec-fetch-dest"];
      const type = of === "document" || (of === undefined && mimeType === "text/html" && /text\/html/.test(request.headers.accept)) ? "Document" : mimeType === "text/css" ? "Stylesheet" : of === "script" || mimeType.endsWith("javascript") ? "Script" : "Other";
      tell("answered", { type, response: { status: answer.statusCode, mimeType, url: seen } });
      if (type === "Script" && answer.statusCode === 200) {
        delete answer.headers["content-length"];
        response.writeHead(200, answer.headers);
        response.write(`${LISTENS.replace(/\s+/g, " ")};`);
      } else {
        response.writeHead(answer.statusCode, answer.rawHeaders);
        response.flushHeaders();
      }
      if (type === "Document") {
        coming.add(answer);
        for (const over of ["end", "close"]) answer.on(over, () => coming.delete(answer));
      }
      answer.pipe(response);
      answer.on("close", () => answer.complete || response.destroy()); // (a server that breaks off in the middle)
    });
    on.on("error", () => response.destroy());
    response.on("close", () => on.destroy());
    request.pipe(on);
  };
  const server = createServer(pass);
  let inside = null;
  server.on("connect", (_, socket) => {
    inside ??= createSecure(paper(folder), pass);
    socket.write("HTTP/1.1 200 OK\r\n\r\n");
    socket.on("error", () => {});
    inside.emit("connection", socket);
  });
  await new Promise((done) => server.listen(0, "127.0.0.1", done));
  return Object.assign(server, { coming });
}

/**
 * From one page to another. `look`: which page is there and how far it is, or null where nobody answers; `leave(old)` only sends off. So the old page has to be known before that:
 * it is still there for a while, and would be taken for the new one.
 */
export async function arrive(where, look, leave, limit, until) {
  const from = await until("the page that is to be left", look, limit);
  await leave(from);
  await until(`WebKit to be at ${where}`, async () => { const at = await look(); return at && at[0] !== from[0]; }, limit);
}

/** Whether a process was started for this browser's folder: that name is in its surroundings, is made for one run, and no other process has it. Not known is no. */
function isOf(pid, profile) {
  try { return readFileSync(`/proc/${pid}/environ`, "utf8").split("\0").includes(`XDG_DATA_HOME=${profile}`); } catch { return false; }
}

/** Ends the browser whose number is in `file`. By then the number can be another process's, or nobody's: only one that is known to be this browser is ended. */
export function endStarted(file, profile, kill = process.kill) {
  const said = existsSync(file) ? readFileSync(file, "utf8").trim() : "";
  const pid = /^[0-9]{1,9}$/.test(said) ? Number(said) : 0;
  if (pid > 1 && isOf(pid, profile)) try { kill(pid, "SIGKILL"); } catch { /* it has just ended by itself */ }
}

export async function webkit(profile, limit, until, { scripts, keeps }) {
  const binary = process.env.WEBKIT || PLACES.find(existsSync);
  if (!binary) throw new Error("web-test: no WebKitGTK was found: apt-get install webkit2gtk-driver");
  // (The driver starts the browser, and leaves it when it dies itself. So the browser writes its number down. First of all: if this can't be written, nothing runs yet.)
  const started = join(profile, "browser.pid"), starts = join(profile, "browser.sh");
  writeFileSync(starts, `#!/bin/sh\necho $$ > "${started}"\nexec "${binary}" "$@"\n`, { mode: 0o755 });
  const driver = { tell: () => {} }, between = await proxy((...all) => driver.tell(...all), profile);
  const env = { ...process.env, XDG_DATA_HOME: profile, XDG_CACHE_HOME: profile, XDG_CONFIG_HOME: profile, GSETTINGS_BACKEND: "memory", no_proxy: "", NO_PROXY: "" };
  let port = 0, failed = null;
  {
    const free = createServer();
    await new Promise((done) => free.listen(0, "127.0.0.1", done));
    ({ port } = free.address());
    await new Promise((done) => free.close(done));
  }
  const child = spawn("WebKitWebDriver", [`--port=${port}`], { stdio: "ignore", env });
  child.on("error", (error) => { failed = error; });
  const call = async (method, path, body, most = limit) => {
    const answer = await fetch(`http://127.0.0.1:${port}${path}`, { method, body: body && JSON.stringify(body), signal: AbortSignal.timeout(most) }).then((r) => r.json());
    if (answer.value?.error) throw new Error(`web-test: WebKit: ${path.split("/").slice(3).join("/")}: ${answer.value.message || answer.value.error}`);
    return answer.value;
  };
  const end = () => {
    between.close();
    between.closeAllConnections();
    endStarted(started, profile);
  };
  let session, over = false;
  try {
    await until("WebKit's driver", async () => { if (failed) throw failed; return (await call("GET", "/status")).ready; }, 30000);
    const args = ["--automation", `--proxy=http://127.0.0.1:${between.address().port}`, ...(scripts ? [] : ["--enable-javascript=FALSE"]), ...(keeps ? [] : ["--enable-page-cache=FALSE"])];
    session = `/session/${(await call("POST", "/session", { capabilities: { alwaysMatch: { acceptInsecureCerts: true, pageLoadStrategy: "none", timeouts: { script: limit }, "webkitgtk:browserOptions": { binary: starts, args } } } })).sessionId}`;
  } catch (error) { child.kill(); end(); throw failed ?? error; }

  const hear = (answer) => { for (const one of answer?.said ?? []) "threw" in one ? driver.tell("threw", one.threw) : driver.tell("said", one); };
  const run = async (code) => {
    const answer = await call("POST", `${session}/execute/async`, { args: [], script: `const over = arguments[arguments.length - 1]; ${LISTENS}
      const said = () => velvetSaid.splice(0);
      (async () => { ${bodyOf(code)} })().then((value) => over({ value, said: said() }), (error) => over({ thrown: \`\${error}\`, said: said() }));` });
    hear(answer);
    return answer;
  };
  /** Which page is there, and whether all of it came. */
  const state = async (most) => {
    const answer = await call("POST", `${session}/execute/sync`, { args: [], script: `${LISTENS} return { at: [performance.timeOrigin, document.readyState], said: velvetSaid.splice(0) };` }, most);
    hear(answer);
    return answer.at;
  };
  /** The same while it may be changing: null then. (Asked in the moment in which one page goes and the next comes, its driver never answers: so it is asked again soon.) */
  const look = () => state(1000).catch(() => null);
  let [told, looking] = [null, false];
  const watch = async () => {
    looking = true;
    while (!over) {
      const at = await look();
      if (at && at[1] === "complete" && at[0] !== told) {
        told = at[0];
        driver.tell("load");
      }
      await new Promise((go) => setTimeout(go, 20));
    }
  };
  const go = (url) => arrive(url ?? "the same page anew", look, ([old]) => {
    told ??= old; // (the empty page that it began with is no news)
    if (!looking) void watch();
    return call("POST", url === null ? `${session}/refresh` : `${session}/url`, url === null ? {} : { url });
  }, limit, until);
  return Object.assign(driver, {
    child,
    async evaluate(code) {
      const { value, thrown } = await run(code);
      return thrown === undefined ? { value } : { error: thrown };
    },
    navigate: go,
    letGo: () => call("DELETE", `${session}/actions`),
    async actions(actions) {
      // (Its driver would make a mouse's click of it, and a test of fingers would say nothing.)
      if (actions.some((one) => one.parameters?.pointerType === "touch")) throw new Cannot("WebKitGTK's driver has no fingers");
      // (It holds every press back until the page has ended, which one that a server still writes doesn't.)
      if (!(await until("the page's end", async () => (await look())?.[1] === "complete", 3000).catch(() => false))) {
        // (A driver that is gone is an error here, and so is a page that doesn't get ready though all of it came: only what is known is left out.)
        const [, now] = await state();
        if (now !== "complete" && between.coming.size > 0) throw new Cannot("WebKitGTK's driver presses nothing while a page still comes");
        if (now !== "complete") throw new Error(`web-test: WebKit: the page has all come and is "${now}" after 3 seconds`);
      }
      return call("POST", `${session}/actions`, { actions });
    },
    /** (The window has a bar besides the page.) */
    async size(width, height, scale) {
      if (scale !== 1) throw new Cannot("WebKitGTK has no other density of its pixels");
      const rect = await call("GET", `${session}/window/rect`), [w, h] = (await run("[innerWidth, innerHeight]")).value;
      await call("POST", `${session}/window/rect`, { width: rect.width + width - w, height: rect.height + height - h });
      await until("WebKit's window to have its size", async () => `${(await run("[innerWidth, innerHeight]")).value}` === `${[width, height]}`, 5000)
        .catch(async () => { throw new Cannot(`WebKitGTK's window gets to ${(await run("[innerWidth, innerHeight]")).value}, and not to ${[width, height]}`); });
    },
    cookies: () => call("GET", `${session}/cookie`),
    /** (Those of the page that is open: there are no others in a browser that a test has begun.) */
    noCookies: () => call("DELETE", `${session}/cookie`),
    picture: () => call("GET", `${session}/screenshot`),
    scripts(on) {
      if (on !== scripts) throw new Cannot("WebKit is told whether it runs scripts when it starts: withBrowser(…, { scripts: false })");
    },
    async close() {
      over = true;
      await call("DELETE", session).catch(() => {});
      child.kill();
    },
    /** What is ours and not the browser's, however that ended. */
    free() {
      over = true;
      end();
    },
  });
}
