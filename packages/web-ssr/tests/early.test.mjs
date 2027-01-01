// velvet/web/ssr: what somebody does in a page before its script is there, while late content still comes: a place with a field that somebody has been at keeps it,
// all others are filled at once, and a page whose script never comes shows everything in the end. In Chromium. usage: node early.test.mjs (scripts/quick.sh web-ssr;
// $BROWSER: the one to use). With the page's script: the mode `answered` of common/page/run.mjs.

import { spawnSync } from "node:child_process";
import { mkdtempSync, rmSync } from "node:fs";
import { createServer } from "node:http";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { fileURLToPath } from "node:url";
import { until, withBrowser } from "../../../scripts/web/browser.mjs";

const { status, stdout, stderr } = spawnSync("velt", ["run", fileURLToPath(new URL("early.velt", import.meta.url))], { encoding: "utf8" });
if (status !== 0) throw new Error(stderr);
let parts = stdout.split("\n").filter((l) => l.startsWith('"')).map((l) => JSON.parse(l));
// ($BREAK, from common/breaks.mjs: what is broken in the script, as JSON of two texts.)
if (process.env.BREAK) parts = parts.map((p) => p.replace(JSON.parse(process.env.BREAK)[0], () => JSON.parse(process.env.BREAK)[1]));
// The script of its own that the server puts into a page with late data.
const script = /<script>(__ui=[^]*?)<\/script>/.exec(parts[0])[1];

let red = 0, green = 0;
function same(what, is, wanted) {
  const [a, b] = [is, wanted].map((x) => JSON.stringify(x));
  if (a === b) return void green++;
  red++;
  console.log(`RED  ${what}\n     seen   ${a}\n     wanted ${b}`);
}

/**
 * In the page: a late part as the server sends it, a template and right behind it the script that puts it in its place. (Made by the document's own functions, which a
 * name in the page may hide.)
 */
const LATE = `(id, html, between) => {
  const make = (tag) => Document.prototype.createElement.call(document, tag), t = make("template"), s = make("script");
  t.innerHTML = html;
  s.text = "__ui.late(" + JSON.stringify(id) + ")";
  // (A part whose place is gone comes without a template. \`between\`: something has put an element of its own behind the template before the script came.)
  document.body.append(...(id === "" ? [s] : between ? [t, make("p"), s] : [t, s]));
}`;

/** In the page: what each way of being at a field does. */
function kinds(script, late) {
  const FIELDS = `<input><input type="checkbox"><input type="checkbox" checked><input type="radio" name="r"><input type="radio" name="r" checked><input type="range"><input type="color">
    <input type="number" value="abc"><input type="date"><input type="file"><input type="password"><input type="submit"><input type="hidden" value="h"><input value="a&#10;b"><input name="reset"><input name="__proto__">
    <textarea>\n\nx</textarea><textarea></textarea><select><option>a<option>b</select><select><option>a<option selected>b</select><select multiple><option>a<option selected>b<option>c</select><select></select>
    <button value="v">b</button><ol><li value="3">c</li></ol>`;
  const TOUCHES = {
    nobody: () => {},
    text: (at) => { at("input").value = "x"; },
    "a tick": (at) => { at("[type=checkbox]").checked = true; },
    "a tick taken away": (at) => { at("[type=checkbox]", 1).checked = false; },
    "a radio button": (at) => { at("[type=radio]").checked = true; },
    "a range": (at) => { at("[type=range]").value = 3; },
    "a colour": (at) => { at("[type=color]").value = "#ff0000"; },
    "a password": (at) => { at("[type=password]").value = "secret"; },
    "a long text": (at) => { at("textarea", 1).value = "t"; },
    "an option": (at) => { at("select").selectedIndex = 1; },
    "the first option": (at) => { at("select", 1).selectedIndex = 0; },
    "one more option": (at) => { at("select", 2).options[0].selected = true; },
    "one more after that, which its value doesn't say": (at) => { at("select", 2).options[2].selected = true; },
    "a field called reset": (at) => { at("[name=reset]").value = "n"; },
    "a field called __proto__": (at) => { at("[name=__proto__]").value = "n"; },
    "the focus alone": (at) => at("input").focus(),
  };
  return Object.entries(TOUCHES).map(([name, touch]) => {
    document.body.innerHTML = `<div><!--0--><section>${FIELDS}</section><!--/0--></div><div><!--1-->waits<!--/1--></div>`;
    (0, eval)(script);
    const [one, two] = document.querySelectorAll("div"), section = one.querySelector("section"), all = () => JSON.stringify([...section.querySelectorAll("*")].map((e) => [e.value, e.checked, e.selected]));
    touch((what, i = 0) => section.querySelectorAll(what)[i]);
    const before = all();
    late("0", "<b>zero</b>");
    late("1", "<b>one</b>");
    const stays = one.contains(section) && all() === before, said = [stays, two.textContent, document.querySelectorAll("template").length];
    __ui.kept && __ui.kept();
    return [name, ...said, one.innerHTML];
  });
}

/** In the page: places that somebody's names, a text or a picture stand in the way of. What the place holds in the end. */
function places(script, late) {
  // What a document has of its own, and a form or a picture may be called.
  const OWN = ["getElementById", "createTreeWalker", "createRange", "querySelectorAll", "createElement", "currentScript", "activeElement"];
  const CASES = [
    ["an element before it with an id like a late part's", '<p id="ui0">theirs</p><div><!--0-->old<!--/0--></div>', "<b>new</b>"],
    ["a part whose place is gone, behind a template of theirs", "<div><!--0-->old<!--/0--></div><template>theirs</template>", "old", "", ""],
    ["an element between the template and its script", "<div><!--0-->old<!--/0--></div>", "<b>new</b>", "", "0", true],
    // (Something took the mark away: what stands there stays, and nothing is thrown.)
    ["a place whose end mark is gone", "<div><!--0-->old</div>", "old"],
    ...OWN.map((name) => [`a form called ${name}`, `<form name="${name}"></form><div><!--0--><input>old<!--/0--></div>`, "<b>new</b>"]),
    ...OWN.map((name) => [`a picture called ${name}`, `<img name="${name}"><div><!--0-->old<!--/0--></div>`, "<b>new</b>"]),
    ...OWN.map((name) => [`a picture called ${name} in the place`, `<div><!--0--><img name="${name}">old<!--/0--></div>`, "<b>new</b>"]),
    ...["remove", "contains", "nextSibling", "parentNode", "matches", "querySelectorAll"].map((name) => [`a form with a button called ${name}`, `<div><!--0--><form><button name="${name}">b</button></form><p>old</p><!--/0--></div>`, "<b>new</b>"]),
    ...["querySelectorAll", "namespaceURI", "insertBefore"].map((name) => [`inside of a form with a field called ${name}`, `<div><form><input name="${name}"><!--0-->old<!--/0--></form></div>`, "<b>new</b>"]),
    ["a text that looks like the closing mark", "<div><!--0-->/0<p>old</p><!--/0--></div>", "<b>new</b>"],
    ["the focus around the place", '<div tabindex="0"><!--0-->old<!--/0--></div>', "<b>new</b>", "div"],
    ["a picture", "<div><svg><!--0--><rect></rect><!--/0--></svg></div>", '<circle r="1"></circle><linearGradient gradientUnits="userSpaceOnUse"></linearGradient>'],
  ];
  // What is theirs and stays: all beside the place, the scripts and a template.
  const beside = () => Document.prototype.querySelectorAll.call(document, "body > :not(div, script)").length;
  return CASES.map(([name, before, html, focus, id = "0", between = false]) => {
    document.body.innerHTML = before;
    (0, eval)(script);
    if (focus) document.querySelector(focus).focus();
    const theirs = beside();
    let wrong = "";
    // (What a script of the page throws goes to the window.)
    onerror = (message) => { wrong = message; };
    late(id, html, between);
    onerror = null;
    const all = document.querySelector("div").innerHTML, end = all.indexOf("<!--/0-->"), place = all.slice(all.indexOf("<!--0-->") + 8, end < 0 ? all.length : end);
    const other = [...Document.prototype.querySelectorAll.call(document, "svg *")].filter((e) => e.namespaceURI !== "http://www.w3.org/2000/svg").length;
    return [name, wrong, place, other, html, beside(), theirs + (between ? 1 : 0)];
  });
}

/** The page itself, part by part: `between` is done in it when the first is there. It gives what the page shows before the rest, after it, and once it has loaded. */
async function page(tab, server, between) {
  const ask = async (expression) => {
    const { result, exceptionDetails: e } = await tab.send("Runtime.evaluate", { expression, returnByValue: true, awaitPromise: true });
    if (e) throw new Error(e.exception?.description ?? e.text);
    return result.value;
  };
  const SHOWN = "[...document.querySelectorAll('section')].map((s) => `${s.textContent} [${s.querySelector('input').value}]`)";
  const loading = tab.send("Page.navigate", { url: `http://127.0.0.1:${server.address().port}/` });
  await until("the first part", () => ask("document.querySelectorAll('section').length === 2 && globalThis.__ui !== undefined"), 5000);
  await ask(between);
  server.rest();
  await until("the rest", () => ask("'inner' in __ui.data"), 5000);
  const held = await ask(SHOWN);
  server.end();
  await loading;
  await until("the whole page", () => ask("document.readyState === 'complete'"), 5000);
  await ask("new Promise((done) => setTimeout(done, 0))");
  return [held, await ask(SHOWN), await ask("document.querySelectorAll('template').length")];
}

const work = mkdtempSync(join(tmpdir(), "velvet-early-"));
const server = createServer(({ url }, response) => {
  // (Its script never comes.)
  if (url !== "/") return void response.writeHead(404).end();
  response.writeHead(200, { "content-type": "text/html; charset=utf-8" }).write(parts[0]);
  server.rest = () => parts.slice(1).forEach((p) => response.write(p));
  server.end = () => response.end();
});
await new Promise((done) => server.listen(0, "127.0.0.1", done));
try {
  await withBrowser(work, { path: process.env.BROWSER, flags: process.platform === "linux" ? ["--no-sandbox"] : [] }, async (tab) => {
    await tab.send("Page.enable");
    const inPage = async (run) => {
      const { result, exceptionDetails: e } = await tab.send("Runtime.evaluate", { expression: `(${run})(${JSON.stringify(script)}, ${LATE})`, returnByValue: true });
      if (e) throw new Error(e.exception?.description ?? e.text);
      return result.value;
    };
    for (const [name, wrong, place, other, html, left, theirs] of await inPage(places)) same(`a place: ${name}`, [wrong, place, other, left], ["", html, 0, theirs]);
    for (const [name, ...is] of await inPage(kinds)) same(`a place where somebody was at: ${name}`, is, [name !== "nobody", "one", 0, "<!--0--><b>zero</b><!--/0-->"]);
    const whole = ["oneinner []", "two []"];
    same("nobody was there: all is put in at once", await page(tab, server, "0"), [whole, whole, 0]);
    same("typed in the first: it stays, and the second is there; then the script is known not to come", await page(tab, server, "document.querySelector('input').value = 'Kin'; 0"), [["… [Kin]", "two []"], whole, 0]);
    same("the focus in the second", await page(tab, server, "document.querySelectorAll('input')[1].focus()"), [["oneinner []", "… []"], whole, 0]);
  });
} finally {
  server.closeAllConnections();
  server.close();
  rmSync(work, { recursive: true, force: true, maxRetries: 5 });
}
console.log(`web-ssr: before the page's script is there: ${green} green, ${red} red`);
process.exit(red === 0 && green > 0 ? 0 : 1);
