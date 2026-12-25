// textmate, a tool: what vscode-oniguruma finds with random patterns in random short texts, for compare_regex.velt. The file is
// large and stays outside the repository. From the root:
//   node packages/textmate/tools/regex_random.mjs <folder with node_modules/vscode-oniguruma> <file to write> [how many] [seed]
import fs from "node:fs";
import path from "node:path";
import { createRequire } from "node:module";

const [home, out, count = "50000", first = "1"] = process.argv.slice(2);
const require = createRequire(path.join(path.resolve(home), "package.json"));
const oniguruma = require("vscode-oniguruma");
await oniguruma.loadWASM({ data: fs.readFileSync(path.join(home, "node_modules/vscode-oniguruma/release/onig.wasm")) });

let seed = Number(first);
function random(n) {
  seed = (Math.imul(seed, 1103515245) + 12345) & 0x7fffffff;
  return (seed >>> 8) % n;
}
const pick = (all) => all[random(all.length)];

const CHARS = ["a", "b", "c", "A", "B", "k", "s", "_", "1", " ", "é", "É", "日", "\\n", "\\.", "-", "ſ", "ß", "😀"];
const TYPES = ["\\w", "\\W", "\\d", "\\s", "\\S", "\\h", ".", "\\N", "\\O", "\\p{L}", "\\p{^Lu}", "\\P{Ll}"];
const IN_CLASS = ["a", "b-c", "A-C", "\\w", "\\s", "^", "-", "[ab]", "[^b]", "[:alpha:]", "[:^digit:]", "é", "日-本", "1", "&&", "\\]", "]", "\\n"];
const EDGES = ["^", "$", "\\b", "\\B", "\\A", "\\z", "\\Z", "\\G", "\\K"];
const TIMES = ["*", "+", "?", "*?", "+?", "??", "*+", "++", "?+", "{2}", "{1,2}", "{,2}", "{2,}", "{2,1}", "{1,3}?", "{2}?", "{1,2}+", "{0}", "{,}"];

let groups = 0;
function klass() {
  return `[${random(3) === 0 ? "^" : ""}${Array.from({ length: 1 + random(3) }, () => pick(IN_CLASS)).join("")}]`;
}
/** In a look behind Oniguruma takes no groups that keep, no `\K` and the like: those patterns come out as wrong for both. */
function one(depth) {
  switch (random(depth > 3 ? 8 : 20)) {
    case 0: case 1: case 2: case 3: return pick(CHARS);
    case 4: return pick(TYPES);
    case 5: return klass();
    case 6: return pick(EDGES);
    // No `\R`: Oniguruma's own finds other things in a repeat and behind a position, for no reason that its documents know of.
    case 7: return groups > 0 ? `\\${1 + random(groups)}` : pick(CHARS);
    case 8: case 9: groups++; return `(${any(depth + 1)})`;
    case 10: case 11: return `(?:${any(depth + 1)})`;
    case 12: return `(?=${any(depth + 1)})`;
    case 13: return `(?!${any(depth + 1)})`;
    case 14: return `(?<=${any(depth + 1)})`;
    case 15: return `(?<!${any(depth + 1)})`;
    case 16: return `(?>${any(depth + 1)})`;
    case 17: return pick(["(?i)", "(?i:", "(?m:", "(?x: ", "(?-i:"]).replace(/:( ?)$/, (_, s) => `:${s}${any(depth + 1)})`);
    case 18: return groups > 0 ? `(?(${1 + random(groups)})${sequence(depth + 1)}|${sequence(depth + 1)})` : "a";
    default: return groups > 0 ? `\\g<${1 + random(groups)}>` : "b";
  }
}
function sequence(depth) {
  return Array.from({ length: random(4) + (depth === 0 ? 1 : 0) }, () => {
    const node = one(depth);
    return random(3) === 0 && !/^(\^|\$|\\[bBAzZGK]|\(\?i\))$/.test(node) ? node + pick(TIMES) : node;
  }).join("");
}
function any(depth) {
  return Array.from({ length: random(3) === 0 ? 2 + random(2) : 1 }, () => sequence(depth)).join("|");
}
const TEXT = ["a", "a", "b", "b", "c", "A", "B", "k", "s", "S", "_", "1", " ", "é", "É", "日", "\n", ".", "-", "ſ", "ß", "😀", "\u212a", "\r"];

const stream = fs.openSync(out, "w");
for (let i = 0; i < Number(count); i++) {
  groups = 0;
  const pattern = any(0);
  let scanner = null;
  try {
    // With another one beside it, as in a grammar: alone a pattern may be searched for in another way.
    scanner = new oniguruma.OnigScanner([pattern, "(?!)"]);
  } catch {}
  const c = { file: String(i), pattern, lines: [], from: [], found: [], wrong: scanner === null };
  for (let k = 0; scanner && k < 8; k++) {
    const parts = Array.from({ length: random(9) }, () => pick(TEXT));
    const text = parts.join("");
    const from = parts.slice(0, random(3) === 0 ? random(parts.length + 1) : 0).join("").length;
    const m = scanner.findNextMatchSync(text, from);
    c.lines.push(text);
    c.from.push(from);
    c.found.push(m ? m.captureIndices.flatMap((r) => [r.start | 0, r.end | 0]) : []);
  }
  scanner?.dispose();
  fs.writeSync(stream, JSON.stringify(c) + "\n");
}
