// common: every page in one program. usage: node one-program.mjs <folder with all.program, only-<app>.program and without-<app>.program> <app …>
// A page is asked of two programs in the lines of server.mjs and has to be the same text from both: each named app's page of the program that
// has it alone and of the one that has every common app; every other app's page of the program of all and of each that lacks one named app.
// What a page asks the outside is answered with the same word in both.

import { spawn } from "node:child_process";
import { readdirSync } from "node:fs";
import { createInterface } from "node:readline";

const [work, ...names] = process.argv.slice(2);
/** How long a page may take, in milliseconds. */
const LIMIT = 20000;
/** What every question of a page to the outside is answered with: a text, as its written form. */
const WORD = '"a word"';

/** The whole page of `app` as `program` writes it, its parts in their order with a line between them. */
function written(program, app) {
  return new Promise((done, failed) => {
    const child = spawn(program, [], { stdio: ["pipe", "pipe", "inherit"] });
    const parts = [];
    const end = (how) => {
      clearTimeout(late);
      child.kill();
      how();
    };
    const late = setTimeout(() => end(() => failed(new Error(`${program} didn't end the page of ${app} in ${LIMIT} ms; so far: ${parts.join("\n")}`))), LIMIT);
    child.once("error", (e) => end(() => failed(e)));
    child.once("exit", (code, signal) => end(() => failed(new Error(`${program} ended (${signal ?? code}) before the page of ${app} did`))));
    child.stdin.on("error", () => {});
    createInterface({ input: child.stdout }).on("line", (line) => {
      if (!line.startsWith("{")) return;
      const { part, open, failed: threw, end: ended } = JSON.parse(line);
      if (threw !== undefined) parts.push(`the server failed: ${threw}`);
      if (part !== undefined) parts.push(part);
      for (const key of open ?? []) child.stdin.write(`${JSON.stringify({ do: "answer", id: 1, key, text: WORD })}\n`);
      if (ended) end(() => done(parts.join("\n")));
    });
    child.stdin.write(`${JSON.stringify({ do: "page", id: 1, app })}\n`);
  });
}

/** Where two texts part, with a little of each from there. */
function parting(a, b, first, second) {
  let at = 0;
  while (at < a.length && at < b.length && a[at] === b[at]) at += 1;
  const from = Math.max(0, at - 60);
  return `from letter ${at}:\n     ${first}: …${a.slice(from, at + 240)}\n     ${second}: …${b.slice(from, at + 240)}`;
}

/** <what the first program is> <what the second is> <their names> <the apps> */
async function same(first, second, a, b, apps) {
  const other = [];
  for (const app of apps) {
    const [one, two] = await Promise.all([written(`${work}/${a}.program`, app), written(`${work}/${b}.program`, app)]);
    if (one === two && one.includes('<div id="app">')) continue;
    other.push(app);
    console.log(one === two ? `FAILED ${app}: no page was written: ${one.slice(0, 300)}` : `FAILED ${app}: another page ${second} than ${first}, ${parting(one, two, first, second)}`);
  }
  console.log(`${other.length === 0 ? "ok  " : "RED "} ${apps.length} pages ${first} and ${second}${other.length === 0 ? ": the same" : `: ${other.length} differ`}`);
  return other.length === 0;
}

const all = readdirSync(`${work}/all/src`).filter((f) => f.endsWith(".tsx")).map((f) => f.slice(0, -4));
let bad = 0;
for (const name of names) {
  if (!(await same("alone", "among all", `only-${name}`, "all", [name]))) bad = 1;
  if (!(await same(`without ${name}`, "among all", `without-${name}`, "all", all.filter((app) => app !== name)))) bad = 1;
}
// That the comparison can fail: two apps' pages of one program are not the same text.
const [one, two] = await Promise.all([written(`${work}/all.program`, names[0]), written(`${work}/all.program`, all.find((app) => app !== names[0]))]);
if (one === two) {
  bad = 1;
  console.log(`FAILED two apps' pages are told to be the same: nothing is compared`);
}
process.exit(bad);
