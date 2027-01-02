// web: Firefox without a window, by WebDriver BiDi (https://w3c.github.io/webdriver-bidi/), which it speaks itself. For other-browsers.mjs.
// $FIREFOX: where it is, when `firefox` isn't it. $FIREFOX_SAYS: a file for what it says itself.
// $FIREFOX_WANTS: more of its settings, as JSON ({"dom.webgpu.enabled": true}: WebGPU on Linux, where it isn't finished and nobody has it by default). (Ubuntu's package `firefox` only fetches another: Mozilla's own is at https://www.mozilla.org/firefox/.)

import { spawn } from "node:child_process";
import { appendFileSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { Cannot } from "./other-browsers.mjs";
import { openSocket } from "./socket.mjs";

/** It asks nobody in the net for anything, its user wants light colours and motion, and a page may write its history as often as it likes. */
const WANTS = { "browser.shell.checkDefaultBrowser": false, "datareporting.policy.dataSubmissionEnabled": false, "toolkit.telemetry.reportingpolicy.firstRun": false, "app.update.disabledForTesting": true,
  "network.captive-portal-service.enabled": false, "network.connectivity-service.enabled": false, "browser.safebrowsing.malware.enabled": false, "browser.safebrowsing.phishing.enabled": false,
  "extensions.systemAddon.update.enabled": false, "extensions.update.enabled": false, "services.settings.server": "data:,", "browser.newtabpage.enabled": false, "browser.startup.homepage": "about:blank",
  "ui.systemUsesDarkTheme": 0, "ui.prefersReducedMotion": 0, "dom.w3c_touch_events.enabled": 1, "dom.navigation.navigationRateLimit.count": 0, "media.volume_scale": "0.0" };

/** What BiDi says of a value, as the value. */
function valueOf(one) {
  switch (one?.type) {
    case "undefined": return undefined;
    case "null": return null;
    case "number": return typeof one.value === "string" ? Number(one.value) : one.value;
    case "array": return (one.value ?? []).map(valueOf);
    case "object": return Object.fromEntries((one.value ?? []).map(([key, value]) => [key, valueOf(value)]));
    case "error": return "an error";
    default: return one?.value;
  }
}

/** Starts it with its own folder `profile`; `limit`: ms for each answer. */
export async function firefox(profile, limit, until, { scripts, keeps }) {
  writeFileSync(join(profile, "user.js"), Object.entries({ ...WANTS, "javascript.enabled": scripts, ...(keeps ? {} : { "browser.sessionhistory.max_total_viewers": 0 }), ...JSON.parse(process.env.FIREFOX_WANTS || "{}") }).map(([name, value]) => `user_pref(${JSON.stringify(name)}, ${JSON.stringify(value)});\n`).join(""));
  const child = spawn(process.env.FIREFOX || "firefox", ["--headless", "--no-remote", "--remote-debugging-port=0", "--profile", profile, "about:blank"], { stdio: ["ignore", "ignore", "pipe"] });
  let failed = null, heard = "", address = null;
  child.on("error", (error) => { failed = error; });
  child.stderr.on("data", (some) => {
    if (process.env.FIREFOX_SAYS) appendFileSync(process.env.FIREFOX_SAYS, some);
    if (address === null) address = /WebDriver BiDi listening on (ws:\S+)/.exec(heard += some)?.[1] ?? null;
  });
  const pending = new Map(), driver = { child, tell: () => {} };
  let next = 0, socket, context;
  try {
    await until("Firefox's port", () => { if (failed) throw failed; return address; }, 60000);
    socket = await openSocket(`${address}/session`, (text) => take(JSON.parse(text)), () => { for (const answer of pending.values()) answer(null); });
  } catch (error) { child.kill(); throw failed ?? error; }
  const ask = (method, params = {}) => new Promise((resolve, reject) => {
    if (!socket.open) return void reject(new Error(`web-test: Firefox has gone: ${method}`));
    const id = ++next, late = setTimeout(() => { pending.delete(id); reject(new Error(`web-test: deadline waiting for Firefox's answer to ${method}`)); }, limit);
    pending.set(id, (answer) => {
      clearTimeout(late);
      if (answer?.type === "success") resolve(answer.result);
      else reject(new Error(`web-test: Firefox: ${method}: ${answer?.message ?? "it has gone"}`));
    });
    socket.send(JSON.stringify({ id, method, params }));
  });
  const KINDS = { document: "Document", style: "Stylesheet", script: "Script" };
  const events = {
    "browsingContext.load": (e) => e.context === context && driver.tell("load"),
    "browsingContext.navigationCommitted": (e) => e.context === context && committed(),
    "log.entryAdded": (e) => (e.type === "javascript" ? driver.tell("threw", e.text) : driver.tell("said", { type: e.method === "warn" ? "warning" : e.method, args: e.args.map((one) => (one.type === "error" ? e.text : valueOf(one))) })),
    "network.beforeRequestSent": (e) => driver.tell("asked", { method: e.request.method, url: e.request.url }),
    "network.responseCompleted": ({ request, response }) => driver.tell("answered", { type: KINDS[request.destination || (request.initiatorType ?? "document")] ?? "Other",
      response: { status: response.status, mimeType: response.mimeType.split(";")[0], url: response.url } }),
  };
  let committed = () => {};
  const take = (message) => {
    if (message.type === "event") return void events[message.method]?.(message.params);
    pending.get(message.id)?.(message);
    pending.delete(message.id);
  };
  const begin = async () => {
    await ask("session.new", { capabilities: {} });
    await ask("session.subscribe", { events: Object.keys(events) });
    // (The one it began with never gets the focus, and no `focus` or `blur` is told in it.)
    ({ context } = await ask("browsingContext.create", { type: "window" }));
  };
  try { await begin(); } catch (error) {
    socket.close();
    child.kill();
    throw error;
  }
  return Object.assign(driver, {
    async evaluate(expression, userActivation = false) {
      const { type, result, exceptionDetails } = await ask("script.evaluate", { expression, target: { context }, awaitPromise: true, userActivation });
      return type === "success" ? { value: valueOf(result) } : { error: exceptionDetails.text };
    },
    /** As in Chromium it is over when the new page is there, and not when all of it came. */
    async navigate(url) {
      const there = new Promise((resolve) => { committed = resolve; });
      if (url === null) await ask("browsingContext.reload", { context, wait: "none" });
      else await ask("browsingContext.navigate", { context, url, wait: "none" });
      let late;
      await Promise.race([there, new Promise((_, reject) => { late = setTimeout(() => reject(new Error(`web-test: deadline waiting for Firefox to be at ${url}`)), limit); })]).finally(() => clearTimeout(late));
    },
    /** Runs in each page before its own scripts, until `notBefore`. (On its way to another site Firefox passes an empty page, which isn't one.) */
    before: async (source) => (await ask("script.addPreloadScript", { functionDeclaration: `() => { if (document.URL === "about:blank") return; ${source} }`, contexts: [context] })).script,
    notBefore: (script) => ask("script.removePreloadScript", { script }),
    letGo: () => ask("input.releaseActions", { context }),
    actions: (actions) => ask("input.performActions", { context, actions }),
    size: (width, height, devicePixelRatio) => ask("browsingContext.setViewport", { context, viewport: { width, height }, devicePixelRatio }),
    /** As it was before `size`. */
    ownSize: () => ask("browsingContext.setViewport", { context, viewport: null, devicePixelRatio: null }),
    async cookies() {
      const SITE = { strict: "Strict", lax: "Lax", none: "None" };
      return (await ask("storage.getCookies")).cookies.map((one) => ({ name: one.name, httpOnly: one.httpOnly, secure: one.secure, sameSite: SITE[one.sameSite] }));
    },
    noCookies: () => ask("storage.deleteCookies"),
    picture: async () => (await ask("browsingContext.captureScreenshot", { context })).data,
    scripts(on) {
      if (on !== scripts) throw new Cannot("Firefox is told whether it runs scripts when it starts: withBrowser(…, { scripts: false })");
    },
    close: () => ask("browser.close").catch(() => {}),
    free: () => socket.close(),
  });
}
