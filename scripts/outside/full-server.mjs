// scripts/outside (tool): step 6 of docs/full-stack.md, the app on a server: a folder with the program and the files that go along, behind a server that has the
// certificate. usage: node full-server.mjs <that folder> <its port on this machine> <folder with cert.pem and key.pem> <written|braked> <the step's deploy folder>
// "written": the step's own files. "braked": with the shelf's brake, as the second part says it, so that whose address counts can be seen from outside.
// The server before it is a few lines of Node that do what the page's Caddyfile asks for: HTTPS outside, the address of who asks in X-Forwarded-For, whatever
// that one said of itself. The surroundings are those of the step's service and its settings, with this address and a key in them.

import { spawn } from "node:child_process";
import { readFileSync, renameSync } from "node:fs";
import { request as ask } from "node:http";
import { createServer } from "node:https";
import { networkInterfaces } from "node:os";
import { join, resolve } from "node:path";
import { createInterface } from "node:readline";
import { until, withBrowser } from "../web/browser.mjs";

const folder = resolve(process.argv[2]), port = Number(process.argv[3]), keys = resolve(process.argv[4]), way = process.argv[5], deploy = resolve(process.argv[6]);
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
/** The lines NAME=value of a file, as systemd reads them. */
const lines = (text) => Object.fromEntries(text.split("\n").map((line) => /^([A-Z_]+)=(.*)$/.exec(line)).filter(Boolean).map(([, name, value]) => [name, value]));
const settings = lines(readFileSync(join(deploy, "books.env"), "utf8"));
const service = lines(readFileSync(join(deploy, "books.service"), "utf8").replaceAll(/^Environment=/gm, ""));
const said = [];

/** The settings as they come don't start it, nor does one that is missing or wrong: each is said by its name. */
async function halfSetUp(right) {
  const refused = async (what, env, name) => {
    const { code, says } = await starts(env);
    must(code === 1 && says.includes(name), `${what}: it started, or didn't say why not: ${code} ${says}`);
  };
  await refused("the settings as they come", { ...service, ...settings }, "BOOKS_KEY isn't said");
  must(settings.BOOKS_PEOPLE === "", `the settings as they come let somebody in: ${settings.BOOKS_PEOPLE}`);
  await refused("no settings at all", service, "BOOKS_KNOWN is");
  for (const name of ["BOOKS_KNOWN", "BOOKS_KEY", "BOOKS_PROXIES"]) {
    const { [name]: _, ...others } = right;
    await refused(`without ${name}`, others, name);
  }
  for (const known of ["http://books.example.org", `${at}/`, `${at}/books`, "https://", "books.example.org"]) await refused(`known as ${known}`, { ...right, BOOKS_KNOWN: known }, "BOOKS_KNOWN is");
  await refused("a short key", { ...right, BOOKS_KEY: "k".repeat(31) }, "BOOKS_KEY isn't said");
  // (An address with https is a server's, also where the service doesn't say so.)
  await refused("no service and no key", { BOOKS_KNOWN: at }, "BOOKS_KEY isn't said");
  said.push("without one of its settings, or with a wrong one, it doesn't start");
}

async function fromOutside() {
  const page = await fetch(at);
  must(page.status === 200 && (await fetch(`${at}/books.css`)).status === 200, "the page or its stylesheet isn't there");
  for (const { address, family } of Object.values(networkInterfaces()).flat().filter(({ internal }) => !internal)) {
    if (family === "IPv4") must(await fetch(`http://${address}:${port}/`, { signal: AbortSignal.timeout(2000) }).then(() => false, () => true), `the program answers at ${address}, past the server before it`);
  }
  const right = await sends("/rpc/people/sign-in", { name: "ann", password: PASSWORD });
  const cookie = right.headers.get("set-cookie") ?? "";
  must(right.status === 303 && cookie.startsWith("__Host-") && /; Secure/.test(cookie) && /; HttpOnly/.test(cookie), `signing in over https: ${right.status} ${cookie}`);
  const elsewhere = await sends("/rpc/people/sign-in", { name: "ann", password: PASSWORD }, { origin: `http://127.0.0.1:${port}`, "sec-fetch-site": "cross-site" });
  must(elsewhere.status === 403, `a form from another address than the one that is known: ${elsewhere.status}`);
  said.push("over https the page and its stylesheet, a cookie for https alone, no form from another address");
  return await page.text();
}

/** Somebody misses until they have to wait, and writes other addresses into the request: it is still them. Somebody elsewhere isn't kept waiting. */
async function whoseAddress() {
  let last = 0;
  for (let i = 0; i < 10 && last !== 429; i++) last = (await sends("/rpc/people/sign-in", { name: "ann", password: `guess ${i}` }, { [PLACE]: "198.51.100.7", "x-forwarded-for": `203.0.113.${i}` })).status;
  must(last === 429, `ten wrong passwords from one place, and none had to wait: ${last}`);
  const other = await sends("/rpc/people/sign-in", { name: "ann", password: PASSWORD }, { [PLACE]: "198.51.100.8" });
  must(other.status === 303, `somebody elsewhere has to wait as well: ${other.status}`);
  said.push("with step 7's brake: whose address counts is the one that the server before it saw");
}

async function inBrowser() {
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
}

const right = { ...service, ...settings, BOOKS_KNOWN: at, BOOKS_KEY: KEY, BOOKS_PEOPLE: `ann:${PASSWORD}` };
const runs = async () => {
  const { code, says } = await starts(right);
  must(code === null && says.includes(at), `it didn't start: ${code} ${says}`);
};
const stops = () => new Promise((done) => { server.once("exit", done); server.kill(); });
try {
  if (way === "braked") {
    await runs();
    await whoseAddress();
  } else {
    await halfSetUp(right);
    const script = join(folder, "page.js");
    renameSync(script, `${script}.away`);
    await runs();
    must(!(await fromOutside()).includes("page.js"), "without a script among its files the page asks for one");
    await stops();
    renameSync(`${script}.away`, script);
    await runs();
    must((await fromOutside()).includes('<script src="/page.js"') && (await fetch(`${at}/page.js`)).headers.get("content-type") === "text/javascript", "with a script among its files the page doesn't ask for it, or it isn't there");
    await inBrowser();
  }
} finally {
  if (server !== null && server.exitCode === null) server.kill();
  before.close();
}
console.log(`start: step 6, on a server: ${[...new Set(said)].join("; ")}`);
process.exit(0);
