// common: runs a command beside the apps' server over a socket (../server/listen.velt), for a target whose calls go over the network.
// usage: node with-server.mjs <the server's program> <command> [argument …]
// The command finds the server's address in $COMMON_SERVER. The server ends with it; this program ends as the command did.

import { spawn } from "node:child_process";
import { createInterface } from "node:readline";

const [program, command, ...rest] = process.argv.slice(2);
const server = spawn(program, [], { stdio: ["ignore", "pipe", "inherit"] });
/** The first line is the port. A server that ends before it has said one never will. */
const port = await new Promise((done) => {
  createInterface({ input: server.stdout }).once("line", done);
  server.once("exit", () => done(""));
});
if (!/^\d+$/.test(port)) {
  console.error(`with-server: ${program} didn't say its port`);
  process.exit(1);
}
const run = spawn(command, rest, { stdio: "inherit", env: { ...process.env, COMMON_SERVER: `http://127.0.0.1:${port}` } });
run.once("error", (e) => {
  console.error(`with-server: ${command}: ${e.message}`);
  server.kill();
  process.exit(1);
});
run.once("exit", (code) => {
  server.kill();
  process.exit(code ?? 1);
});
