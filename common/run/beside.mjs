// common: runs a command while a server of the common apps' functions is there (../server/listen.velt): $SERVER is its address in the command's surroundings.
// usage: node beside.mjs <the server's program> <command …>. It ends as the command does, and the server with it.

import { spawn } from "node:child_process";
import { createInterface } from "node:readline";

const [program, command, ...args] = process.argv.slice(2);
/** So long the server may take to say its port, in milliseconds. */
const PATIENCE = 10000;
const server = spawn(program, [], { stdio: ["ignore", "pipe", "inherit"] });
process.once("exit", () => server.kill());
const stop = (why) => {
  console.error(`beside: ${why}`);
  process.exit(1);
};
const late = setTimeout(() => stop("the server didn't say its port"), PATIENCE);
server.once("error", (e) => stop(e.message));
server.once("exit", (code, signal) => stop(`the server ended (${signal ?? code}) before the command did`));
createInterface({ input: server.stdout }).once("line", (port) => {
  clearTimeout(late);
  const asked = spawn(command, args, { stdio: "inherit", env: { ...process.env, SERVER: `http://127.0.0.1:${port}` } });
  asked.once("error", (e) => stop(e.message));
  asked.once("exit", (code) => process.exit(code ?? 1));
});
