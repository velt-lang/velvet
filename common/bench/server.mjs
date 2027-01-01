// common: instructions of one written page, the framework's and by hand, as {"server list": [framework, by hand], …}; of a call with
// nothing to do beside the framework's own small page, as {"server call": [call, page, "a small page"]}. usage: node server.mjs <program>
// By valgrind: many pages less few, so the program's start doesn't count, nor what else the machine does.

import { execFile } from "node:child_process";
import { promisify } from "node:util";

const run = promisify(execFile), program = process.argv[2], out = {};
async function same(page) {
  const said = (await run(program, [page, "same", "1"])).stdout.trim();
  if (said !== "same") throw new Error(`"${page}" isn't what is written by hand:\n${said}`);
}
async function count(page, who, times) {
  const { stderr } = await run("valgrind", ["--tool=cachegrind", "--cache-sim=no", "--cachegrind-out-file=/dev/null", program, page, who, String(times)], { env: { ...process.env, VELT_THREADS: "1" } });
  return Number(/I +refs: +([\d,]+)/.exec(stderr)[1].replaceAll(",", ""));
}
for (const [page, few, many] of [["list", 20, 120], ["small", 100, 600], ["deep", 2, 12], ["shop", 20, 120]]) {
  await same(page);
  const [a, b, c, d] = await Promise.all([count(page, "velvet", few), count(page, "velvet", many), count(page, "hand", few), count(page, "hand", many)]);
  out[`server ${page}`] = [Math.round((b - a) / (many - few)), Math.round((d - c) / (many - few))];
}
await same("call");
const [few, many] = await Promise.all([count("call", "velvet", 100), count("call", "velvet", 600)]);
out["server call"] = [Math.round((many - few) / 500), out["server small"][0], "a small page"];
console.log(JSON.stringify(out));
