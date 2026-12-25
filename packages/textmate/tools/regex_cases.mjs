// textmate, a tool: what vscode-oniguruma finds with every pattern of a folder of grammars in lines of real text, for
// compare_regex.velt. The file is large and stays outside the repository. From the root:
//   node packages/textmate/tools/regex_cases.mjs <folder with node_modules/vscode-oniguruma> <folder of grammars> \
//     <folder of sample texts> <file to write> [part of a grammar's path]
import fs from "node:fs";
import path from "node:path";
import { createRequire } from "node:module";

const [home, grammars, samples, out, only = ""] = process.argv.slice(2);
const require = createRequire(path.join(path.resolve(home), "package.json"));
const oniguruma = require("vscode-oniguruma");
await oniguruma.loadWASM({ data: fs.readFileSync(path.join(home, "node_modules/vscode-oniguruma/release/onig.wasm")) });

const LINES = 24;

function files(folder) {
  return fs.readdirSync(folder, { withFileTypes: true }).flatMap((f) => {
    const full = path.join(folder, f.name);
    return f.isDirectory() ? files(full) : [full];
  });
}

/** Every pattern in a grammar. `\z` is written as vscode-textmate writes it. */
function patterns(node, all) {
  if (Array.isArray(node)) node.forEach((n) => patterns(n, all));
  else if (node && typeof node === "object") {
    for (const [k, v] of Object.entries(node)) {
      if (typeof v === "string" && ["match", "begin", "end", "while"].includes(k)) all.add(v);
      else patterns(v, all);
    }
  }
}

// A generator of its own, so that two runs take the same lines.
let seed = 12345;
function random(n) {
  seed = (Math.imul(seed, 1103515245) + 12345) & 0x7fffffff;
  return (seed >>> 8) % n;
}

const lines = files(samples)
  .flatMap((f) => fs.readFileSync(f, "utf8").split(/\r?\n/))
  .filter((l) => l.trim() !== "" && l.length < 300)
  .map((l) => l + "\n");
const tokens = [...new Set(lines.flatMap((l) => l.match(/\w+|[^\w\s]+/g) ?? []))];
lines.push("Ünïcode größe 日本語 «x» 😀 \u00a0ǅ ſ K\n", "a\u2028b\u0085c\r\n", "\t \n", "\n", "");

const seen = new Set();
const stream = fs.openSync(out, "w");
let count = 0;
for (const file of files(grammars).filter((f) => /syntaxes.*\.json$/.test(f) && f.includes(only))) {
  const all = new Set();
  patterns(JSON.parse(fs.readFileSync(file, "utf8").replace(/^\s*\/\/.*$/gm, "")), all);
  for (const source of all) {
    if (seen.has(source)) continue;
    seen.add(source);
    // An `end` that names what `begin` has found can't be asked by itself.
    const pattern = source.replace(/\\\d+/g, (d) => (/\((?!\?)/.test(source) ? d : "x"));
    let scanner;
    try {
      // With another one beside it, as in a grammar: alone a pattern may be searched for in another way.
      scanner = new oniguruma.OnigScanner([pattern, "(?!)"]);
    } catch (e) {
      fs.writeSync(stream, JSON.stringify({ file: path.basename(file), pattern, lines: [], from: [], found: [], wrong: true }) + "\n");
      continue;
    }
    const texts = [];
    const found = [];
    // Lines with a word of the pattern in them match more often.
    const words = pattern.match(/[a-zA-Z]{3,}/g) ?? [];
    for (let i = 0; i < LINES * 3 && texts.length < LINES; i++) {
      let text = lines[random(lines.length)];
      if (i % 3 === 1 && words.length > 0) {
        const t = tokens[random(tokens.length)];
        text = `${[" ", "", "\t", ". "][random(4)]}${words[random(words.length)]}${["", " ", "(", " = ", ": "][random(5)]}${t} ${text}`;
      } else if (i % 3 === 2) {
        text = Array.from({ length: 6 }, () => tokens[random(tokens.length)] + ["", " "][random(2)]).join("") + "\n";
      }
      const from = random(4) === 0 ? random(text.length + 1) : 0;
      const at = text.charCodeAt(from);
      if (at >= 0xdc00 && at <= 0xdfff) continue;
      const m = scanner.findNextMatchSync(text, from);
      texts.push([text, from]);
      found.push(m ? m.captureIndices.flatMap((c) => [c.start | 0, c.end | 0]) : []);
    }
    scanner.dispose();
    fs.writeSync(stream, JSON.stringify({
      file: path.basename(file), pattern, lines: texts.map((t) => t[0]), from: texts.map((t) => t[1]), found, wrong: false,
    }) + "\n");
    count++;
  }
}
console.log(`${count} patterns`);
