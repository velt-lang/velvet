// common: runs the common apps in Chromium and says what is red and where. usage: node run.mjs <script of build.mjs> [app …]
//   fresh:    the app starts in an empty page.
//   takeover: a server wrote the page ($SERVER, a program: ../run/server.mjs), and the script makes it alive.
//   written:  only what the server wrote is looked at, without any script.
//   early:    the same as takeover, but what the first steps type, choose and tick is done before the script is there.
//   answered: the same as early, and what the outside answers to the server next comes before the script too.
//   plain:    without the script, for an app that has `<app>.plain` beside its steps: the browser sends its forms by itself and the server writes the
//             page again; where those steps say `start` a second time the script comes and takes over what stands there.
// The apps' server functions (/rpc/…) are answered by the same program, also for a fresh page; without $SERVER an app that calls one is left out.
// $MODES: some of them ("fresh,early"). $BROWSER: the browser. No network: everything comes from this program, at 127.0.0.1.

import { existsSync, readdirSync, readFileSync } from "node:fs";
import { createServer } from "node:http";
import { basename } from "node:path";
import { Cannot, withBrowser } from "../../scripts/web/browser.mjs";
import { faults, steps } from "../run/steps.mjs";
import { startServer } from "../run/server.mjs";

const DEADLINE = 1500;
const [script, ...named] = process.argv.slice(2);
const folder = new URL("../apps/", import.meta.url);
const apps = named.length > 0 ? named : readdirSync(folder).filter((f) => f.endsWith(".steps")).map((f) => basename(f, ".steps"));
const modes = (process.env.MODES ?? (process.env.SERVER ? "fresh,takeover,early,answered" : "fresh")).split(",");
const look = readFileSync(new URL("look.js", import.meta.url)), code = modes.join() === "written" ? "" : readFileSync(script);
const server = process.env.SERVER ? await startServer(process.env.SERVER) : null;
/** Whether an app calls functions of a server. */
const calls = (app) => /from "velvet\/rpc"|from "\.\/lines"/.test(readFileSync(new URL(`${app}.tsx`, folder), "utf8"));

/** What stands before every page of a run: the tree's reader. */
const HEAD = '<!doctype html><meta charset="utf-8"><title>common</title><script src="/look.js"></script>';
/** How the pages that are asked for now are written: "fresh", an empty one; "server", by the server; "held", by the server, and not ended before the run says so. */
let way = "fresh";
/** Ends a page that waits for its script. */
let held = null;
const page = createServer((request, response) => {
  // (An app lies at the same address whichever way it runs, as its links say where they lead.)
  if (request.url.startsWith("/rpc/")) return void passOn(request, response);
  const [, app] = /^\/([^/?]*)/.exec(request.url) ?? [];
  // (How the page is written is the run's to say, and no part of the address: an app sees the address a visitor would have.)
  const mode = way;
  if (app === "apps.js" || app === "look.js") return response.writeHead(200, { "content-type": "text/javascript; charset=utf-8" }).end(app === "apps.js" ? code : look);
  if (!apps.includes(app)) return response.writeHead(404).end();
  const head = HEAD;
  response.writeHead(200, { "content-type": "text/html; charset=utf-8" });
  if (mode === "fresh") return response.end(`${head}<body><div id="app"></div>`);
  response.write(`${head}<body>`);
  // (A page has loaded when it has ended and its scripts have run: a script that is on its way keeps that back.)
  server.page(app, (part) => response.write(part), () => (mode === "held" ? (held = () => response.end()) : response.end()));
});
await new Promise((done) => page.listen(0, "127.0.0.1", done));
/** What browsers call the same in other words, when they write a style out: as Chromium does it. */
const SAME = [["stroke-width: 3px", "stroke-width: 3"], ["outline: medium", "outline: none"]];
/** What the page looks like: its lines, by `ask`. */
const looked = async (ask, expression = "common.look()") => (await ask(expression)).map((line) => SAME.reduce((text, [theirs, ours]) => text.replace(theirs, ours), line));
const origin = `http://127.0.0.1:${page.address().port}`;
server?.known(origin);

/** A call of a server function goes to the server's program as it came, and its answer back as that gave it. */
async function passOn(request, response) {
  if (server === null) return response.writeHead(502).end();
  const body = [];
  for await (const piece of request) body.push(piece);
  const { status, headers, text } = await server.call(`${origin}${request.url}`, request.method, Object.entries(request.headers), Buffer.concat(body).toString());
  // (A page that the server writes again for a form that had something wrong in it: in the same document as every page of this run.)
  const html = headers.some(([name, value]) => name.toLowerCase() === "content-type" && value.startsWith("text/html"));
  const given = headers.filter(([name]) => !["content-length", "transfer-encoding"].includes(name.toLowerCase()));
  response.writeHead(status, given).end(html ? `${HEAD}<body>${text}` : text);
}

/** What something else does to a server's page before its script is there ($CHANGE names one); each runs in the page, with the app's element. */
const CHANGES = {
  // A translator: each text in two elements of its own, the text as it was.
  wrapped: (app) => {
    const walk = document.createTreeWalker(app, NodeFilter.SHOW_TEXT), texts = [];
    while (walk.nextNode()) if (walk.currentNode.data.trim() !== "" && !walk.currentNode.parentNode.closest("textarea, script, style, title, option")) texts.push(walk.currentNode);
    for (const t of texts) {
      const [outer, inner] = [document.createElement("font"), document.createElement("font")];
      t.replaceWith(outer);
      outer.append(inner);
      inner.append(t);
    }
  },
  // A translator as the best known one is: each text is taken OUT of the page, and a new one with the same letters stands in two elements in its place.
  replaced: (app) => {
    const walk = document.createTreeWalker(app, NodeFilter.SHOW_TEXT), texts = [];
    while (walk.nextNode()) if (walk.currentNode.data.trim() !== "" && !walk.currentNode.parentNode.closest("textarea, script, style, title, option")) texts.push(walk.currentNode);
    for (const t of texts) {
      const [outer, inner] = [document.createElement("font"), document.createElement("font")];
      inner.append(document.createTextNode(t.data));
      outer.append(inner);
      t.replaceWith(outer);
    }
  },
  // The same translator, which stays: every text that comes into the page later is taken out and put anew as well. `translations` counts them.
  following: (app) => {
    globalThis.translations = 0;
    const put = (t) => {
      if (!t.isConnected || t.data.trim() === "" || t.parentNode.localName === "font" || t.parentNode.closest("textarea, script, style, title, option")) return;
      const [outer, inner] = [document.createElement("font"), document.createElement("font")];
      inner.append(document.createTextNode(t.data));
      outer.append(inner);
      t.replaceWith(outer);
      globalThis.translations++;
    };
    const all = (root) => {
      const walk = document.createTreeWalker(root, NodeFilter.SHOW_TEXT), texts = [];
      while (walk.nextNode()) texts.push(walk.currentNode);
      texts.forEach(put);
    };
    all(app);
    new MutationObserver((records) => {
      for (const { addedNodes } of records) for (const n of addedNodes) if (n.nodeType === 3) put(n); else if (n.nodeType === 1) all(n);
    }).observe(app, { subtree: true, childList: true });
  },
  // A translator that has translated.
  translated: (app) => {
    const walk = document.createTreeWalker(app, NodeFilter.SHOW_TEXT);
    while (walk.nextNode()) if (walk.currentNode.data.trim() !== "" && !walk.currentNode.parentNode.closest("textarea, script, style, title")) walk.currentNode.data = walk.currentNode.data.toUpperCase();
  },
  // An extension that marks what it has seen.
  marked: (app) => {
    for (const e of app.querySelectorAll("*")) e.setAttribute("data-seen-by-extension", "1");
  },
  // An extension that puts an element of its own into the page: first and last in the app, and in the first element of it.
  added: (app) => {
    const make = () => Object.assign(document.createElement("div"), { className: "of-an-extension" });
    app.prepend(make());
    app.append(make());
    app.querySelector(":scope > :not(.of-an-extension)")?.append(make());
  },
  // A proxy that adds a script to every page.
  script: (app) => {
    for (const to of [document.head, document.body]) to.append(Object.assign(document.createElement("script"), { text: "window.ofAProxy = 1" }));
  },
  // A proxy that takes the comments out of a page to make it smaller.
  bare: (app) => {
    const walk = document.createTreeWalker(app, NodeFilter.SHOW_COMMENT), all = [];
    while (walk.nextNode()) all.push(walk.currentNode);
    for (const c of all) c.remove();
  },
  // A proxy that lays a page out anew: a line's end and blanks between the elements.
  spaced: (app) => {
    for (const e of app.querySelectorAll("*")) if (!e.closest("pre, textarea, select, svg")) e.before("\n  ");
  },
};

const answers = ({ verb }) => verb === "answer" || verb === "refuse";
let red = 0, green = 0, left = 0;
await withBrowser(".", { path: process.env.BROWSER, flags: process.platform === "linux" ? ["--no-sandbox"] : [] }, async (tab) => {
  const heard = [];
  await tab.send("Runtime.enable");
  await tab.send("Page.enable");
  tab.on("Runtime.exceptionThrown", ({ exceptionDetails: e }) => heard.push((e.exception?.description ?? e.text).split("\n")[0]));
  tab.on("Runtime.consoleAPICalled", ({ args }) => heard.push(args.map((a) => (a.value ?? a.description ?? "").toString().split("\n")[0]).join(" ")));
  /** A value of the page's; what it throws is thrown here. */
  const ask = async (expression) => {
    const { result, exceptionDetails: e } = await tab.send("Runtime.evaluate", { expression, returnByValue: true, awaitPromise: true });
    if (e) throw new Error((e.exception?.description ?? e.text).split("\n")[0]);
    return result.value;
  };
  for (const app of apps) {
    const file = `common/apps/${app}.steps`, all = steps(readFileSync(new URL(`${app}.steps`, folder), "utf8"), file);
    if (server === null && calls(app)) {
      console.log(`left out page ${app}: it calls a server, and none was started`);
      continue;
    }
    for (const mode of modes) {
      heard.length = 0;
      server?.forget();
      // (What was wrong before something that can't be tried here is wrong all the same, and what the page said too.)
      const begun = Date.now(), found = [], stopped = (e) => (!(e instanceof Cannot) ? [...found, `${file}: ${e.message}`] : found.length + heard.length === 0 ? e : [...found, ...heard.map((l) => `    the page said: ${l}`), `    and from there on: ${e.message}`]);
      const wrong = await (mode === "plain" ? plain(tab, ask, app, heard, found) : one(tab, ask, app, mode, all, heard, file, found)).catch(stopped);
      if (wrong === null) continue;
      if (wrong instanceof Cannot) {
        left++;
        console.log(`left out page ${app} ${mode}: ${wrong.message}`);
        continue;
      }
      if (wrong.length === 0) green++;
      else red++;
      console.log(`${wrong.length === 0 ? "ok  " : "RED "} page ${app} ${mode} ${Date.now() - begun} ms`);
      for (const line of wrong) console.log(line);
    }
  }
});
page.close();
server?.stop();
console.log(`page: ${green} green, ${red} red${left > 0 ? `, ${left} left out` : ""}`);
process.exit(red === 0 ? 0 : 1);

/** Whether a step can be done in a page without its script, and is still there when that comes. `answered`: with what only the server hears. */
function early(step, tree, answered = false) {
  const ticks = (id) => tree.some((l) => l.trimStart().startsWith(`input#${id} `) && /type="(checkbox|radio)"/.test(l));
  return step.deeds.every((d) => d.verb === "type" || d.verb === "pick" || (d.verb === "press" && ticks(d.id)) || (answered && (answers(d) || d.verb === "mark")));
}

/** Runs one app; the lines that say what is wrong, null when this mode has nothing to do. */
async function one(tab, ask, app, mode, all, heard, file, wrong) {
  let from = 1;
  if (mode === "early") {
    while (from < all.length && early(all[from], all[0].tree)) from++;
    if (from === 1) return null;
  }
  // (Without an answer among them it would be `early` once more.)
  if (mode === "answered") {
    while (from < all.length && early(all[from], all[0].tree, true)) from++;
    if (!all.slice(1, from).some((step) => step.deeds.some(answers))) return null;
  }
  held = null;
  way = mode === "fresh" ? "fresh" : mode === "answered" ? "held" : "server";
  await tab.send("Page.navigate", { url: `${origin}/${app}` });
  await until(() => ask(`location.pathname.endsWith("/${app}") && globalThis.common !== undefined && document.getElementById("app") !== null ? 1 : 0`));
  const tell = (step, lines) => { if (lines.length > 0) wrong.push(`${file}:${step.at}: ${step.words}`, ...lines); };
  if (mode !== "fresh") {
    await until(() => ask(`common.look().length`));
    tell(all[0], faults({ ...all[0], said: [] }, await looked(ask), [], ""));
    if (mode === "written") {
      const said = server.said(app), wanted = all[0].said.filter((s) => ">?~&".includes(s.sign)).map((s) => s.line);
      if (said.join("\n") !== wanted.join("\n")) tell(all[0], [`    said:   ${said.join(" / ") || "nothing"}`, `    wanted: ${wanted.join(" / ") || "nothing"}`]);
    }
    if (wrong.length > 0) return ["  what the server wrote:", ...wrong];
    if (mode === "written") return wrong;
    if (mode === "changed") await ask(`(${CHANGES[process.env.CHANGE]})(document.getElementById("app")); 0`);
    for (const step of all.slice(1, from)) for (const deed of step.deeds) {
      if (deed.verb === "mark") await ask(`common.mark(${JSON.stringify(deed.id)}); 0`);
      else if (!answers(deed)) await act(tab, ask, deed);
      else await arrives(ask, () => { if (!server.answer(app, deed)) throw new Error(`nobody waits for ${deed.id}`); });
    }
    await ask("common.note()");
  }
  for (const [i, step] of all.entries()) {
    if (i > 0 && i < from) continue;
    await perform(tab, ask, step, app);
    if (i === 0) held?.();
    if (step.tree !== null) {
      const want = i === 0 ? all[from - 1] : step;
      // (What a server began it asks for itself, also later: for what is late in something that came late.)
      const signs = mode !== "fresh" ? ">+~&" : ">+?~&";
      // The condition, then once more after everything that was asked for has run: nothing may follow.
      await until(async () => (await looked(ask)).join("\n") === want.tree.join("\n"), false);
      await ask("new Promise((done) => setTimeout(done, 0))");
      const seen = await looked(ask), said = await ask("taken()");
      tell(want, faults(i === 0 && from > 1 ? { ...want, said: [], last: said.at(-1) ?? null } : want, seen, said, signs));
      if (mode !== "fresh" && mode !== "changed" && i === 0) {
        const lost = await ask("common.lost()");
        if (lost > 0 && app !== "faults") tell(step, [`    ${lost} of the server's elements were made anew`]);
      }
    }
    if (step.deeds[0].verb === "kept" && !(await ask(`common.kept(${JSON.stringify(step.deeds[0].id)})`))) tell(step, ["    it is another element than the marked one"]);
    if (mode === "changed" || mode === "later") {
      // Whoever types into a field goes on typing there, whatever is made anew around it.
      const [{ verb, id }] = step.deeds;
      if (step.deeds.length === 1 && verb === "type" && !(await ask(`document.activeElement?.id === ${JSON.stringify(id)}`))) tell(step, [`    #${id} was typed into and has the focus no longer`]);
      // A translator and the page don't go on at each other: nothing wrapped in what is wrapped, and no more texts taken than a page has.
      if (await ask(`document.querySelector("font font font") !== null || (globalThis.translations ?? 0) > 5000`)) tell(step, ["    the page and what changes it go on at each other: it grows"]);
    }
    // After a step that went wrong the next ones say little.
    if (wrong.length > 0) break;
    // (A page that is alive already, and then changed: what a translator does when somebody asks it to.)
    if (mode === "later" && i === 0) await ask(`(${CHANGES[process.env.CHANGE]})(document.getElementById("app")); 0`);
  }
  if (await ask("globalThis.bad !== undefined")) wrong.push(`${file}: somebody else's text ran as a script`);
  const told = heard.filter((l) => mode !== "changed" || !l.startsWith("takeover: "));
  if (mode === "changed" && heard.length - told.length > 1) wrong.push(`    the page said ${heard.length - told.length} times what it found instead`);
  if (told.length > 0) wrong.push("  the page said:", ...told.slice(0, 5).map((l) => `    ${l}`));
  return wrong;
}

/**
 * Runs the steps of `<app>.plain` without the page's script; null when the app has none, or no server writes its page. Each step is done with the browser's own
 * events, and is over when its tree stands there, in whatever document the browser is by then. A second `start` brings the script, which has to take over what
 * stands there without making one element anew.
 */
async function plain(tab, ask, app, heard, wrong) {
  const source = new URL(`${app}.plain`, folder), file = `common/apps/${app}.plain`;
  if (server === null || !existsSync(source)) return null;
  const all = steps(readFileSync(source, "utf8"), file);
  way = "server";
  await tab.send("Page.navigate", { url: `${origin}/${app}` });
  for (const [i, step] of all.entries()) {
    const [{ verb }] = step.deeds;
    if (i > 0 && verb === "start") {
      await ask("common.note()");
      await ask(`common.script("/apps.js").then(() => { globalThis.stop = start(apps.${app}, document.getElementById("app")); })`);
    } else if (i > 0) {
      for (const deed of step.deeds) await act(tab, ask, deed);
    }
    if (step.tree === null) continue;
    // (While the browser is on its way to another document, asking fails: that is "not yet".)
    const seen = () => looked(ask, "globalThis.common && document.getElementById('app') ? common.look() : []");
    await until(async () => (await seen()).join("\n") === step.tree.join("\n"), false);
    const lines = faults({ ...step, said: [] }, await seen(), [], "");
    if (lines.length > 0) wrong.push(`${file}:${step.at}: ${step.words}`, ...lines, `    the browser is at ${await ask("location.pathname + location.search").catch(() => "no page")}, which says: ${(await ask("document.body.innerText.slice(0, 200)").catch(() => "")).replace(/\s+/g, " ")}`);
    if (i > 0 && verb === "start" && (await ask("common.lost()")) > 0) wrong.push(`${file}:${step.at}: ${step.words}`, `    ${await ask("common.lost()")} of the server's elements were made anew`);
    if (wrong.length > 0) break;
  }
  if (heard.length > 0) wrong.push("  the page said:", ...heard.slice(0, 5).map((l) => `    ${l}`));
  return wrong;
}

/** Until the page has read what the server writes after `answer`. */
async function arrives(ask, answer) {
  const scripts = await ask("document.scripts.length");
  answer();
  await until(() => ask(`document.scripts.length > ${scripts}`));
}

async function perform(tab, ask, step, app) {
  const [{ verb, id }] = step.deeds;
  if (verb === "start") return ask(`(globalThis.apps ? Promise.resolve() : common.script("/apps.js")).then(() => { globalThis.stop = start(apps.${app}, document.getElementById("app")); })`);
  if (verb === "end") return ask("stop(); 0");
  if (verb === "mark") return ask(`common.mark(${JSON.stringify(id)}); 0`);
  if (verb === "kept") return;
  const outside = step.deeds.filter((d) => d.verb === "answer" || d.verb === "refuse"), inside = step.deeds.filter((d) => !outside.includes(d));
  if (inside.length === 1 && outside.length === 0) return act(tab, ask, inside[0]);
  // All at once, with nothing shown between them.
  const calls = [];
  for (const d of step.deeds) {
    if (inside.includes(d)) calls.push(`common.act(${JSON.stringify(d)})`);
    // Whoever asked: the page, or the server that is still writing it.
    else if (!server?.answer(app, d)) calls.push(`${d.verb}(${JSON.stringify(d.id)}, ${JSON.stringify(d.text)})`);
  }
  await ask(`${calls.join(";")}; 0`);
}

/** One step as a person does it, with the browser's own events. */
async function act(tab, ask, deed) {
  const { verb, id, text } = deed, name = JSON.stringify(id);
  if (verb === "pick" || verb === "leave") return ask(`common.act(${JSON.stringify(deed)})`);
  if (verb === "press") {
    const at = await ask(`common.where(${name})`);
    if (at === null) throw new Error(`#${id} can't be pressed: something is over it`);
    for (const type of ["mousePressed", "mouseReleased"]) await tab.send("Input.dispatchMouseEvent", { type, ...at, button: "left", clickCount: 1 });
    return;
  }
  await ask(`common.choose(${name})`);
  const key = async (name, code, text) => {
    await tab.send("Input.dispatchKeyEvent", { type: "keyDown", key: name, code: name, windowsVirtualKeyCode: code, text });
    await tab.send("Input.dispatchKeyEvent", { type: "keyUp", key: name, code: name, windowsVirtualKeyCode: code });
  };
  if (verb === "enter") return key("Enter", 13, "\r");
  if (text === "") return key("Backspace", 8);
  await tab.send("Input.insertText", { text });
}

/** Asks until the answer is something, for at most `DEADLINE` ms; then an error, or with `must` false nothing. */
async function until(what, must = true) {
  for (const end = Date.now() + DEADLINE; Date.now() < end;) {
    if (await what().catch(() => null)) return;
    await new Promise((done) => setTimeout(done, 5));
  }
  if (must) throw new Error("the page isn't there");
}
