// textmate, a tool: runs stress.velt for many seeds, each in a process of its own with a bound on its time and its memory, and
// names those that ended badly. "<program> show <seed>" writes what a seed makes. From the root:
//   scripts/limit.pl 900 velt build --release packages/textmate/tools/stress.velt -o <program>
//   node packages/textmate/tools/stress.mjs <program> [how many] [the first seed]
import { spawn } from "node:child_process";
import fs from "node:fs";
import os from "node:os";

const [program, count = "2000", first = "1"] = process.argv.slice(2);
const SECONDS = 20;
const MEGABYTES = 1000;

/** The memory of a process in megabytes; 0 where the system doesn't say it in a file. */
function memoryOf(pid) {
  try {
    return (Number(fs.readFileSync(`/proc/${pid}/statm`, "utf8").split(" ")[1]) * 4096) / 1e6;
  } catch {
    return 0;
  }
}

function run(seed) {
  return new Promise((done) => {
    const child = spawn(program, [String(seed)]);
    let [said, why] = ["", ""];
    const began = Date.now();
    child.stdout.on("data", (d) => (said += d));
    child.stderr.on("data", (d) => (said += d));
    const watch = setInterval(() => {
      if (why === "") why = Date.now() - began > SECONDS * 1000 ? "hangs" : memoryOf(child.pid) > MEGABYTES ? "fills the memory" : "";
      if (why !== "") child.kill("SIGKILL");
    }, 20);
    child.on("close", (code, signal) => {
      clearInterval(watch);
      if (why === "" && code !== 0) why = `ended with ${code ?? signal}`;
      if (why === "" && said !== "") why = "says";
      done(why === "" ? "" : `${seed} ${why}: ${said.trim().slice(0, 300)}`);
    });
  });
}

let [next, bad] = [Number(first), 0];
const end = next + Number(count);
await Promise.all(
  Array.from({ length: os.cpus().length }, async () => {
    while (next < end) {
      const said = await run(next++);
      if (said !== "") {
        bad++;
        console.log(said);
      }
    }
  }),
);
console.log(`${count} seeds, ${bad} of them bad`);
process.exitCode = bad > 0 ? 1 : 0;
