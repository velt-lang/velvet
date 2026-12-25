// textmate, a tool: writes src/regex/unicode_tables.velt, the sets of characters behind `\w`, `[[:alpha:]]`, `\p{…}` and
// `(?i)`. It asks vscode-oniguruma one character at a time, so they are the ones VS Code has. From the root:
//   node packages/textmate/tools/unicode.mjs <folder with node_modules/vscode-oniguruma>
import fs from "node:fs";
import path from "node:path";
import { createRequire } from "node:module";

const home = path.resolve(process.argv[2]);
const require = createRequire(path.join(home, "package.json"));
const oniguruma = require("vscode-oniguruma");
const wasm = fs.readFileSync(path.join(home, "node_modules/vscode-oniguruma/release/onig.wasm"));
await oniguruma.loadWASM({ data: wasm });

// Every character in one text, a space after each so that no two make one; surrogates can't be written alone.
const LAST = 0x10ffff;
const isSurrogate = (c) => c >= 0xd800 && c <= 0xdfff;

/** The ranges `[from, to]` of the characters that `pattern` matches. */
function ranges(pattern) {
  const scanner = new oniguruma.OnigScanner([`${pattern}+`]);
  const out = [];
  // In pieces: a text of all of them at once is slow to look through.
  for (let base = 0; base <= LAST; base += 0x4000) {
    const codes = [];
    for (let c = base; c < base + 0x4000 && c <= LAST; c++) if (!isSurrogate(c)) codes.push(c);
    if (codes.length === 0) continue;
    const text = String.fromCodePoint(...codes);
    const string = new oniguruma.OnigString(text);
    let at = 0;
    while (at < text.length) {
      const m = scanner.findNextMatchSync(string, at);
      if (!m) break;
      const { start, end } = m.captureIndices[0];
      const from = text.codePointAt(start);
      const last = text.charCodeAt(end - 1);
      const to = last >= 0xdc00 && last <= 0xdfff ? text.codePointAt(end - 2) : last;
      const before = out[out.length - 1];
      if (before && before[1] + 1 === from) before[1] = to;
      else out.push([from, to]);
      at = end;
    }
    string.dispose();
  }
  scanner.dispose();
  // A range over the surrogates' gap is one.
  return out.reduce((all, r) => {
    const before = all[all.length - 1];
    if (before && before[1] === 0xd7ff && r[0] === 0xe000) before[1] = r[1];
    else all.push(r);
    return all;
  }, []);
}

// A number is digits of five bits, the lowest first: A to Z and 0 to 5 where more follow, a to z and 6 to 9, - and _ for the last.
const MORE = "ABCDEFGHIJKLMNOPQRSTUVWXYZ012345";
const ENDS = "abcdefghijklmnopqrstuvwxyz6789-_";
function number(n) {
  let s = "";
  while (n >= 32) {
    s += MORE[n & 31];
    n >>>= 5;
  }
  return s + ENDS[n];
}
function encoded(list) {
  let next = 0;
  let s = "";
  for (const [from, to] of list) {
    s += number(from - next) + number(to - from);
    next = to + 1;
  }
  return s;
}

const POSIX = ["Alnum", "Alpha", "Blank", "Cntrl", "Graph", "Lower", "Print", "Punct", "Space", "Upper", "Word"];
const CATEGORIES = [
  "Lu|Uppercase_Letter", "Ll|Lowercase_Letter", "Lt|Titlecase_Letter", "Lm|Modifier_Letter", "Lo|Other_Letter",
  "Mn|Nonspacing_Mark", "Mc|Spacing_Mark", "Me|Enclosing_Mark", "Nd|Decimal_Number", "Nl|Letter_Number",
  "No|Other_Number", "Pc|Connector_Punctuation", "Pd|Dash_Punctuation", "Ps|Open_Punctuation",
  "Pe|Close_Punctuation", "Pi|Initial_Punctuation", "Pf|Final_Punctuation", "Po|Other_Punctuation",
  "Sm|Math_Symbol", "Sc|Currency_Symbol", "Sk|Modifier_Symbol", "So|Other_Symbol", "Zs|Space_Separator",
  "Zl|Line_Separator", "Zp|Paragraph_Separator", "Cc|Control", "Cf|Format", "Cs|Surrogate", "Co|Private_Use",
  "Cn|Unassigned",
];
const BINARY = ["Alphabetic", "White_Space", "Uppercase", "Lowercase", "ID_Start", "ID_Continue", "XID_Start",
  "XID_Continue", "Ideographic", "Emoji", "Extended_Pictographic", "Math", "Hex_Digit", "Dash", "Diacritic"];
const SCRIPTS = ["Arabic", "Armenian", "Bengali", "Bopomofo", "Braille", "Canadian_Aboriginal", "Cherokee", "Common",
  "Coptic", "Cyrillic", "Devanagari", "Ethiopic", "Georgian", "Greek", "Gujarati", "Gurmukhi", "Han", "Hangul",
  "Hebrew", "Hiragana", "Inherited", "Kannada", "Katakana", "Khmer", "Lao", "Latin", "Malayalam", "Mongolian",
  "Myanmar", "Ogham", "Oriya", "Runic", "Sinhala", "Syriac", "Tamil", "Telugu", "Thaana", "Thai", "Tibetan", "Yi"];

// Characters that match each other under (?i), each class once, the lowest first.
function folds() {
  const cased = [];
  for (let c = 0; c <= LAST; c++) {
    if (isSurrogate(c)) continue;
    const s = String.fromCodePoint(c);
    if (s.toLowerCase() !== s || s.toUpperCase() !== s) cased.push(c);
  }
  const all = cased.map((c) => String.fromCodePoint(c));
  const text = all.join(" ");
  const at = new Map();
  let i = 0;
  for (let k = 0; k < all.length; k++) {
    at.set(i, cased[k]);
    i += all[k].length + 1;
  }
  const string = new oniguruma.OnigString(text);
  const done = new Set();
  const classes = [];
  for (const c of cased) {
    if (done.has(c)) continue;
    const scanner = new oniguruma.OnigScanner([`(?i)(?:\\x{${c.toString(16)}})(?= |\\z)`]);
    const same = [];
    let from = 0;
    for (;;) {
      const m = scanner.findNextMatchSync(string, from);
      if (!m) break;
      const { start, end } = m.captureIndices[0];
      if (at.has(start)) same.push(at.get(start));
      from = end;
    }
    scanner.dispose();
    same.forEach((d) => done.add(d));
    if (same.length > 1) classes.push(same.sort((a, b) => a - b));
  }
  string.dispose();
  return classes.sort((a, b) => a[0] - b[0]);
}
// The number of its members, then the lowest as its distance from the class before, then the others' distances.
function encodedFolds(classes) {
  let before = 0;
  return classes.map((k) => {
    let s = number(k.length) + number(k[0] - before);
    for (let i = 1; i < k.length; i++) s += number(k[i] - k[i - 1]);
    before = k[0];
    return s;
  }).join("");
}

/** A string literal of Velt over many lines. */
function literal(s) {
  const lines = [];
  for (let i = 0; i < s.length; i += 110) lines.push(s.slice(i, i + 110));
  return `"${lines.join("\\\n")}"`;
}

const names = [...POSIX, ...CATEGORIES, ...BINARY, ...SCRIPTS];
const tables = names.map((n) => {
  const property = n.split("|")[0];
  return property === "Cs" ? encoded([[0xd800, 0xdfff]]) : encoded(ranges(`\\p{${property}}`));
});
const folded = encodedFolds(folds());
const out = `// textmate (internal): the characters that have each property, and those that match each other under \`(?i)\`, as
// vscode-oniguruma has them. Written by tools/unicode.mjs, which says how a number is spelt: do not edit.
//
// Derived from the Unicode Character Database, © Unicode, Inc., Unicode License v3 (https://www.unicode.org/license.txt).

/** The properties' names, \`,\` between them, \`|\` between the names of one. */
export const PROPERTY_NAMES: string = ${literal(names.join(","))};

/** For each of them its ranges, \`!\` between the properties: how far it is from the end of the range before, and how long. */
export const PROPERTIES: string = ${literal(tables.join("!"))};

/** For each set of characters that are one under \`(?i)\`: how many, how far the first is from the set before, how far each other. */
export const FOLDS: string = ${literal(folded)};
`;
fs.writeFileSync("packages/textmate/src/regex/unicode_tables.velt", out);
console.log(`${names.length} properties, ${out.length} bytes`);
