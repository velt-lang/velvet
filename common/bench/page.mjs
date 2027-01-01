// common: times a list in Chromium, the framework's (rows.tsx) and one by hand (hand.js) in turn, and prints what budgets.mjs reads:
// {"page first show 1000": [framework ms, by hand ms], …}. usage: node page.mjs <folder of the framework's half for a page> <a folder to work in>
// Script time until the page has changed, with its queued work, without painting: the median of $ROUNDS (7), each in a new page.

import { createServer } from "node:http";
import { readFileSync } from "node:fs";
import { resolve } from "node:path";
import { withBrowser } from "../../scripts/web/browser.mjs";
import { bundle } from "../page/bundle.mjs";
import { fileURLToPath } from "node:url";

const [ui, work] = process.argv.slice(2).map((p) => resolve(p));
const rounds = Number(process.env.ROUNDS ?? 7);
const folder = fileURLToPath(new URL("./", import.meta.url));
const bench = `${work}/bench.js`, hello = `${work}/hello.js`;
await bundle({ contents: 'import { start } from "velvet"; import { Rows } from "./rows.tsx"; Object.assign(window, { start, Rows });', folder, ui, outfile: bench, });
const counter = 'import { start } from "velvet"; import { App } from "../apps/counter.tsx"; start(App, document.getElementById("app"));';
const plain = await bundle({ contents: counter, folder, ui, outfile: hello });
// The same page as one that loads has it: a file that writes `useData` is given this import (transform.mjs), and the counter writes none.
const size = await bundle({ contents: `import "ui/data"; ${counter}`, folder, ui, outfile: `${work}/loads.js` });
/** The same app with a router and without; one that calls its server, and the same with the functions in it; the one that calls with its change as a form; a tag with a spread and without. */
const [routed, unrouted, called, uncalled, spread, unspread, formed] = await Promise.all(["routed", "unrouted", "called", "uncalled", "spread", "unspread", "formed"].map((app) =>
  bundle({ contents: `import { start } from "velvet"; import { App } from "./${app}.tsx"; start(App, document.getElementById("app"));`, folder, ui, outfile: `${work}/${app}.js` })));

/** Runs in the page. */
async function round(who, n) {
  const out = {}, items = (count, from) => Array.from({ length: count }, (_, i) => ({ id: from + i, title: `Item ${from + i}`, likes: i % 7 }));
  const settle = () => new Promise((done) => { const c = new MessageChannel(); c.port1.onmessage = done; c.port2.postMessage(0); });
  const make = (root, all) => {
    if (who === "hand") return hand(root, all);
    let ops;
    start(Rows, root, { items: all, ready: (o) => { ops = o; } });
    return ops;
  };
  const place = () => { document.body.replaceChildren(); const d = document.createElement("div"); document.body.append(d); return d; };
  const must = (ok, what) => { if (!ok) throw new Error(`${who}: ${what}`); };
  async function time(name, act) {
    await settle();
    gc();
    const t = performance.now();
    const r = act();
    // Everything queued as microtasks has run after this.
    await null; await null; await null;
    out[name] = performance.now() - t;
    await settle();
    return r;
  }
  // Warm: a small list, so that the first show isn't the time of compiling.
  const warm = place(), first = make(warm, items(200, 0));
  await settle(); first.mark("w"); await settle(); first.swap(); await settle(); first.tenth(); await settle(); first.clear(); await settle();
  let root = place();
  const all = items(n, 1), $ = (s) => root.querySelector(s);
  const ops = await time("first show", () => make(root, all));
  must(root.querySelectorAll("li").length === n, "first show");
  const button = root.querySelectorAll("button")[n / 2], was = button.textContent;
  await time("one change", () => button.click());
  must(Number(button.textContent) === Number(was) + 1, "one change");
  await time("every row", () => ops.mark("x"));
  must($("li:last-child .mark").textContent === "x", "every row");
  await time("every tenth row", () => ops.tenth());
  must($("li a").textContent === "Item 1 !", "every tenth row");
  const second = $("li:nth-child(2)");
  await time("swap", () => ops.swap());
  must($(`li:nth-child(${n - 1})`) === second, "swap");
  await time("add 1000", () => ops.add(items(1000, n + 1)));
  must(root.querySelectorAll("li").length === n + 1000 && $("p").textContent === `${n + 1000} rows`, "add");
  await time("clear", () => ops.clear());
  must(root.querySelectorAll("li").length === 0, "clear");
  root = place();
  make(root, all);
  await settle();
  const html = root.innerHTML;
  root = place();
  root.innerHTML = html;
  const li = $("li:nth-child(5)");
  await time("takeover", () => make(root, all));
  must($("li:nth-child(5)") === li && root.innerHTML === html, "takeover");
  li.querySelector("button").click();
  await settle();
  must(root.innerHTML !== html, "alive after the takeover");
  return out;
}

const files = { "/bench.js": readFileSync(bench), "/hand.js": readFileSync(`${folder}hand.js`) };
const server = createServer((request, response) => {
  if (files[request.url]) return response.writeHead(200, { "content-type": "text/javascript; charset=utf-8" }).end(files[request.url]);
  response.writeHead(200, { "content-type": "text/html; charset=utf-8" }).end('<!doctype html><meta charset="utf-8"><script src="/hand.js"></script><script src="/bench.js"></script><body>');
});
await new Promise((done) => server.listen(0, "127.0.0.1", done));
const times = {};
await withBrowser(".", { path: process.env.BROWSER, flags: ["--js-flags=--expose-gc", ...(process.platform === "linux" ? ["--no-sandbox"] : [])] }, async (tab) => {
  await tab.send("Runtime.enable");
  await tab.send("Page.enable");
  for (const n of [1000, 10000]) for (let r = 0; r < rounds; r++) for (const who of r % 2 ? ["velvet", "hand"] : ["hand", "velvet"]) {
    let loaded;
    const done = new Promise((go) => { loaded = go; });
    tab.on("Page.loadEventFired", () => loaded());
    await tab.send("Page.navigate", { url: `http://127.0.0.1:${server.address().port}/${who}/${n}/${r}` });
    await done;
    const { result, exceptionDetails: e } = await tab.send("Runtime.evaluate", { expression: `(${round})(${JSON.stringify(who)}, ${n})`, returnByValue: true, awaitPromise: true });
    if (e) throw new Error(e.exception?.description ?? e.text);
    for (const [name, ms] of Object.entries(result.value)) ((times[`page ${name} ${n}`] ??= {})[who] ??= []).push(ms);
  }
});
server.close();
const median = (all) => all.sort((a, b) => a - b)[Math.floor(all.length / 2)];
const out = { "page script KB": [size.gzip / 1000, null], "page script without data KB": [plain.gzip / 1000, null], "router script KB": [(routed.gzip - unrouted.gzip) / 1000, null], "calls script KB": [(called.gzip - uncalled.gzip) / 1000, null], "form script KB": [(formed.gzip - called.gzip) / 1000, null], "spread script KB": [(spread.gzip - unspread.gzip) / 1000, null] };
for (const [name, { velvet, hand }] of Object.entries(times)) out[name] = [median(velvet), median(hand)];
console.log(JSON.stringify(out));
