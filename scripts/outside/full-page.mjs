// scripts/outside (tool): one step of docs/full-stack.md's app, behind its own server: asked by hand as a browser without a script sends it, and then in a
// browser with the page's script. usage: node full-page.mjs <app's folder> <folder of installed packages> <the server's program> <its address> <the step>
// The page's script is made as start-page.mjs makes it: of the app's own files as they were copied and of Velvet's half for a page out of this checkout.
// $COMMON_NODE: the folder with esbuild (scripts/quick.sh tools). $BROWSER: the browser.

import { spawn } from "node:child_process";
import { createRequire } from "node:module";
import { existsSync, readFileSync } from "node:fs";
import { join, resolve } from "node:path";
import { createInterface } from "node:readline";
import { fileURLToPath, pathToFileURL } from "node:url";
import { until, withBrowser } from "../web/browser.mjs";

const [app, installed, program] = process.argv.slice(2, 5).map((p) => resolve(p)), at = process.argv[5], step = Number(process.argv[6]);
const root = fileURLToPath(new URL("../..", import.meta.url));
const ui = join(root, "packages/web/browser"), router = join(root, "packages/router/browser");
const LIMIT = 20000;

/** The packages the app resolved to that aren't Velvet's own, each in the folder `velt install` put it in. */
const packages = JSON.parse(readFileSync(join(app, "velt.lock.json"), "utf8")).packages
  .filter((p) => !p.name.startsWith("velvet/") && !p.name.startsWith("velt/"))
  .map((p) => ({ name: p.name, folder: join(installed, `${p.name.replaceAll("/", ".")}-${p.version}`) }))
  .sort((a, b) => b.name.length - a.name.length);
function moduleOf(name) {
  const p = packages.find((p) => name === p.name || name.startsWith(`${p.name}/`));
  if (p === undefined) return null;
  const file = join(p.folder, "src", `${name === p.name ? "lib" : name.slice(p.name.length + 1)}.velt`);
  if (!existsSync(file)) throw new Error(`full: ${name} is not installed: no ${file}`);
  return file;
}

const { build } = createRequire(`${process.env.COMMON_NODE}/`)("esbuild");
const { transform } = await import(pathToFileURL(join(ui, "transform.mjs")));
const lib = join(ui, "lib.ts");
await build({
  stdin: { contents: 'import "ui/begun"; import { start } from "velvet"; import { App } from "./src/app.velt"; start(App, document.getElementById("app"));', resolveDir: app, loader: "ts" },
  outfile: join(app, "page.js"), bundle: true, minify: true, format: "iife", target: "es2022", charset: "utf8", logLevel: "warning",
  tsconfigRaw: { compilerOptions: { useDefineForClassFields: false } }, define: { __DEV__: "false" },
  resolveExtensions: [".velt", ".ts", ".tsx", ".js"],
  alias: { "ui/jsx": join(ui, "jsx.ts"), "ui/begun": join(ui, "begun.ts"), velvet: lib, "velvet/core": lib, "velvet/core/target": join(ui, "dev.ts"), "velvet/web": lib, "velvet/web/page": lib,
    "velvet/web/html/style": join(root, "packages/web-html/src/style.ts"), "velvet/web/router": join(ui, "routing.ts"), "velvet/router": join(router, "index.ts"),
    "velvet/router/page": join(router, "page.ts"), "velvet/rpc": join(root, "packages/rpc/browser/lib.ts"), "velvet/use": join(root, "packages/use/browser/lib.ts"),
    "velvet/core/wire": join(root, "packages/core/browser/wire.ts") },
  plugins: [{
    name: "installed",
    setup(build) {
      build.onResolve({ filter: /^[^.]/ }, (args) => { const path = moduleOf(args.path); return path === null ? null : { path }; });
      build.onLoad({ filter: /\.velt$/ }, (args) => ({ contents: transform(args.path, readFileSync(args.path, "utf8")), loader: "ts" }));
    },
  }],
});
const script = readFileSync(join(app, "page.js"), "utf8");
for (const word of ["createServerApp", "We have no such book", "readFile"]) if (script.includes(word)) throw new Error(`full: the page's script has the server's "${word}" in it`);

const must = (ok, what) => { if (!ok) throw new Error(`full: step ${step}: ${what}`); };

/** A browser without a script: it keeps its cookies, follows nothing, and says where it comes from. */
class Plain {
  cookies = new Map();
  async ask(path, form = null, from = "/") {
    const headers = { cookie: [...this.cookies].map(([name, value]) => `${name}=${value}`).join("; ") };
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
  must(right.status === 303 && right.to === "/" && plain.cookies.size === 1, `signing in: ${right.status} to ${right.to}, ${plain.cookies.size} cookies`);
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
  must(out.status === 303 && plain.cookies.size === 0, `signing out: ${out.status}, ${plain.cookies.size} cookies left`);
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

const PASSWORD = "correct-horse-battery", BENS = "bens-own-words";
const said = [];
const server = spawn(program, [], { cwd: app, stdio: ["ignore", "pipe", "inherit"], env: { ...process.env, BOOKS_PEOPLE: `ann:${PASSWORD} ben:${BENS}` } });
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
  if (step >= 4) await ownThings(plain, said);
  if (step >= 3) await signingOut(plain, said);
  await withBrowser(app, { path: process.env.BROWSER, flags: process.platform === "linux" ? ["--no-sandbox"] : [] }, async (tab) => {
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
    if (errors.length > 0) throw new Error(`full: step ${step}: the page threw: ${errors.join("; ")}`);
  });
} finally {
  server.kill();
}
console.log(`start: step ${step}: ${said.join("; ")}`);
