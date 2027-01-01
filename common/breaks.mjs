// common: proves that the common apps can fail: makes each break of breaks.txt in a copy, and the app it names has to be red then
// ("signals": the shared tests of the page's signals; "tests": the page's own, packages/web/browser/tests; "before": what the server's small script does
// before the page's own is there, packages/web-ssr/tests/early.test.mjs, which breaks it in the page).
// usage: node breaks.mjs <a folder to work in> [a part of the lines to try]. $COMMON_NODE and $BROWSER as for page/run.mjs.

import { execFile } from "node:child_process";
import { cpSync, existsSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { resolve } from "node:path";
import { fileURLToPath } from "node:url";

const common = fileURLToPath(new URL("./", import.meta.url)), root = fileURLToPath(new URL("../", import.meta.url)), work = `${resolve(process.argv[2])}/breaks`;
const lines = readFileSync(`${common}breaks.txt`, "utf8").split("\n").filter((l) => l !== "" && !l.startsWith("#") && l.includes(process.argv[3] ?? "")).map((l) => l.split(" | "));
const run = (args, env = {}) => new Promise((done) => {
  execFile(process.execPath, args, { env: { ...process.env, ...env }, timeout: 60000 }, (error, out, err) => done({ code: error ? (error.code ?? 1) : 0, out: out + err }));
});
const HALF = ["packages/web/browser", "packages/core/src/page", "packages/reactive/src/page"];
let bad = 0;
async function one([file, text, instead, app], i) {
  // The page's half is three folders once its signals and its core have moved: the copy holds those that are there, and the joiner takes all of it from the copy.
  const copy = `${work}/${i}/${HALF[0]}`, at = `${work}/${i}/${file}`;
  // (What an earlier run left there would be read as the copy's own.)
  rmSync(`${work}/${i}`, { recursive: true, force: true });
  for (const folder of HALF) if (existsSync(`${root}${folder}`)) cpSync(`${root}${folder}`, `${work}/${i}/${folder}`, { recursive: true });
  // (A server's file, whose break the server's own test is told of, is in no copy.)
  const was = readFileSync(app === "before" ? `${root}${file}` : at, "utf8");
  const tell = (word, why) => { if (word !== "ok  ") bad++; console.log(`${word} ${file}: ${text.slice(0, 70)} -> ${instead.slice(0, 40)}: ${why}`); };
  if (!was.includes(text)) return tell("STALE", "there is no such text");
  if (app === "before") {
    const { out } = await run([`${root}packages/web-ssr/tests/early.test.mjs`], { BREAK: JSON.stringify([text, instead]) });
    rmSync(`${work}/${i}`, { recursive: true });
    return / [1-9]\d* red$/m.test(out) ? tell("ok  ", "it is red") : tell("BAD ", `it isn't red: ${out.slice(0, 200)}`);
  }
  writeFileSync(at, was.replaceAll(text, instead));
  const script = `${work}/${i}/apps.js`;
  const steps = app === "signals" ? [[`${common}page/signals.mjs`, copy]] : app === "tests" ? [[`${copy}/tests/run.mjs`]] : [[`${common}page/build.mjs`, copy, script], [`${common}page/run.mjs`, script, app]];
  for (const [k, args] of steps.entries()) {
    const { code, out } = await run(args, { MODES: "fresh", VELVET_ROOT: root });
    // (What couldn't run at all has noticed nothing.)
    if (k === steps.length - 1 && !/ red$/m.test(out)) return tell("BAD ", `${app} doesn't run: ${out.slice(0, 200)}`);
    if (k < steps.length - 1 ? code !== 0 : code === 0) return tell("BAD ", k < steps.length - 1 ? `doesn't build: ${out.slice(0, 200)}` : `${app} is green all the same`);
  }
  tell("ok  ", `${app} is red`);
  rmSync(`${work}/${i}`, { recursive: true });
}
const waiting = lines.map((l, i) => [l, i]);
await Promise.all([1, 2, 3].map(async () => { while (waiting.length > 0) await one(...waiting.shift()); }));
console.log(`breaks: ${lines.length - bad} noticed, ${bad} not`);
process.exit(bad === 0 ? 0 : 1);
