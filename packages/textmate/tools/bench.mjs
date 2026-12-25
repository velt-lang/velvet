// textmate, a tool: MB/s of this engine and of vscode-textmate for whole files, measured in turns, so that what else the machine
// does meets both alike. From the root:
//   node packages/textmate/tools/bench.mjs <folder with vscode-textmate> <languages.json> <theme.json> <program> <turns> <file> …
// <program> is bench/files.velt, built. A turn is a new process for each, which goes over the file; "first" is its first time
// over the file, "again" the best of the times after that. With `--one` as <program> this measures vscode-textmate once.

import { execFileSync } from "node:child_process";
import { readFileSync, statSync } from "node:fs";
import { basename, dirname } from "node:path";
import { fileURLToPath } from "node:url";
import { engine, linesOf, scopeFor } from "./engine.mjs";

const [modules, languagesFile, themePath, program, turns, ...files] = process.argv.slice(2);
/** Times over the file in one process. */
const RUNS = 4;

/** The milliseconds of making the grammar, of the first time over the file, and of the best after it; and the tokens. */
async function measured(kind, scope, file) {
  const lines = linesOf(file);
  const start = performance.now();
  const { INITIAL, grammar } = await engine(modules, languagesFile, themePath, kind);
  const g = await grammar(scope);
  const made = performance.now() - start;
  const times = [];
  let tokens = 0;
  for (let run = 0; run < RUNS; run++) {
    const from = performance.now();
    let state = INITIAL;
    tokens = 0;
    for (const line of lines) {
      const r = g.tokenizeLine2(line, state);
      state = r.ruleStack;
      tokens += r.tokens.length >> 1;
    }
    times.push(performance.now() - from);
  }
  return [made, times[0], Math.min(...times.slice(1)), tokens];
}

function ours(scope, file) {
  const out = execFileSync(program, [dirname(languagesFile), themePath, scope, file], { encoding: "utf8" });
  return out.trim().split(" ").slice(-4).map(Number);
}

function theirs(kind, scope, file) {
  const args = [fileURLToPath(import.meta.url), modules, languagesFile, themePath, "--one", kind, scope, file];
  return JSON.parse(execFileSync(process.execPath, args, { encoding: "utf8" }));
}

function shown(name, all, bytes) {
  const speed = (i) => {
    const t = all.map((a) => a[i]).sort((a, b) => a - b);
    const of = (ms) => (bytes / 1000 / ms).toFixed(2).padStart(7);
    return `${of(t[0])} best ${of(t[t.length >> 1])} median`;
  };
  const made = Math.min(...all.map((a) => a[0])).toFixed(0).padStart(5);
  console.log(`  ${name.padEnd(22)} first ${speed(1)}   again ${speed(2)} MB/s   made in ${made} ms   ${all[0][3]} tokens`);
}

if (program === "--one") {
  const [scope, file] = files;
  console.log(JSON.stringify(await measured(turns, scope, file)));
} else {
  const languages = JSON.parse(readFileSync(languagesFile, "utf8"));
  for (const file of files) {
    const scope = scopeFor(languages, file);
    const all = [[], [], []];
    for (let i = 0; i < Number(turns); i++) {
      all[0].push(ours(scope, file));
      all[1].push(theirs("vscode-textmate", scope, file));
      all[2].push(theirs("vscode-textmate/wasm", scope, file));
    }
    console.log(`${basename(file)} (${scope}, ${(statSync(file).size / 1000).toFixed(0)} kB)`);
    shown("ours", all[0], statSync(file).size);
    shown("vscode-textmate", all[1], statSync(file).size);
    shown("vscode-textmate/wasm", all[2], statSync(file).size);
  }
}
