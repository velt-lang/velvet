// scripts/web (tool): each component of velvet/headless in a real page (headless/page.tsx), used with the browser's own keys, a mouse and a finger:
// it opens, it closes, its keys do what they are to do, and the focus is where it belongs. The package's own tests show it as lines, and a window
// has its own: neither knows what a page gives a component. usage: node headless.mjs [--breaks]
// --breaks: proves that it can fail, by each line of headless-breaks.txt: <file> | <text> | <its replacement> | <how the step's name begins that has to be red>.
// $COMMON_NODE: the folder with esbuild (scripts/quick.sh tools). $BROWSER: the browser.

import { mkdtempSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join, relative, sep } from "node:path";
import { fileURLToPath } from "node:url";
import { bundle } from "../../common/page/bundle.mjs";
import { transform } from "../../packages/web/browser/transform.mjs";
import { Cannot, until, withBrowser } from "./browser.mjs";

const root = fileURLToPath(new URL("../../", import.meta.url)), here = fileURLToPath(new URL("headless/", import.meta.url));
/** So long a step may take to show what it is to; a break shows that it doesn't, which needs no such patience once all is green. */
const LIMIT = 5000, BROKEN = 1500;
/** The browser's codes of the keys that are pressed. */
const CODES = { ArrowLeft: 37, ArrowUp: 38, ArrowRight: 39, ArrowDown: 40, Home: 36, End: 35, Escape: 27, Tab: 9, Enter: 13, " ": 32 };

/** The page's script, with `change` made in one of its sources; false: there is no such text. */
async function script(outfile, change) {
  let changed = change === undefined;
  const read = (path) => {
    const text = readFileSync(path, "utf8");
    if (change === undefined || relative(root, path).split(sep).join("/") !== change.file || !text.includes(change.text)) return text;
    changed = true;
    return text.replaceAll(change.text, change.instead);
  };
  const files = {
    name: "headless",
    setup(build) {
      build.onResolve({ filter: /^velvet\/headless$/ }, () => ({ path: join(root, "packages/headless/src/lib.velt") }));
      build.onLoad({ filter: /\.(velt|tsx?)$/ }, ({ path }) => ({ contents: /\.(velt|tsx)$/.test(path) ? transform(path, read(path)) : read(path), loader: "ts" }));
    },
  };
  const contents = 'import { start } from "velvet"; import { Page } from "./page"; start(Page, document.getElementById("app"));';
  await bundle({ contents, folder: here, ui: join(root, "packages/web/browser"), outfile, files, endings: [".velt", ".tsx", ".ts"] });
  return changed;
}

/** What a user does, and what is seen then. */
function hands(tab, limit) {
  const it = {
    see: (expression) => tab.evaluate(expression),
    /** `expression` comes to be `wanted`. */
    async is(what, expression, wanted) {
      let seen;
      try {
        await until(what, async () => (seen = JSON.stringify(await tab.evaluate(expression))) === JSON.stringify(wanted), limit);
      } catch {
        throw new Error(`${what}: ${expression} is ${seen}, wanted ${JSON.stringify(wanted)}`);
      }
    },
    async key(key, modifiers = 0) {
      const text = key === "Enter" ? "\r" : key.length === 1 ? key : undefined, code = CODES[key] ?? key.toUpperCase().charCodeAt(0);
      await tab.send("Input.dispatchKeyEvent", { type: text ? "keyDown" : "rawKeyDown", key, text, windowsVirtualKeyCode: code, modifiers });
      await tab.send("Input.dispatchKeyEvent", { type: "keyUp", key, windowsVirtualKeyCode: code, modifiers });
    },
    middle: (id) => tab.evaluate(`(() => { const b = document.getElementById(${JSON.stringify(id)}).getBoundingClientRect(); return { x: b.x + b.width / 2, y: b.y + b.height / 2 }; })()`),
    /** "": where nothing is. */
    place: async (id) => (id === "" ? { x: 700, y: 5 } : await it.middle(id)),
    async over(id) {
      const at = await it.place(id);
      await tab.send("Input.dispatchMouseEvent", { type: "mouseMoved", ...at });
    },
    async click(id) {
      const at = await it.place(id);
      for (const type of ["mouseMoved", "mousePressed", "mouseReleased"]) await tab.send("Input.dispatchMouseEvent", { type, ...at, button: type === "mouseMoved" ? "none" : "left", clickCount: 1 });
    },
    async tap(id) {
      await tab.send("Input.dispatchTouchEvent", { type: "touchStart", touchPoints: [await it.middle(id)] });
      await tab.send("Input.dispatchTouchEvent", { type: "touchEnd", touchPoints: [] });
    },
    /** What the components said since the last time. */
    told: () => "window.told.join()",
    forget: () => tab.evaluate("window.told.length = 0"),
    pass: (ms) => tab.evaluate(`window.clock.pass(${ms})`),
  };
  return it;
}
const FOCUS = "document.activeElement.id", TIPS = '[...document.querySelectorAll("[role=tooltip]")].map((e) => e.id).join()', MENUS = '[...document.querySelectorAll("[role=menu]")].map((e) => e.id).join()';
const has = (id, name) => `document.getElementById("${id}")?.getAttribute("${name}") ?? null`;

const STEPS = {
  "Choice: the arrows move, Enter chooses, a press chooses": async (u) => {
    await u.see('document.getElementById("list").focus()');
    await u.is("the keys begin on the first row", has("list", "aria-activedescendant"), "row-emma");
    await u.key("ArrowDown");
    await u.is("down", has("list", "aria-activedescendant"), "row-persuasion");
    await u.is("nothing is chosen by moving", has("row-persuasion", "aria-selected"), "false");
    await u.key("Enter");
    await u.is("Enter chooses", has("row-persuasion", "aria-selected"), "true");
    await u.click("row-emma");
    await u.is("a press chooses", `[${has("row-emma", "aria-selected")}, ${has("row-persuasion", "aria-selected")}]`, ["true", "false"]);
  },
  "Tabs: one stop for Tab, a press opens, the arrows open and take the focus along, and go round": async (u) => {
    await u.see('document.getElementById("list").focus()');
    await u.key("Tab");
    await u.is("Tab comes to the open one", FOCUS, "tab-said");
    await u.click("tab-about");
    await u.is("its panel alone", '[...document.querySelectorAll("[role=tabpanel]")].map((e) => e.id).join()', "panel-about");
    await u.key("ArrowRight");
    await u.is("the next, with the focus", `[${FOCUS}, ${has("tab-more", "aria-selected")}]`, ["tab-more", "true"]);
    await u.key("ArrowRight");
    await u.is("round", `[${FOCUS}, document.querySelector("[role=tabpanel]").textContent]`, ["tab-said", "what is said"]);
  },
  "Dialog: opens, closes by its button and by Escape, and the focus is back": async (u) => {
    // (The page tells of a dialog's end a moment after the key, so that is waited for too: what it is told twice comes with it.)
    await u.see('window.ends = 0; document.addEventListener("close", () => { window.ends++; }, true)');
    await u.click("ask");
    await u.is("it is open and modal, with the focus in it", `[document.getElementById("dialog").matches(":modal"), ${FOCUS}]`, [true, "keep"]);
    await u.click("keep");
    await u.is("closed by its button", `[document.getElementById("dialog").open, ${FOCUS}, ${u.told()}]`, [false, "ask", "dialog button"]);
    await u.is("the page told of its end", "window.ends", 1);
    await u.key("Enter");
    await u.is("open again", 'document.getElementById("dialog").open', true);
    await u.key("Escape");
    await u.is("closed by Escape, told once", `[document.getElementById("dialog").open, ${FOCUS}, ${u.told()}]`, [false, "ask", "dialog button,dialog escape"]);
    await u.is("the page told of both ends", "window.ends", 2);
    await u.is("nothing was told twice", u.told(), "dialog button,dialog escape");
    await u.key("Enter");
    await u.click("question");
    await u.click("keep");
    await u.is("a press on its words left it open", u.told(), "dialog button,dialog escape,dialog button");
    await u.key("Enter");
    await u.is("open once more", 'document.getElementById("dialog").open', true);
    await u.click("");
    await u.is("closed by a press beside it", `[document.getElementById("dialog").open, ${u.told()}]`, [false, "dialog button,dialog escape,dialog button,dialog outside"]);
  },
  "Disclosure: a press and the keys of its button open and close it": async (u) => {
    await u.click("more");
    await u.is("open", `[${has("more", "aria-expanded")}, document.getElementById("more-panel").hidden]`, ["true", false]);
    await u.key("Enter");
    await u.is("closed by Enter", `[${has("more", "aria-expanded")}, document.getElementById("more-panel").hidden]`, ["false", true]);
    await u.key(" ");
    await u.is("open by a space", has("more", "aria-expanded"), "true");
  },
  "Menu: the keys open it, move, tick, go into the menu in it and back, and choose": async (u) => {
    const at = (what, focus, menus, told) => u.is(what, `[${FOCUS}, ${MENUS}, ${u.told()}]`, [focus, menus, told]);
    await u.see('document.getElementById("things").focus()');
    await u.key("ArrowDown");
    await at("down on its button", "copy", "things-menu", "");
    await u.key("g");
    await at("a letter finds", "grid", "things-menu", "");
    await u.key("Enter");
    await at("a tick stays", "grid", "things-menu", "grid");
    await u.is("and is there", has("grid", "aria-checked"), "true");
    await u.key("ArrowDown");
    await at("down", "share", "things-menu", "grid");
    await u.key("ArrowRight");
    await at("right leads in", "mail", "things-menu,share-menu", "grid");
    await u.key("ArrowLeft");
    await at("left leads back", "share", "things-menu", "grid,share back");
    await u.key("Enter");
    await at("Enter leads in", "mail", "things-menu,share-menu", "grid,share back");
    await u.key("Escape");
    await at("Escape leads back, and out of one alone", "share", "things-menu", "grid,share back,share back");
    await u.forget();
    await u.key("ArrowRight");
    await u.key("End");
    await at("End", "post", "things-menu,share-menu", "");
    await u.key("ArrowRight");
    await at("a key that is not the inner menu's is not the outer one's either", "post", "things-menu,share-menu", "");
    await u.key("Enter");
    await at("what is chosen closes both, and the button has the focus", "things", "", "share chosen,things chosen,post");
  },
  "Menu: a mouse opens it and the menu in it, and a pointer elsewhere closes that": async (u) => {
    await u.click("things");
    await u.is("open, with the keys on none", MENUS, "things-menu");
    await u.click("share");
    await u.is("a press on the item", `[${FOCUS}, ${MENUS}]`, ["mail", "things-menu,share-menu"]);
    await u.over("");
    await u.over("share");
    await u.is("back on the item: it has the focus, and the menu stays", `[${FOCUS}, ${MENUS}]`, ["share", "things-menu,share-menu"]);
    await u.over("copy");
    await u.is("a pointer on another", `[${FOCUS}, ${MENUS}]`, ["copy", "things-menu"]);
    await u.key("Escape");
    await u.is("Escape", `[${FOCUS}, ${MENUS}]`, ["things", ""]);
    await u.key("Enter");
    await u.is("Enter on its button, once", `[${FOCUS}, ${MENUS}]`, ["copy", "things-menu"]);
    await u.key("Tab");
    await u.is("Tab closes it", MENUS, "");
  },
  "Tooltip: a mouse that rests, the next one at once, its words, Escape and a press": async (u) => {
    await u.over("save");
    await u.is("it waits", "window.clock.tasks.length", 1);
    await u.pass(599);
    await u.is("not yet", TIPS, "");
    await u.pass(1);
    await u.is("after a while, and it describes the thing", `[${TIPS}, ${has("save", "aria-describedby")}]`, ["save-tip", "save-tip"]);
    await u.over("print");
    await u.is("the next at once", TIPS, "print-tip");
    await u.over("print-tip");
    await u.pass(5000);
    await u.is("it stays under the pointer", TIPS, "print-tip");
    await u.over("");
    await u.is("off its words it waits to go", `[window.clock.tasks.length, ${TIPS}]`, [1, "print-tip"]);
    await u.pass(120);
    await u.is("and goes", TIPS, "");
    await u.over("print");
    await u.is("soon after, at once", TIPS, "print-tip");
    await u.key("Escape");
    await u.is("Escape, though the focus is elsewhere", TIPS, "");
    await u.over("");
    await u.pass(5000);
    await u.over("save");
    await u.pass(600);
    await u.is("again", TIPS, "save-tip");
    await u.click("save");
    await u.is("a press closes it, and the focus that came by it opens none", `[${FOCUS}, ${TIPS}]`, ["save", ""]);
    await u.over("own");
    await u.is("by the timers of the page", TIPS, "own-tip");
  },
  "Tooltip: a key's focus opens it at once, and it goes with that": async (u) => {
    await u.see('document.getElementById("things").focus()');
    await u.key("Tab");
    await u.is("the first", `[${FOCUS}, ${TIPS}]`, ["save", "save-tip"]);
    await u.key("Tab");
    await u.is("the second", `[${FOCUS}, ${TIPS}]`, ["print", "print-tip"]);
    await u.key("Tab", 8);
    await u.is("back", `[${FOCUS}, ${TIPS}]`, ["save", "save-tip"]);
    await u.key("Tab", 8);
    await u.is("on what has no words", `[${FOCUS}, ${TIPS}]`, ["things", ""]);
  },
  "Tooltip: a finger opens none": async (u) => {
    // (Its press ends what would wait, and its focus is none that shows. That a finger over a thing isn't a pointer that rests is the package's own test.)
    await u.tap("save");
    await u.is("the tap came", FOCUS, "save");
    await u.pass(5000);
    await u.is("nothing waits and none is open", `[window.clock.tasks.length, ${TIPS}]`, [0, ""]);
  },
};

const PAGE = '<!doctype html><meta charset="utf-8"><title>headless</title><link rel="icon" href="data:,"><body><div id="app"></div><script src="page.js"></script>';
/** All steps, each on a page of its own, in a browser of their own: what went wrong, by its name. With a break in the page only the step that has to see it. */
async function run(change) {
  const work = mkdtempSync(join(tmpdir(), "velvet-headless-"));
  try {
    writeFileSync(join(work, "index.html"), PAGE);
    return (await script(join(work, "page.js"), change)) ? await walk(work, change?.step) : ["STALE"];
  } finally {
    rmSync(work, { recursive: true, force: true });
  }
}
async function walk(work, step) {
  const broken = step !== undefined;
  const wrong = [];
  await withBrowser(work, { path: process.env.BROWSER, flags: process.platform === "linux" ? ["--no-sandbox"] : [] }, async (tab) => {
    const errors = [];
    await tab.send("Runtime.enable");
    tab.on("Runtime.exceptionThrown", ({ exceptionDetails: e }) => errors.push((e.exception?.description ?? e.text).split("\n")[0]));
    for (const [name, steps] of Object.entries(STEPS)) {
      if (step !== undefined && !name.startsWith(step)) continue;
      errors.length = 0;
      await tab.send("Emulation.setTouchEmulationEnabled", { enabled: name.includes("finger") });
      await tab.send("Input.dispatchMouseEvent", { type: "mouseMoved", x: 700, y: 5 });
      await tab.send("Page.navigate", { url: `${tab.origin}/?${Object.keys(STEPS).indexOf(name)}` });
      let why = null;
      try {
        await until("the page", () => tab.evaluate(`location.search === "?${Object.keys(STEPS).indexOf(name)}" && document.getElementById("own") !== null`), LIMIT);
        await steps(hands(tab, broken ? BROKEN : LIMIT));
      } catch (e) {
        // (What the page threw before it is a fault all the same.)
        if (e instanceof Cannot && errors.length === 0) {
          console.log(`left out ${name}: ${e.message}`);
          continue;
        }
        why = e.message;
      }
      if (why === null && errors.length === 0) {
        if (!broken) console.log(`ok   ${name}`);
        continue;
      }
      wrong.push(`${name}: ${[why, ...errors].filter((t) => t !== null).join("; ")}`);
    }
  });
  return wrong;
}

const wrong = await run();
for (const w of wrong) console.log(`RED  ${w}`);
let bad = wrong.length;
if (bad === 0 && process.argv[2] === "--breaks") {
  const rows = readFileSync(new URL("headless-breaks.txt", import.meta.url), "utf8").split("\n").filter((l) => l !== "" && !l.startsWith("#")).map((l) => l.split(" | "));
  const next = async () => {
    for (let row = rows.shift(); row !== undefined; row = rows.shift()) {
      const [file, text, instead, step] = row, [seen] = await run({ file, text, instead, step });
      const word = seen === undefined ? "MISSED " : seen === "STALE" ? "STALE  " : "noticed";
      if (word !== "noticed") bad++;
      console.log(`${word} ${file}: ${text.slice(0, 70)}${seen ? ` -> ${seen.slice(0, 160)}` : ""}`);
    }
  };
  // Three browsers side by side.
  await Promise.all([next(), next(), next()]);
}
console.log(bad === 0 ? "headless in a page: green" : `headless in a page: ${bad} red`);
process.exit(bad === 0 ? 0 : 1);
