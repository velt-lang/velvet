// common: readers that leave: in the middle of a late part, after reading a byte at a time, without ever reading, and with a load behind the page that never
// answers by itself. After each round of them what was open has to be closed (no load under way), a reader that stays gets its whole page, and the server's
// memory has to stay level from round to round. usage: node run.mjs <the program of main.velt> [rounds] [readers of each kind in a round]

import { spawn } from "node:child_process";
import { connect } from "node:net";
import { createInterface } from "node:readline";

const [program, rounds = "12", each = "150"] = process.argv.slice(2);
if (!program) {
  console.error("usage: node run.mjs <the program of main.velt> [rounds] [readers of each kind in a round]");
  process.exit(2);
}
/** So long something may take that should come at once. */
const PATIENCE = 15000;
const server = spawn(program, [], { stdio: ["ignore", "pipe", "inherit"] });
// (Also when something here throws, as a question that gets no answer does: nobody else would end it.)
process.on("exit", () => server.kill());
const port = await new Promise((done, failed) => {
  createInterface({ input: server.stdout }).once("line", (line) => done(Number(line)));
  server.once("exit", () => failed(new Error("the server ended before it said its port")));
  setTimeout(() => failed(new Error("the server didn't say its port")), PATIENCE).unref();
}).catch((e) => {
  server.kill();
  console.log(`RED  ${e.message}`);
  process.exit(1);
});

let bad = 0;
const red = (what) => { bad++; console.log(`RED  ${what}`); };
const counts = async () => (await fetch(`http://127.0.0.1:${port}/counts`, { signal: AbortSignal.timeout(PATIENCE) })).json();
/** Until `is` holds, or the patience is over: then what it last was. */
async function until(is) {
  const end = Date.now() + PATIENCE;
  for (;;) {
    const now = await counts();
    if (is(now) || Date.now() > end) return now;
    await new Promise((done) => setTimeout(done, 50));
  }
}

/** How often the late part of a reader that stays says its line. */
const LINES = 40;
/** Whether all of such a page has come: the late part whole, its script, and the end of an answer that comes in pieces. */
const isWhole = (text) => text.split("line of the late part. ").length > LINES && text.includes("__ui.late(") && text.endsWith("\r\n0\r\n\r\n");

/** A reader by a socket of its own. `reads`: what it does with what comes, given the socket and all that has come; it ends the reader by destroying the socket. */
function reader(path, reads) {
  return new Promise((done) => {
    const socket = connect(port, "127.0.0.1"), late = setTimeout(() => socket.destroy(), PATIENCE);
    let got = "";
    socket.on("connect", () => socket.write(`GET ${path} HTTP/1.1\r\nhost: localhost\r\nconnection: close\r\n\r\n`));
    socket.on("data", (part) => { got += part; reads(socket, got); });
    socket.on("error", () => {});
    socket.on("close", () => { clearTimeout(late); done(got); });
    reads(socket, got);
  });
}
const kinds = {
  /** Stays to the end. */
  stays: (n) => reader(`/page?who=stays${n}&long=${LINES}`, () => {}),
  /** Leaves as soon as the first of the page has come, while a part that never comes by itself is waited for. */
  leaves: (n) => reader(`/page?who=leaves${n}&hangs=1&long=40`, (socket, got) => { if (got.includes("<h1>")) socket.destroy(); }),
  /** Leaves before anything has come. */
  early: (n) => reader(`/page?who=early${n}&hangs=1&long=40`, (socket) => setTimeout(() => socket.destroy(), n % 7)),
  /** Takes a long late part a few bytes at a time, and leaves before its end. */
  slow: (n) => reader(`/page?who=slow${n}&hangs=1&long=4000`, (socket, got) => {
    socket.pause();
    if (got.length > 3000) socket.destroy();
    else setTimeout(() => socket.resume(), 1);
  }),
  /** Asks and never reads, then leaves. */
  never: (n) => reader(`/page?who=never${n}&hangs=1&long=4000`, (socket) => { socket.pause(); setTimeout(() => socket.destroy(), 300); }),
};

// ($KINDS: only these, "stays leaves": to see which of them a fault comes from.)
for (const kind of Object.keys(kinds)) if (process.env.KINDS && !process.env.KINDS.split(" ").includes(kind)) delete kinds[kind];
const memory = [];
for (let round = 1; round <= Number(rounds); round++) {
  const all = [];
  for (let n = 0; n < Number(each); n++) for (const kind of Object.keys(kinds)) all.push(kinds[kind](n).then((got) => [kind, got]));
  const got = await Promise.all(all);
  const whole = got.filter(([kind, text]) => kind === "stays" && isWhole(text)).length;
  if (kinds.stays && whole !== Number(each)) red(`round ${round}: ${whole} of ${each} readers that stayed got their whole page`);
  const now = await until((c) => c.open === 0);
  if (now.open !== 0) red(`round ${round}: ${now.open} loads are still under way after their readers have gone (${now.begun} were begun)`);
  memory.push(now.rss);
  console.log(`     round ${round}: ${got.length} readers, ${now.begun} loads begun, ${now.open} under way, ${(now.rss / 1048576).toFixed(1)} MB`);
}
// Level: the most of the last third of the rounds is no more than half again the most of the first third. (What a round leaves in memory at the moment it is
// asked swings by how much of the long late parts was still held for slow readers: the most over some rounds is what says whether it grows. Tried: forty rounds
// of each kind by itself stay where they were after the first.)
const third = Math.floor(memory.length / 3), most = (some) => Math.max(...some);
if (third >= 2 && most(memory.slice(-third)) > most(memory.slice(0, third)) * 1.5) {
  red(`the server's memory grows: ${memory.map((m) => (m / 1048576).toFixed(1)).join(", ")} MB after each round`);
}
server.kill();
console.log(`${bad === 0 ? "ok  " : "RED "} readers that leave, ${rounds} rounds of ${Number(each) * Object.keys(kinds).length}: ${bad} faults`);
process.exit(bad === 0 ? 0 : 1);
