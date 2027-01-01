// scripts/shelf-window-walk.mjs <the built program of apps/shelf> <that of apps/shelf-window/tools/walk.velt>: starts the shelf's server at a free port and walks
// through the window over it, starting the server anew when the walk says so; then once more where no server is. Started by shelf-window-walk.sh.

import { spawn } from "node:child_process";
import { createServer } from "node:net";
import { createInterface } from "node:readline";
import { fileURLToPath } from "node:url";

const [server, walk] = process.argv.slice(2);
/** Until the server says that it listens: it makes what is kept of each password first. */
const PATIENCE = 60000;

/** A port that was free a moment ago: the server is told its port, as its address outside follows from it. */
const freePort = () => new Promise((resolve, reject) => {
  const probe = createServer();
  probe.on("error", reject);
  probe.listen(0, "127.0.0.1", () => { const { port } = probe.address(); probe.close(() => resolve(port)); });
});

/** The walk's program; `heard` gets each line that it says. */
const walked = (port, words, heard) => new Promise((resolve, reject) => {
  const program = spawn(walk, words, { stdio: ["ignore", "pipe", "inherit"], env: { ...process.env, SHELF: `http://localhost:${port}` } });
  createInterface({ input: program.stdout }).on("line", (line) => { console.log(line); heard(line); });
  program.on("error", reject);
  program.on("close", (code) => resolve(code === 0));
});

/** Starts the shelf's server and waits until it listens. What it gives ends it. */
async function started(port) {
  const running = spawn(server, [], {
    stdio: ["ignore", "pipe", "inherit"],
    cwd: fileURLToPath(new URL("../apps/shelf", import.meta.url)),
    env: { ...process.env, SHELF_PORT: `${port}`, SHELF_KEYS: "a-key-for-this-walk-alone-0123456789", SHELF_PEOPLE: "ann:anns-secret ben:bens-secret" },
  });
  const ended = new Promise((resolve) => running.on("exit", resolve));
  const end = async () => { running.kill(); await ended; };
  await new Promise((resolve, reject) => {
    // (One that couldn't be started at all never ends: there is nothing to wait for.)
    running.on("error", reject);
    const late = setTimeout(() => end().then(() => reject(new Error("the server didn't say that it listens"))), PATIENCE);
    running.on("exit", () => { clearTimeout(late); reject(new Error("the server ended before it listened")); });
    running.stdout.on("data", (said) => { if (`${said}`.includes("listening")) { clearTimeout(late); resolve(); } });
  });
  return end;
}

const port = await freePort();
let end = await started(port);
let good = false, anew = Promise.resolve();
try {
  good = await walked(port, [], (line) => {
    if (line.startsWith("walk: the server starts anew")) anew = end().then(() => started(port)).then((next) => { end = next; });
  });
  await anew;
} finally {
  await end();
}
// (The same port: nobody is there any more.)
good = (await walked(port, ["nobody"], () => {})) && good;
process.exit(good ? 0 : 1);
