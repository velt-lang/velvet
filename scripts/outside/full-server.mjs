// scripts/outside (tool): step 6 of docs/full-stack.md, the app on a server: a release build with the files that go along and nothing else, behind a server that has
// the certificate. usage: node full-server.mjs <that folder> <its port on this machine> <folder with cert.pem and key.pem>
// The server before it is a few lines of Node that do what the page's Caddyfile asks for: HTTPS outside, the address of who asks in X-Forwarded-For, whatever
// that one said of itself. The program has the shelf's brake in it, as the guide's second part says it, so that whose address counts can be seen from outside.

import { spawn } from "node:child_process";
import { readFileSync } from "node:fs";
import { request as ask } from "node:http";
import { createServer } from "node:https";
import { networkInterfaces } from "node:os";
import { join, resolve } from "node:path";
import { createInterface } from "node:readline";
import { until, withBrowser } from "../web/browser.mjs";

const folder = resolve(process.argv[2]), port = Number(process.argv[3]), keys = resolve(process.argv[4]);
const LIMIT = 20000, PASSWORD = "correct-horse-battery", KEY = "k".repeat(64);
const must = (ok, what) => { if (!ok) throw new Error(`full: step 6: on a server: ${what}`); };
// (The certificate is the trial's own: nobody has signed it.)
process.env.NODE_TLS_REJECT_UNAUTHORIZED = "0";
process.removeAllListeners("warning");

/** Who asks says by this header where from: every caller of the trial is this machine. */
const PLACE = "x-trial-place";
const before = createServer({ cert: readFileSync(join(keys, "cert.pem")), key: readFileSync(join(keys, "key.pem")) }, (from, to) => {
  const headers = { ...from.headers, "x-forwarded-for": from.headers[PLACE] ?? "192.0.2.1" };
  const on = ask({ host: "127.0.0.1", port, method: from.method, path: from.url, headers }, (answer) => { to.writeHead(answer.statusCode, answer.rawHeaders); answer.pipe(to); });
  on.on("error", () => to.writeHead(502).end());
  from.pipe(on);
});
await new Promise((done) => before.listen(0, "127.0.0.1", done));
const at = `https://localhost:${before.address().port}`;

let server = null;
/** The program with these surroundings and no others; its first word, or what it ended with. */
function starts(env) {
  return new Promise((done, failed) => {
    server = spawn(join(folder, "books"), [], { cwd: folder, stdio: ["ignore", "pipe", "pipe"], env });
    let says = "";
    server.stderr.on("data", (text) => { says += text; });
    server.once("error", failed);
    server.once("close", (code) => done({ code, says }));
    createInterface({ input: server.stdout }).once("line", (line) => done({ code: null, says: line }));
    setTimeout(() => failed(new Error("full: step 6: the program said nothing")), LIMIT).unref();
  });
}
const sends = (path, form, more = {}) => fetch(`${at}${path}`, { method: "POST", redirect: "manual", body: new URLSearchParams(form).toString(), headers: { "content-type": "application/x-www-form-urlencoded", origin: at, "sec-fetch-site": "same-origin", ...more } });
const said = [];
try {
  const surroundings = { BOOKS_KNOWN: at, BOOKS_PROXIES: "1", BOOKS_PEOPLE: `ann:${PASSWORD}` };
  const without = await starts(surroundings);
  must(without.code === 1 && without.says.includes("BOOKS_KEY isn't said"), `without a key it started, or didn't say why not: ${JSON.stringify(without)}`);
  const started = await starts({ ...surroundings, BOOKS_KEY: KEY });
  must(started.code === null && started.says.includes(at), `it didn't start: ${JSON.stringify(started)}`);
  said.push("without a key it doesn't start");

  const page = await fetch(at);
  must(page.status === 200 && (await fetch(`${at}/books.css`)).status === 200 && (await fetch(`${at}/page.js`)).status === 200, "the page, its stylesheet or its script isn't there");
  for (const { address, family } of Object.values(networkInterfaces()).flat().filter(({ internal }) => !internal)) {
    if (family === "IPv4") must(await fetch(`http://${address}:${port}/`, { signal: AbortSignal.timeout(2000) }).then(() => false, () => true), `the program answers at ${address}, past the server before it`);
  }
  const right = await sends("/rpc/people/sign-in", { name: "ann", password: PASSWORD });
  const cookie = right.headers.get("set-cookie") ?? "";
  must(right.status === 303 && cookie.startsWith("__Host-") && /; Secure/.test(cookie) && /; HttpOnly/.test(cookie), `signing in over https: ${right.status} ${cookie}`);
  const elsewhere = await sends("/rpc/people/sign-in", { name: "ann", password: PASSWORD }, { origin: `http://127.0.0.1:${port}`, "sec-fetch-site": "cross-site" });
  must(elsewhere.status === 403, `a form from another address than the one that is known: ${elsewhere.status}`);
  said.push("the page over https from the files that went along, a cookie for https alone, no form from another address");

  // Somebody misses until they have to wait, and writes other addresses into the request: it is still them. Somebody elsewhere isn't kept waiting.
  let last = 0;
  for (let i = 0; i < 10 && last !== 429; i++) last = (await sends("/rpc/people/sign-in", { name: "ann", password: `guess ${i}` }, { [PLACE]: "198.51.100.7", "x-forwarded-for": `203.0.113.${i}` })).status;
  must(last === 429, `ten wrong passwords from one place, and none had to wait: ${last}`);
  const other = await sends("/rpc/people/sign-in", { name: "ann", password: PASSWORD }, { [PLACE]: "198.51.100.8" });
  must(other.status === 303, `somebody elsewhere has to wait as well: ${other.status}`);
  said.push("whose address counts is the one that the server before it saw");

  await withBrowser(folder, { path: process.env.BROWSER, flags: ["--ignore-certificate-errors", ...(process.platform === "linux" ? ["--no-sandbox"] : [])] }, async (tab) => {
    const wait = (what, expression) => until(what, () => tab.evaluate(expression), LIMIT);
    const fill = async (selector, text) => { await tab.evaluate(`document.querySelector("${selector}").focus()`); await tab.send("Input.insertText", { text }); };
    await tab.send("Page.enable");
    await tab.send("Page.navigate", { url: `${at}/sign-in` });
    await wait("the page for signing in", 'document.readyState === "complete" && document.querySelector("#enter") !== null');
    await fill("#name", "ann");
    await fill("#password", PASSWORD);
    await tab.evaluate('document.querySelector("#enter").click()');
    await wait("ann's page", 'document.readyState === "complete" && document.querySelector("#send") !== null');
    await fill("#title", "Emma");
    await tab.evaluate('window.mark = 1; document.querySelector("#send").click()');
    await wait("her book in the list, in place", 'window.mark === 1 && document.querySelector("#books a")?.textContent === "Emma"');
  });
  said.push("in a browser: signed in, and a book added in place");
} finally {
  if (server !== null && server.exitCode === null) server.kill();
  before.close();
}
console.log(`start: step 6, on a server: ${said.join("; ")}`);
process.exit(0);
