// scripts/outside (tool): one step of docs/full-stack.md's app, behind its own server: asked by hand as a browser without a script sends it, and then in a
// browser with the page's script. usage: node full-page.mjs <app's folder> <folder of installed packages> <the server's program> <its address> <the step>
// The page's script is made as start-page.mjs makes it: of the app's own files as they were copied and of Velvet's half for a page out of this checkout.
// $COMMON_NODE: the folder with esbuild (scripts/quick.sh tools). $BROWSER: the browser.

import { spawn } from "node:child_process";
import { readFileSync } from "node:fs";
import { join, resolve } from "node:path";
import { createInterface } from "node:readline";
import { until, withBrowser } from "../web/browser.mjs";
import { pageScript } from "./page-script.mjs";

const [app, installed, program] = process.argv.slice(2, 5).map((p) => resolve(p)), at = process.argv[5], step = Number(process.argv[6]);
const LIMIT = 20000;

await pageScript({ app, installed, contents: 'import "ui/begun"; import { start } from "velvet"; import { App } from "./src/app.velt"; start(App, document.getElementById("app"));', outfile: join(app, "page.js") });
const script = readFileSync(join(app, "page.js"), "utf8");
for (const word of ["createServerApp", "We have no such book", "readFile"]) if (script.includes(word)) throw new Error(`full: the page's script has the server's "${word}" in it`);

const must = (ok, what) => { if (!ok) throw new Error(`full: step ${step}: ${what}`); };

/** A browser without a script: it keeps its cookies, follows nothing, and says where it comes from. */
class Plain {
  cookies = new Map();
  async ask(path, form = null, from = "/") {
    // (A browser of its own, at an address of its own: what it misses holds nobody else. Step 6 is told who asks by a server before it.)
    const headers = { "x-forwarded-for": "192.0.2.9", cookie: [...this.cookies].map(([name, value]) => `${name}=${value}`).join("; ") };
    if (form !== null) Object.assign(headers, { "content-type": "application/x-www-form-urlencoded", origin: at, "sec-fetch-site": "same-origin", referer: `${at}${from}` });
    const answer = await fetch(`${at}${path}`, { method: form === null ? "GET" : "POST", headers, body: form === null ? undefined : new URLSearchParams(form).toString(), redirect: "manual" });
    for (const given of answer.headers.getSetCookie()) {
      const [pair] = given.split(";"), cut = pair.indexOf("=");
      if (pair.slice(cut + 1) === "") this.cookies.delete(pair.slice(0, cut));
      else this.cookies.set(pair.slice(0, cut), pair.slice(cut + 1));
    }
    return { status: answer.status, to: answer.headers.get("location"), cookie: answer.headers.getSetCookie().join("\n"), cache: answer.headers.get("cache-control") ?? "", type: answer.headers.get("content-type") ?? "", text: await answer.text() };
  }
}

/** What every step from the first on does without a script: the list, the stylesheet, a form that is wrong and one that is right. */
async function formByItself(plain, said) {
  const first = await plain.ask("/");
  must(first.status === 200 && first.text.includes('<link rel="stylesheet" href="/books.css">'), `the page has no stylesheet: ${first.text}`);
  must(first.text.includes('action="/rpc/books/add?from=%2F" method="post"'), `the form doesn't say where it is sent and where it stands: ${first.text}`);
  const sheet = await plain.ask("/books.css");
  must(sheet.status === 200 && sheet.type.startsWith("text/css"), `the stylesheet came as ${sheet.status} ${sheet.type}`);
  const wrong = await plain.ask("/rpc/books/add?from=%2F", { title: " ", year: "1815" });
  must(wrong.status === 422 && wrong.text.includes("A book has a title.") && wrong.text.includes('value="1815"'), `a form that is wrong: ${wrong.status} ${wrong.text}`);
  // Mended on the page that was written again, which stands at the function's address.
  const right = await plain.ask("/rpc/books/add?from=%2F", { title: "Emma", year: "1815" }, "/rpc/books/add?from=%2F");
  must(right.status === 303 && right.to === "/", `a form that is right: ${right.status} to ${right.to}`);
  must((await plain.ask("/")).text.includes(">Emma</a>"), "the book that the form added isn't in the list");
  said.push("a form sent by the browser itself: wrong, the page again; mended, led back; the book is there");
}

/** From step 3 on somebody signs in: what a stranger gets, by hand, then ann with a wrong password and with hers. She stays signed in. */
async function signingIn(plain, said) {
  const first = await plain.ask("/");
  must(first.status === 200 && !first.text.includes('id="add"') && first.text.includes('id="to-sign-in"'), `a stranger's page: ${first.status} ${first.text}`);
  const refused = await plain.ask("/rpc/books/add?from=%2F", { title: "Emma", year: "1815" });
  must(refused.status === 401 && !(await plain.ask("/")).text.includes("Emma"), `a stranger's book, sent by hand: ${refused.status}`);
  const page = await plain.ask("/sign-in");
  must(page.text.includes('action="/rpc/people/sign-in?from=%2Fsign-in" method="post"'), `the form for signing in: ${page.text}`);
  for (const [name, password] of [["ann", "a guess"], ["nobody", "a guess"]]) {
    const wrong = await plain.ask("/rpc/people/sign-in?from=%2Fsign-in", { name, password }, "/sign-in");
    must(wrong.status === 403 && /The name or the password isn(&#39;|')t right\./.test(wrong.text), `${name} with a wrong password: ${wrong.status} ${wrong.text}`);
    must(wrong.text.includes(`value="${name}"`) && !wrong.text.includes("a guess") && plain.cookies.size === 0, `the page after a wrong password has the password or a cookie: ${wrong.text}`);
  }
  const right = await plain.ask("/rpc/people/sign-in?from=%2Fsign-in", { name: "ann", password: PASSWORD }, "/sign-in");
  must(right.status === 303 && right.to === "/" && plain.cookies.size === 1 + known, `signing in: ${right.status} to ${right.to}, ${plain.cookies.size} cookies`);
  must(/; HttpOnly/i.test(right.cookie) && /; SameSite=(Lax|Strict)/i.test(right.cookie) && !right.cookie.includes("ann"), `the cookie: ${right.cookie}`);
  const hers = await plain.ask("/");
  must(hers.text.includes('<span id="who">ann</span>') && hers.text.includes('id="add"'), `ann's page: ${hers.text}`);
  must(/private|no-store/.test(hers.cache), `ann's page may be kept for the next one: cache-control "${hers.cache}"`);
  said.push("a stranger sees no form and can't send one; one sentence for a wrong password and an unknown name; signed in by a form the browser sent");
}

/** Signing out ends the session on the server: a copy of the cookie that somebody kept is a stranger's. */
async function signingOut(plain, said) {
  const copy = new Plain();
  for (const [name, value] of plain.cookies) copy.cookies.set(name, value);
  must((await copy.ask("/")).text.includes('<span id="who">ann</span>'), "a second browser with the same cookie isn't ann");
  const out = await plain.ask("/rpc/people/sign-out", {});
  must(out.status === 303 && plain.cookies.size === known, `signing out: ${out.status}, ${plain.cookies.size} cookies left`);
  must(!(await copy.ask("/")).text.includes('id="who"'), "a kept copy of the cookie is still ann after she signed out");
  said.push("signed out, and a kept copy of the cookie opens nothing");
}

/** From step 4 on a book is its owner's: ben, signed in, sends by hand what his page doesn't offer; then ann takes her book away. */
async function ownThings(plain, said) {
  const ben = new Plain();
  const entered = await ben.ask("/rpc/people/sign-in?from=%2Fsign-in", { name: "ben", password: BENS }, "/sign-in");
  must(entered.status === 303, `ben signing in: ${entered.status}`);
  const his = await ben.ask("/");
  must(his.text.includes(">Emma</a> 1815, ann") && !his.text.includes('action="/rpc/books/remove'), `ben's page: ${his.text}`);
  // (Her book, and one that isn't there: the same answer.)
  for (const book of ["1", "99"]) {
    const refused = await ben.ask("/rpc/books/remove", { book });
    must(refused.status === 403, `ben taking away book ${book} by hand: ${refused.status}`);
  }
  const hers = await plain.ask("/");
  must(hers.text.includes(">Emma</a>") && hers.text.includes('action="/rpc/books/remove'), `ann's page after ben tried: ${hers.text}`);
  const taken = await plain.ask("/rpc/books/remove", { book: "1" });
  must(taken.status === 303 && !(await plain.ask("/")).text.includes(">Emma</a>"), `ann taking her own book away: ${taken.status}`);
  said.push("a book says whose it is; somebody else can't take it away by hand, its owner can");
}

/** From step 5 on the list is searched by the page's own form, in a browser whose scripts are off: typed, its button pressed, and what comes back. */
async function searching(tab, said) {
  await tab.send("Emulation.setScriptExecutionDisabled", { value: true });
  const documents = [];
  await tab.send("Page.enable");
  await tab.send("Network.enable");
  tab.on("Network.responseReceived", ({ type, response }) => { if (type === "Document") documents.push(response.status); });
  let loads = 0;
  tab.on("Page.loadEventFired", () => { loads += 1; });
  const next = async (act) => { const was = loads; await act(); await until("the next page", () => loads > was, LIMIT); };
  await next(() => tab.send("Page.navigate", { url: `${at}/` }));
  /** The page after a search: its status, its address, the field, what is said, and the titles. */
  const find = async (words) => {
    must(await tab.evaluate('document.querySelector("#find button")?.offsetWidth > 0'), "the search has no button to press without a script");
    await tab.evaluate('document.querySelector("#q").focus(); document.querySelector("#q").select()');
    await tab.send("Input.insertText", { text: words });
    await next(() => tab.evaluate('document.querySelector("#find button").click()'));
    const [asked, field, says, titles, bold] = await tab.evaluate('[new URLSearchParams(location.search).get("q"), document.querySelector("#q")?.value, document.querySelector("#count")?.textContent, [...document.querySelectorAll("#books a")].map((a) => a.textContent).join(), document.querySelectorAll("b").length]');
    must(documents.at(-1) === 200 && asked === words && field === words && bold === 0, `a search for ${words}: ${documents.at(-1)}, the address has "${asked}", the field "${field}"`);
    return `${says}: ${titles}`;
  };
  for (const [words, answer] of [["em MA", "1 found: Emma"], ["dune", "0 found: "], ['"><b>x', "0 found: "], ["x".repeat(101), "A hundred letters at most.: "]]) {
    const got = await find(words);
    must(got === answer, `a search for ${words} without a script: ${got}`);
  }
  said.push("a search by the form itself, scripts off: found, nothing found, markup, too long");
}

const BROWSER = { path: process.env.BROWSER, flags: process.platform === "linux" ? ["--no-sandbox"] : [] };
const PASSWORD = "correct-horse-battery", BENS = "bens-own-words";
/** From step 6 on a browser keeps one cookie more, by which the brake knows it; it opens nothing. */
const known = step >= 6 ? 1 : 0;
const said = [];
const server = spawn(program, [], { cwd: app, stdio: ["ignore", "pipe", "inherit"], env: { ...process.env, ...(step >= 6 ? { BOOKS_PROXIES: "1" } : {}), BOOKS_PEOPLE: `ann:${PASSWORD} ben:${BENS}` } });
try {
  await new Promise((done, failed) => {
    createInterface({ input: server.stdout }).once("line", done);
    server.once("exit", () => failed(new Error("full: the server ended before it said where it is")));
    server.once("error", failed);
    setTimeout(() => failed(new Error("full: the server didn't say where it is")), LIMIT).unref();
  });
  const plain = new Plain();
  if (step >= 3) await signingIn(plain, said);
  await formByItself(plain, said);
  if (step >= 5) await withBrowser(app, BROWSER, (tab) => searching(tab, said));
  if (step >= 4) await ownThings(plain, said);
  if (step >= 3) await signingOut(plain, said);
  await withBrowser(app, BROWSER, async (tab) => {
    const errors = [];
    let loads = 0;
    await tab.send("Runtime.enable");
    await tab.send("Page.enable");
    tab.on("Runtime.exceptionThrown", ({ exceptionDetails: e }) => errors.push((e.exception?.description ?? e.text).split("\n")[0]));
    tab.on("Page.loadEventFired", () => { loads += 1; });
    const wait = async (what, expression) => {
      try {
        await until(what, () => tab.evaluate(expression), LIMIT);
      } catch (e) {
        throw new Error(`full: step ${step}: ${what}: it never came. The page: ${await tab.evaluate("document.body.innerHTML")}${errors.length > 0 ? `; it threw: ${errors.join("; ")}` : ""}`);
      }
    };
    /** Typed as somebody types it: the field hears of it. */
    const fill = async (selector, text) => {
      await tab.evaluate(`(() => { const field = document.querySelector(${JSON.stringify(selector)}); field.focus(); field.select(); document.execCommand("delete"); })()`);
      await tab.send("Input.insertText", { text });
    };
    if (step >= 3) {
      await tab.send("Page.navigate", { url: `${at}/sign-in` });
      await wait("the page for signing in and its script", 'document.readyState === "complete" && document.querySelector("#enter") !== null');
      await fill("#name", "ann");
      await fill("#password", "a guess");
      await tab.evaluate('document.querySelector("#enter").click()');
      await wait("a wrong password said in place", `document.querySelector("#sign-in-error").textContent === "The name or the password isn't right."`);
      await fill("#password", PASSWORD);
      await tab.evaluate('document.querySelector("#enter").click()');
      await wait("ann led to her page after signing in", 'location.pathname === "/" && document.querySelector("#who")?.textContent === "ann"');
      said.push("with the script: signed in in place, and led on");
    }
    // (What asks for the list goes through here from the page's first moment on: a browser that is told later lets the next question pass still.)
    const held = new Map();
    let holds = false;
    if (step >= 5) {
      tab.on("Fetch.requestPaused", ({ requestId, networkId, request }) => {
        if (holds) held.set(JSON.parse(request.postData).v, { requestId, networkId });
        else void tab.send("Fetch.continueRequest", { requestId });
      });
      await tab.send("Fetch.enable", { patterns: [{ urlPattern: "*/rpc/books/all*" }] });
    }
    await tab.send("Page.navigate", { url: `${at}/` });
    await wait("the page and its script", 'document.readyState === "complete" && document.querySelector("#send") !== null');
    const before = loads;
    // What is wrong is said while one types, and nothing is sent.
    await fill("#title", " ");
    await tab.evaluate('document.querySelector("#title").blur()');
    await wait("what is wrong beside the field it was typed into", 'document.querySelector("#title-wrong").textContent === "A book has a title."');
    await fill("#title", "Persuasion");
    await fill("#year", "1817");
    await tab.evaluate('document.querySelector("#send").click()');
    await wait("the list asked anew after the form, in place", '[...document.querySelectorAll("#books a")].some((a) => a.textContent === "Persuasion")');
    must(loads === before, "the script sent the form, and still the page was loaded anew");
    said.push("with the script: what is wrong is said while typing, and the form is sent in place");
    if (step >= 5) {
      for (const [title, year] of [["Emma", "1815"], ["Persepolis", "2000"]]) {
        await fill("#title", title);
        await fill("#year", year);
        await tab.evaluate('document.querySelector("#send").click()');
        await wait(`${title} in the list`, `[...document.querySelectorAll("#books a")].some((a) => a.textContent === "${title}")`);
      }
      const titles = '[...document.querySelectorAll("#books a")].map((a) => a.textContent).join()';
      await tab.evaluate('window.row = [...document.querySelectorAll("#books li")].find((row) => row.textContent.startsWith("Persepolis")); window.least = 9; new MutationObserver(() => { window.least = Math.min(window.least, document.querySelectorAll("#books li").length); }).observe(document.querySelector("#books"), { childList: true }); document.querySelector("#q").focus()');
      // Letter by letter, and no answer before all are typed: each question waits here. Two books have "pers", and "perse" is one of them alone.
      const ended = new Set();
      await tab.send("Network.enable");
      tab.on("Network.loadingFailed", ({ requestId, canceled }) => { if (canceled) ended.add(requestId); });
      holds = true;
      for (const text of "perse") await tab.send("Input.insertText", { text });
      await until("the question for the last letter", () => held.has("perse"), LIMIT);
      must(held.has("pers"), `the letters before asked nothing: ${[...held.keys()]}`);
      must(await tab.evaluate(`${titles} === "Persuasion,Emma,Persepolis" && document.querySelector("#count").textContent === "3 found"`), "what was found before didn't stay until the answer");
      // (Ended by the page: nobody waits for it any more.)
      await until("the questions before to be ended", () => [...held].every(([words, { networkId }]) => words === "perse" || ended.has(networkId)), LIMIT);
      const answered = async () => {
        await wait("the list of what was typed", `${titles} === "Persepolis" && document.querySelector("#count").textContent === "1 found"`);
        must(await tab.evaluate('document.querySelector("#q").value === "perse" && location.search === "?q=perse" && document.activeElement.id === "q"'), "the letters aren't in the field and the address");
      };
      await tab.send("Fetch.continueRequest", { requestId: held.get("perse").requestId });
      await answered();
      // The older ones may go now; the browser says of each that it is over. Another question and its answer after them, and the page is as it was.
      for (const [words, { requestId }] of held) if (words !== "perse") await tab.send("Fetch.continueRequest", { requestId }).catch(() => {});
      await tab.send("Fetch.disable");
      await tab.evaluate('fetch("/books.css").then((answer) => answer.text())');
      await answered();
      must(await tab.evaluate('window.row === document.querySelector("#books li") && window.least === 1'), "the list was empty in between, or its rows were made anew");
      await fill("#q", "x".repeat(101));
      await wait("too many letters said, and no old count", 'document.querySelector("#count").textContent === "A hundred letters at most." && document.querySelector("#books li") === null');
      await fill("#q", "emma");
      await wait("an answer again when there are fewer", `${titles} === "Emma" && document.querySelector("#count").textContent === "1 found"`);
      await tab.evaluate('document.querySelector("#home").click()');
      await wait("all books again, and nothing in the field", `${titles} === "Persuasion,Emma,Persepolis" && document.querySelector("#q").value === ""`);
      must(loads === before, "the search loaded a document");
      said.push("with the script: the list follows each letter and never blinks, older questions are ended, and too many letters are said");
    }
    if (errors.length > 0) throw new Error(`full: step ${step}: the page threw: ${errors.join("; ")}`);
  });
} finally {
  server.kill();
}
console.log(`start: step ${step}: ${said.join("; ")}`);
