// web: shelf-walk.mjs <the built program of apps/shelf> [a folder with its files and the page's script]: starts it and walks through it in a browser.
// Without the folder the browser's scripts are off, so every step is a form that the browser sends by itself: signing in, a book added, a wrong one, finding,
// lending, taking back, signing out; $SHELF_FILES may name the folder with the stylesheet then. With it the page has its script (shelf-walk-scripted.mjs). Started by shelf-walk.sh.

import { spawn } from "node:child_process";
import { createServer } from "node:net";
import { fileURLToPath } from "node:url";
import { until, withBrowser } from "./browser.mjs";
import { scripted } from "./shelf-walk-scripted.mjs";

const [program, files] = process.argv.slice(2);
const said = [];
const check = (what, ok) => { said.push(`${ok ? "ok  " : "RED "} ${what}`); };
const text = (value) => JSON.stringify(value);

/** A port that was free a moment ago: the program is told its port, as its address outside follows from it. */
const freePort = () => new Promise((resolve, reject) => {
  const probe = createServer();
  probe.on("error", reject);
  probe.listen(0, "127.0.0.1", () => { const { port } = probe.address(); probe.close(() => resolve(port)); });
});

async function walk(tab, at) {
  let loads = 0;
  const statuses = [];
  const sheets = [];
  tab.on("Page.loadEventFired", () => { loads += 1; });
  tab.on("Network.responseReceived", ({ type, response }) => {
    if (type === "Document") statuses.push(response.status);
    if (type === "Stylesheet") sheets.push(`${response.status} ${response.mimeType} ${new URL(response.url).pathname}`);
  });
  await tab.send("Page.enable");
  await tab.send("Network.enable");
  /** Does it, and waits for the page that follows. */
  const then = async (act) => { const before = loads; await act(); await until("the next page", () => loads > before, 20000); };
  const go = (path) => then(() => tab.send("Page.navigate", { url: `${at}${path}` }));
  const fill = (selector, value) => tab.evaluate(`document.querySelector(${text(selector)}).value = ${text(value)}`);
  const press = (selector) => then(() => tab.evaluate(`document.querySelector(${text(selector)}).click()`));
  const shown = (selector) => tab.evaluate(`document.querySelector(${text(selector)})?.textContent ?? ""`);
  const value = (selector) => tab.evaluate(`document.querySelector(${text(selector)}).value`);
  const count = (selector) => tab.evaluate(`document.querySelectorAll(${text(selector)}).length`);
  const url = () => tab.evaluate("location.href");

  await go("/");
  check("a stranger is led to signing in", (await url()) === `${at}/sign-in`);
  check("  the page has its stylesheet, a file as it is", sheets.join() === "200 text/css /shelf.css" && (await tab.evaluate("getComputedStyle(document.querySelector('main')).maxWidth")) === "640px");

  await fill("#name", "ann");
  await fill("#password", "not-her-secret");
  await press("#enter");
  check("a wrong password: the page again with 403", statuses.at(-1) === 403 && (await url()).endsWith("/rpc/people/sign-in?from=%2Fsign-in"));
  check("  with one sentence", (await shown("#sign-in-error")) === "The name or the password isn't right.");
  check("  the name is there again, the password isn't", (await value("#name")) === "ann" && (await value("#password")) === "");
  check("  nothing of the password in the page", !(await tab.evaluate("document.documentElement.outerHTML")).includes("not-her-secret"));

  await fill("#password", "anns-secret");
  await press("#enter");
  check("the right one leads to the shelf (303 followed)", (await url()) === `${at}/` && (await shown("#who")) === "ann");
  const { cookies } = await tab.send("Network.getCookies", { urls: [at] });
  // (Two: the session, and what this browser is known by at its next signing in.)
  // (By http on one's own machine they can't be `Secure`, or Safari would keep none: velvet/session.)
  check(`  the cookies are HttpOnly, SameSite=Lax${safe ? ", Secure" : ", and by http not Secure"}`, cookies.map((cookie) => cookie.name).sort().join() === (safe ? "__Host-known,__Host-session" : "known,session") &&
    cookies.every((cookie) => cookie.httpOnly && cookie.secure === safe && cookie.sameSite === "Lax"));

  const hostile = "\"><script>document.title=\"got in\"</script><img src=x onerror=\"document.title=1\">";
  await fill("#title", hostile);
  await fill("#year", "2001");
  await press("#add-book");
  check("a book is added and the list is shown", (await url()) === `${at}/` && (await shown("#books")).includes(hostile));
  check("  what was typed is a text: no element of it", (await count("#books script, #books img")) === 0 && (await tab.evaluate("document.title")) === "");

  await fill("#title", "   ");
  await fill("#year", "2500");
  await press("#add-book");
  check("a book that is wrong: the page again with 422", statuses.at(-1) === 422);
  check("  what is wrong stands beside each field", (await shown("#title-wrong")) === "A book has a title." && (await shown("#year-wrong")).trim().startsWith("A year from 1 to 2100."));
  check("  the year that was typed is there again", (await value("#year")) === "2500");
  // Mended on the page that was written again, which stands at the function's address, and sent once more.
  await fill("#title", "Mended");
  await fill("#year", "2002");
  await press("#add-book");
  check("  mended and sent again from that page: back on the shelf, with the book", (await url()) === `${at}/` && (await shown("#books")).includes("Mended"));

  await go("/");
  await fill("#q", "%");
  await press("#find button");
  check("a filter of % finds no book", (await count("#books li")) === 0 && (await url()).includes("q=%25"));

  await go("/");
  await fill("#books li input[name=to]", "carl");
  await press("#books li button");
  check("lending to nobody: the page again, said on it", statuses.at(-1) === 422 && (await shown("#lend-error")).trim() === "Nobody else here has that name.");
  await go("/");
  await fill("#books li input[name=to]", "ben");
  await press("#books li button");
  check("lending to ben: back on the shelf, and it says with whom", (await url()) === `${at}/` && (await shown("#books")).includes("(with ben)"));
  await press("#books li button");
  check("taken back", (await url()) === `${at}/` && !(await shown("#books")).includes("(with ben)"));

  await press("#sign-out button");
  check("signed out: led to signing in", (await url()) === `${at}/sign-in`);
  await go("/");
  check("  and the shelf is nobody's again", (await url()) === `${at}/sign-in`);
}

const port = await freePort();
// $SHELF_HTTPS: as a shelf that others reach, by https, which WebKit's driver hands on (webkit.mjs). Without it, on one's own machine.
const safe = (process.env.SHELF_HTTPS ?? "") !== "";
if (safe && process.env.BROWSER !== "webkit") throw new Error("shelf-walk: $SHELF_HTTPS goes with BROWSER=webkit alone: its driver has the certificate");
const at = `${safe ? "https" : "http"}://localhost:${port}`;
const server = spawn(program, [], {
  stdio: ["ignore", "inherit", "inherit"],
  env: { ...process.env, SHELF_PORT: String(port), SHELF_KNOWN: at, SHELF_PEOPLE: "ann:anns-secret ben:bens-secret", SHELF_FILES: files ?? process.env.SHELF_FILES ?? fileURLToPath(new URL("../../apps/shelf/public", import.meta.url)), VELT_THREADS: process.env.WORKERS ?? "4" },
});
let failed = null;
try {
  await until("the shelf to listen", () => fetch(`http://localhost:${port}/sign-in`).then((answer) => answer.ok), 60000);
  await withBrowser(".", { path: process.env.BROWSER, flags: process.platform === "linux" ? ["--no-sandbox"] : [], scripts: files !== undefined }, (tab) => (files ? scripted(tab, at, check) : walk(tab, at)));
} catch (error) {
  failed = error;
} finally {
  if (server.pid > 1 && server.exitCode === null) server.kill();
}
console.log(said.join("\n"));
if (failed) console.error(String(failed).slice(0, 600));
process.exit(failed || said.some((line) => line.startsWith("RED")) ? 1 : 0);
