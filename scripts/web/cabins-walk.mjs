// web: cabins-walk.mjs <the built program of apps/cabins> <the folder with its files> <plain|scripted>: starts it and walks through it in a browser. "plain": the
// browser's scripts are off, so each step is a link or a form that the browser sends by itself. "scripted": with the page's script no step may load a document.
// Started by cabins-walk.sh.

import { spawn } from "node:child_process";
import { createServer } from "node:net";
import { Cannot, until, withBrowser } from "./browser.mjs";
import { answered, bookedPlain, bookedScripted, stay } from "./cabins-booked.mjs";

const [program, files, way] = process.argv.slice(2);
const said = [];
const check = (what, ok, more = "") => { said.push(`${ok ? "ok  " : "RED "} ${what}${ok || more === "" ? "" : `: ${more}`}`); };
const text = (value) => JSON.stringify(value);

const freePort = () => new Promise((resolve, reject) => {
  const probe = createServer();
  probe.on("error", reject);
  probe.listen(0, "127.0.0.1", () => { const { port } = probe.address(); probe.close(() => resolve(port)); });
});

/** What both walks do with a page. */
async function handsOf(tab, at) {
  let loads = 0;
  const documents = [];
  tab.on("Page.loadEventFired", () => { loads += 1; });
  tab.on("Network.responseReceived", ({ type, response }) => { if (type === "Document") documents.push(response.status); });
  await tab.send("Page.enable");
  await tab.send("Network.enable");
  const next = async (act) => { const before = loads; await act(); await until("the next page", () => loads > before, 20000); };
  return {
    documents,
    next,
    go: (path) => next(() => tab.send("Page.navigate", { url: `${at}${path}` })),
    shown: (selector) => tab.evaluate(`document.querySelector(${text(selector)})?.textContent.replace(/\\s+/g, " ").trim() ?? ""`),
    count: (selector) => tab.evaluate(`document.querySelectorAll(${text(selector)}).length`),
    path: () => tab.evaluate("location.pathname + location.search"),
    click: (selector) => tab.evaluate(`document.querySelector(${text(selector)}).click()`),
    /** For a check: whether it comes to be so. */
    is: (what, script) => until(what, () => tab.evaluate(script), 10000).then(() => true, () => false),
    /** For what the next step stands on: if it never comes to be so, the walk ends here. */
    must: (what, script) => until(what, () => tab.evaluate(script), 10000),
  };
}

/** As narrow as a phone, or as the engine's own window gets: the stylesheet's phone begins at 640. */
async function narrow(tab) {
  const size = (width) => tab.send("Emulation.setDeviceMetricsOverride", { width, height: 800, deviceScaleFactor: 1, mobile: false });
  await size(390).catch(async (error) => {
    if (!(error instanceof Cannot)) throw error;
    console.log(`left out: 390 wide, 480 in its place (${error.message})`);
    await size(480);
  });
}

async function plain(tab, at) {
  const hands = await handsOf(tab, at);
  const { documents, next, go, shown, count, path, click } = hands;
  const set = (selector, value) => tab.evaluate(`document.querySelector(${text(selector)}).value = ${text(value)}`);
  await go("/");
  check("the front page is whole without a script: its words and three cabins", (await shown("h1")) === "Where the water holds still" && (await count(".chosen .card")) === 3);
  const head = await tab.evaluate("[document.title, ...['description', 'og:title', 'og:image'].map((name) => document.querySelector(`meta[name='${name}'], meta[property='${name}']`)?.content ?? '')]");
  check("  with a title, a description and a picture for who is sent its link", head.every((it) => it.length > 5) && head[3].startsWith("http"), head.join(" | "));
  check("  and the browser's own fields for the days", await tab.evaluate("getComputedStyle(document.querySelector('.find input[name=from]')).display !== 'none' && document.querySelector('.find input[name=from]').offsetWidth > 50"));
  await set(".find select[name=place]", "Lake Orren");
  await next(() => click(".find .press"));
  const names = await count(".card");
  check("the search leads to the cabins of that lake", (await path()).startsWith("/cabins?place=Lake+Orren") && names > 2 && names < 24, `${await path()} ${names}`);
  check("  each of them there", await tab.evaluate("[...document.querySelectorAll('.card .place')].every((one) => one.textContent.startsWith('Lake Orren'))"));
  await next(() => click(".card .heart"));
  check("a heart is a form: kept, on the same page", (await path()).startsWith("/cabins?place=Lake+Orren") && (await tab.evaluate("document.querySelector('.card .heart').getAttribute('aria-pressed')")) === "true", await path());
  await next(() => click(".card h3 a"));
  check("a cabin has its words, and says that it is kept", (await count(".about p")) === 2 && (await shown(".keep")) === "Kept");
  await narrow(tab);
  await go(`/cabins/heron-point?${stay(200)}`);
  const box = await tab.evaluate("(() => { const { width, height } = document.querySelector('.ask .press').getBoundingClientRect(); return [width, height]; })()");
  check("on a phone the way to book is there without a script too", box[0] > 100 && box[1] > 40 && (await tab.evaluate("document.querySelector('.stay').getBoundingClientRect().height")) === 0, box.join(" x "));
  await next(() => click(".ask .press"));
  check("  and leads to booking those days", (await path()).startsWith(`/book/heron-point?${stay(200)}`), await path());
  await tab.send("Emulation.setDeviceMetricsOverride", { width: 1200, height: 800, deviceScaleFactor: 1, mobile: false });
  await go("/cabins/no-such-cabin");
  check("a cabin that isn't there: 404, in our own words", documents.at(-1) === 404 && (await shown("h1")) === "There is only forest here");
  for (const odd of ["/cabins?from=tomorrow&to=x", "/cabins/heron-point?from=2027-13-99&to=%00", "/cabins?most=1e999&guests=-4"]) {
    await go(odd);
    check(`an address that somebody made up: ${odd}`, documents.at(-1) === 200);
  }
  await bookedPlain(tab, at, hands, check);
}

async function scripted(tab, at) {
  const hands = await handsOf(tab, at);
  const { documents, go, shown, count, path, click, is, must } = hands;
  const faults = [];
  await tab.send("Runtime.enable");
  tab.on("Runtime.exceptionThrown", ({ exceptionDetails }) => faults.push(exceptionDetails.exception?.description ?? exceptionDetails.text));
  const slide = (value) => tab.evaluate(`(() => { const field = document.querySelector("input[name=most]"); field.value = ${value}; field.dispatchEvent(new Event("input", { bubbles: true })); })()`);
  const key = async (name) => { for (const type of ["keyDown", "keyUp"]) await tab.send("Input.dispatchKeyEvent", { type, key: name, code: name, windowsVirtualKeyCode: { ArrowRight: 39, Escape: 27 }[name] }); };
  await go("/");
  const pages = documents.length;
  await tab.evaluate("window.mark = 'still here'");
  await click(".top .more");
  check("to the list", await is("the list", "document.querySelectorAll('.list .card').length === 24"));
  await tab.evaluate("window.cards = [...document.querySelectorAll('.card')]");
  await slide(120);
  check("the slider narrows the list, and the address follows", (await is("fewer cards", "document.querySelectorAll('.card').length < 24")) && (await path()) === "/cabins?most=120", await path());
  const some = await count(".card");
  check("  cards that stay are the same elements", some > 3 && (await tab.evaluate("[...document.querySelectorAll('.card')].every((one) => window.cards.includes(one))")));
  check("  and the count says so", (await shown(".list header p")) === `${some} of 24`, await shown(".list header p"));
  // (The server's answer to a heart is held until the test lets it through, or is a failure.)
  await tab.evaluate(`(() => {
    const real = window.fetch;
    window.asked = 0;
    window.fetch = async (to, how) => {
      const set = String(to).endsWith("/hearts/set"), all = String(to).endsWith("/hearts/all");
      if (set && window.fails) throw new TypeError("no network");
      const answer = await real(to, how);
      if (set && window.holds) await new Promise((go) => { window.go = go; });
      if (all) { const text = await answer.text(); setTimeout(() => { window.asked += 1; }); return new Response(text, answer); }
      return answer;
    };
    window.holds = true;
  })()`);
  const others = "JSON.stringify([...document.querySelectorAll('.heart')].slice(1).map((one) => one.outerHTML))";
  const same = await tab.evaluate(others);
  const first = () => tab.evaluate("document.querySelector('.heart').getAttribute('aria-pressed')");
  await click(".card .heart");
  await must("the answer that is held", "window.go !== undefined");
  check("a heart answers at once, while the server hasn't yet", (await first()) === "true" && (await tab.evaluate("window.asked")) === 0);
  check("  and no other one changes", (await count(".heart")) === some && (await tab.evaluate(others)) === same);
  await tab.evaluate("(window.holds = false, window.go())");
  check("  nor when the answer and the list after it are there", (await is("the list of hearts", "window.asked > 0")) && (await first()) === "true" && (await tab.evaluate(others)) === same);
  await tab.evaluate("window.fails = true");
  await click(".card .heart");
  check("a heart that the server never hears of goes back to what it said last, and says so", (await is("the word", "document.querySelector('.card .oops').textContent !== ''")) && (await first()) === "true");
  await tab.evaluate("window.fails = false");
  await tab.evaluate("scrollTo(0, 600)");
  const before = await tab.evaluate("scrollY");
  await tab.evaluate("document.querySelectorAll('.card h3 a')[3].click()");
  check("to a cabin: its name in the title, read from the top, the focus in it", (await is("the cabin", "document.querySelector('.cabin h1') !== null")) && (await tab.evaluate("scrollY")) === 0 && (await tab.evaluate("document.activeElement.closest('main') !== null && document.title.endsWith('at Stillwater')")));
  const month = await shown(".month h3");
  await tab.evaluate("document.querySelectorAll('.turn button')[1].click()");
  check("the calendar goes on by a month", month !== "" && (await is("another month", `document.querySelector(".month h3").textContent !== ${text(month)}`)), month);
  await must("days that are free", "document.querySelectorAll('.day:not(:disabled)').length > 10");
  const day = (at) => tab.evaluate(`(() => { const all = [...document.querySelectorAll('.day:not(:disabled)')], from = all.findIndex((one) => one.classList.contains('from')); all[Math.min(all.length - 1, from + ${at})].click(); })()`);
  await day(5);
  check("one day chosen: the calendar asks for the other", await is("the question", "document.querySelector('.turn .quiet').textContent.includes('And the day you leave')"));
  await day(1);
  check("  both: the sum stands there, and the days in the address", (await is("the sum", "/€\\d+/.test(document.querySelector('.sum .all')?.textContent ?? '')")) && /from=[\d-]+&to=[\d-]+/.test(await path()), await path());
  await tab.evaluate("document.querySelectorAll('.views button')[1].click()");
  check("its pictures, large, at the one that was pressed", await is("the second", "document.querySelector('dialog.large').open && document.querySelector('.steer span').textContent.startsWith('2 of')"));
  await key("ArrowRight");
  check("  the next one by a key", await is("the third", "document.querySelector('.steer span').textContent.startsWith('3 of')"));
  await key("Escape");
  check("  and closed by another", await is("closed", "!document.querySelector('dialog.large').open"));
  await tab.evaluate("history.back()");
  check("back: the same filters, scrolled as it was, the heart still on", (await is("the list", "document.querySelector('.list .card') !== null")) && (await path()) === "/cabins?most=120" && (await is("its place", `Math.abs(scrollY - ${before}) < 3`)) && (await tab.evaluate("document.querySelector('.card .heart').getAttribute('aria-pressed')")) === "true");
  await click(".bar a[href='/trips']");
  check("what is kept stands on My trips", await is("the card", "document.querySelectorAll('.card').length === 1 && document.querySelector('.card .heart').getAttribute('aria-pressed') === 'true'"));
  await click(".card .heart");
  check("  and goes from there with its heart, the last one too", await is("no card", "document.querySelectorAll('.card').length === 0 && !document.body.textContent.includes('Kept for another time')"));
  await click(".look");
  const look = await tab.evaluate("document.documentElement.dataset.look");
  check("no document was loaded in all that", documents.length === pages && (await tab.evaluate("window.mark")) === "still here", `${documents.length - pages}`);
  await go("/cabins?q=heron&guests=2&sauna=1&most=150");
  const fields = "[...document.querySelectorAll('.filters [name]')].filter((one) => one.type !== 'date').map((one) => `${one.name}=${one.type === 'checkbox' ? one.checked : one.value}`).join(' ')";
  check("the filters stand as the address says", (await tab.evaluate(fields)) === "q=heron place= most=150 guests=2 beds=0 lake=false sauna=true dogs=false sort=ours", await tab.evaluate(fields));
  await click(".bar a[href='/cabins']");
  check("  and follow it: a link to all cabins empties them", (await is("all cards", "document.querySelectorAll('.card').length === 24")) && (await tab.evaluate(fields)) === "q= place= most=200 guests=0 beds=0 lake=false sauna=false dogs=false sort=ours" && (await path()) === "/cabins", `${await path()} ${await tab.evaluate(fields)}`);
  await tab.evaluate("history.back()");
  check("  and back fills them again", (await is("one card", "document.querySelectorAll('.card').length === 1")) && (await tab.evaluate(fields)).startsWith("q=heron place= most=150 guests=2"), await tab.evaluate(fields));
  await go(`/cabins/birch-hollow?${stay(200, 4)}`);
  check("a link for more than fit: the page says how many can come", (await tab.evaluate("document.querySelector('.ask input[name=guests]').value")) === "2");
  await click(".ask .press");
  check("  and books for as many", (await is("booking", "document.querySelector('.steps input[name=guests]') !== null")) && (await tab.evaluate("document.querySelector('.steps input[name=guests]').value")) === "2", await path());
  await go("/cabins");
  check("light or dark, as chosen, is written by the server into the next page", (await tab.evaluate("document.documentElement.dataset.look")) === look && ["light", "dark"].includes(look), String(look));
  // (For who joins later: it goes along.)
  await click(".card .heart");
  check("a heart is kept, and the server has said so", (await is("the list after it", answered("/hearts/all"))) && (await tab.evaluate("document.querySelector('.card .heart').getAttribute('aria-pressed')")) === "true");
  await bookedScripted(tab, at, hands, check);
  check("nothing was thrown", faults.length === 0, faults.join("\n"));
}

const port = await freePort();
const at = `http://localhost:${port}`;
const server = spawn(program, [], { stdio: ["ignore", "ignore", "inherit"], env: { ...process.env, CABINS_PORT: String(port), CABINS_KNOWN: at, CABINS_FILES: files } });
let failed = null;
try {
  await until("the site to listen", () => fetch(at).then((answer) => answer.ok), 60000);
  await withBrowser(".", { path: process.env.BROWSER, scripts: way !== "plain", flags: process.platform === "linux" ? ["--no-sandbox"] : [] }, (tab) => (way === "scripted" ? scripted : plain)(tab, at));
} catch (error) {
  failed = error;
} finally {
  if (server.pid > 1 && server.exitCode === null) server.kill();
}
console.log(said.join("\n"));
if (failed) console.error(String(failed.stack ?? failed).slice(0, 600));
process.exit(failed || said.some((line) => line.startsWith("RED")) ? 1 : 0);
