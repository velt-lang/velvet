// scripts/shelf-window-walk.mjs <the built program of apps/shelf> <that of apps/shelf-window/tools/walk.velt>: starts the shelf's server at a free port and walks
// through the window over it; then once more where no server is. Started by shelf-window-walk.sh.

import { spawn } from "node:child_process";
import { createServer } from "node:net";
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

const walked = (port, ...words) => new Promise((resolve, reject) => {
  const program = spawn(walk, words, { stdio: "inherit", env: { ...process.env, SHELF: `http://localhost:${port}` } });
  program.on("error", reject);
  program.on("exit", (code) => resolve(code === 0));
});

const port = await freePort();
const running = spawn(server, [], {
  stdio: ["ignore", "pipe", "inherit"],
  cwd: fileURLToPath(new URL("../apps/shelf", import.meta.url)),
  env: { ...process.env, SHELF_PORT: `${port}`, SHELF_KEYS: "a-key-for-this-walk-alone-0123456789", SHELF_PEOPLE: "ann:anns-secret ben:bens-secret" },
});
const ended = new Promise((resolve) => running.on("exit", resolve));
let good = false;
try {
  await new Promise((resolve, reject) => {
    const late = setTimeout(() => reject(new Error("the server didn't say that it listens")), PATIENCE);
    running.on("error", reject);
    running.on("exit", () => reject(new Error("the server ended before it listened")));
    running.stdout.on("data", (said) => { if (`${said}`.includes("listening")) { clearTimeout(late); resolve(); } });
  });
  good = await walked(port);
} finally {
  running.kill();
  await ended;
}
// (The same port: nobody is there any more.)
good = (await walked(port, "nobody")) && good;
process.exit(good ? 0 : 1);
