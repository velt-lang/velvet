// common: proves that the attack of run.mjs can fail: in a copy of the repository it first has to be green with nothing changed; then each break of breaks.txt is
// made there, one after the other, and the place it names has to be red, by what the run says and by how it ends.
// usage: node breaks.mjs <a folder to work in> [a part of the lines to try]. The environment of scripts/env.sh; $BROWSER as for run.mjs.

import { execFileSync, spawnSync } from "node:child_process";
import { cpSync, mkdirSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { resolve } from "node:path";
import { fileURLToPath } from "node:url";

const root = fileURLToPath(new URL("../../", import.meta.url)), work = `${resolve(process.argv[2])}/attack-breaks`, copy = `${work}/copy`;
const part = process.argv[3] ?? "";
const lines = readFileSync(new URL("./breaks.txt", import.meta.url), "utf8").split("\n")
  .filter((l) => l !== "" && !l.startsWith("#") && l.includes(part)).map((l) => l.split(" | "));
if (lines.length === 0) {
  console.log(`RED  no line of breaks.txt has "${part}" in it: nothing was tried`);
  process.exit(2);
}
rmSync(work, { recursive: true, force: true });
mkdirSync(copy, { recursive: true });
for (const folder of ["packages", "common", "scripts", "velt.workspace.velt", "velt.lock.json"]) {
  cpSync(`${root}${folder}`, `${copy}/${folder}`, { recursive: true, filter: (from) => !/\/(target|node_modules)$/.test(from) });
}
// (velt wants a member for every line of the workspace, also those that are nothing here.)
cpSync(`${root}apps`, `${copy}/apps`, { recursive: true, filter: (from) => !/\/(target|assets|node_modules)$/.test(from) });

/**
 * Builds the copy's program and runs the texts that are always the same. `is`: "green" and "red" as run.mjs ends, with 0 and with 1 and its last line said;
 * "unbuilt"; "broken" for a run that ended otherwise or didn't start. `out`: what it said.
 */
function attack(nonce = "") {
  try {
    execFileSync("perl", [`${root}scripts/limit.pl`, "180", "velt", "build", "-o", `${work}/broken.program`], { cwd: `${copy}/common/attack`, stdio: "pipe" });
  } catch (e) {
    return { is: "unbuilt", out: `${e.stdout}${e.stderr}`.slice(-400) };
  }
  const run = spawnSync(process.execPath, [`${copy}/common/attack/run.mjs`, `${work}/broken.program`, "7", "0"], { encoding: "utf8", env: { ...process.env, VELVET_ROOT: root, ATTACK_NONCE: nonce } });
  const out = `${run.stdout ?? ""}${run.stderr ?? ""}`;
  if (run.error) return { is: "broken", out: `it didn't start: ${run.error.message}` };
  if (run.status === 0 && /^ok +\d+ texts/m.test(out)) return { is: "green", out };
  if (run.status === 1 && /^RED +\d+ texts/m.test(out)) return { is: "red", out };
  return { is: "broken", out: `it ended with ${run.status ?? run.signal}: ${out.slice(-300)}` };
}

// With nothing changed it has to be green in this very copy: what is red already proves nothing about a break.
const before = attack();
if (before.is !== "green") {
  console.log(`RED  with nothing changed the attack is ${before.is} in the copy, so no break was tried: ${before.out.slice(0, 600)}`);
  process.exit(1);
}
console.log("ok   with nothing changed the attack is green in the copy");

let bad = 0;
for (const [file, text, instead, place] of lines) {
  const at = `${copy}/${file}`, was = readFileSync(at, "utf8");
  const tell = (word, why) => { if (word !== "ok  ") bad++; console.log(`${word} ${file}: ${text.slice(0, 70)} -> ${instead.slice(0, 40)}: ${why}`); };
  if (!was.includes(text)) {
    tell("STALE", "there is no such text");
    continue;
  }
  writeFileSync(at, was.replaceAll(text, instead));
  // (What only a policy shows is run under one: check.sh has the same nonce.)
  const { is, out } = attack(place === "the policy" ? "Tm9uY2VOb25jZQ==" : "");
  writeFileSync(at, was);
  const named = out.split("\n").some((l) => l.startsWith(`RED  ${place} (`) || l.startsWith(`RED  with its scripts: ${place} (`));
  if (is === "unbuilt") tell("BAD ", `doesn't build: ${out}`);
  else if (is === "broken") tell("BAD ", `the attack doesn't run: ${out}`);
  else if (is === "green") tell("BAD ", "the attack is green all the same");
  else if (!named) tell("BAD ", `"${place}" is green all the same: ${out.slice(0, 300)}`);
  else tell("ok  ", `"${place}" is red`);
}
rmSync(work, { recursive: true, force: true });
console.log(`breaks: ${lines.length - bad} noticed, ${bad} not`);
process.exit(bad === 0 ? 0 : 1);
