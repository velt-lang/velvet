// common: proves that the attack of run.mjs can fail: makes each break of breaks.txt in a copy of the repository, one after the other, and the place it names has to be
// red then. usage: node breaks.mjs <a folder to work in> [a part of the lines to try]. The environment of scripts/env.sh; $BROWSER as for run.mjs.

import { execFileSync, spawnSync } from "node:child_process";
import { cpSync, mkdirSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { resolve } from "node:path";

const root = new URL("../../", import.meta.url).pathname, work = `${resolve(process.argv[2])}/attack-breaks`, copy = `${work}/copy`;
const lines = readFileSync(new URL("./breaks.txt", import.meta.url), "utf8").split("\n")
  .filter((l) => l !== "" && !l.startsWith("#") && l.includes(process.argv[3] ?? "")).map((l) => l.split(" | "));
rmSync(work, { recursive: true, force: true });
mkdirSync(copy, { recursive: true });
for (const folder of ["packages", "common", "scripts", "velt.workspace.velt", "velt.lock.json"]) {
  cpSync(`${root}${folder}`, `${copy}/${folder}`, { recursive: true, filter: (from) => !/\/(target|node_modules)$/.test(from) });
}
// (velt wants a member for every line of the workspace, also those that are nothing here.)
cpSync(`${root}apps`, `${copy}/apps`, { recursive: true, filter: (from) => !/\/(target|assets|node_modules)$/.test(from) });

/** Builds the copy's program and runs the texts that are always the same; what it says, or why there is no program. */
function attack() {
  try {
    execFileSync(`${root}scripts/limit.pl`, ["180", "velt", "build", "-o", `${work}/broken.program`], { cwd: `${copy}/common/attack`, stdio: "pipe" });
  } catch (e) {
    return { built: false, out: `${e.stdout}${e.stderr}`.slice(-400) };
  }
  const { stdout, stderr } = spawnSync(process.execPath, [`${copy}/common/attack/run.mjs`, `${work}/broken.program`, "7", "0"], { encoding: "utf8", env: { ...process.env, VELVET_ROOT: root } });
  return { built: true, out: stdout + stderr };
}

let bad = 0;
for (const [file, text, instead, place] of lines) {
  const at = `${copy}/${file}`, was = readFileSync(at, "utf8");
  const tell = (word, why) => { if (word !== "ok  ") bad++; console.log(`${word} ${file}: ${text.slice(0, 70)} -> ${instead.slice(0, 40)}: ${why}`); };
  if (!was.includes(text)) {
    tell("STALE", "there is no such text");
    continue;
  }
  writeFileSync(at, was.replaceAll(text, instead));
  const { built, out } = attack();
  writeFileSync(at, was);
  if (!built) tell("BAD ", `doesn't build: ${out}`);
  else if (!/^(ok|RED) +\d+ texts/m.test(out)) tell("BAD ", `the attack doesn't run: ${out.slice(0, 300)}`);
  else if (!out.split("\n").some((l) => l.startsWith(`RED  ${place} (`) || l.startsWith(`RED  with its scripts: ${place} (`))) tell("BAD ", `"${place}" is green all the same: ${out.slice(0, 300)}`);
  else tell("ok  ", `"${place}" is red`);
}
rmSync(work, { recursive: true, force: true });
console.log(`breaks: ${lines.length - bad} noticed, ${bad} not`);
process.exit(bad === 0 ? 0 : 1);
