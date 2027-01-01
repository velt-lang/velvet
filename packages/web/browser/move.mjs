// web: the move of docs/framework/page-half-plan.md, step 2, as one command for any head: the page's signals go to packages/reactive/src/page, the page's
// core to packages/core/src/page (the lists are sides.mjs's). It changes no line but imports: one that crosses a border becomes
// `velvet/reactive/page/<file>` or `velvet/core/page/<file>`; the lines of common/breaks.txt and scripts/any-places.txt get the new paths, and so does who else names a file by its path. All else (the
// joiner, the checks, tsc) reads a file where it is already. Works everything out first and stops before it has changed anything if something is not as
// expected. usage: node move.mjs, in a clean checkout; then scripts/quick.sh web router web-router rpc.
import { execFileSync } from "node:child_process";
import { existsSync, mkdirSync, readdirSync, readFileSync, writeFileSync } from "node:fs";
import { fileURLToPath } from "node:url";
import { CORE, REACTIVE } from "./sides.mjs";

const here = fileURLToPath(new URL("./", import.meta.url)).replace(/[\\/]$/, ""), root = fileURLToPath(new URL("../../../", import.meta.url));
const WEB = "packages/web/browser";
const home = (name) => (REACTIVE.includes(name) ? "reactive" : CORE.includes(name) ? "core" : "web");
const folderOf = (side) => (side === "web" ? WEB : `packages/${side}/src/page`);
const stop = (why) => { console.log(`move: ${why}; nothing is changed`); process.exit(1); };

for (const name of [...REACTIVE, ...CORE]) if (!existsSync(`${here}/${name}.ts`)) stop(`${WEB}/${name}.ts is not there (moved already?)`);
if (execFileSync("git", ["-C", root, "status", "--porcelain"], { encoding: "utf8" }) !== "") stop("the checkout has changes of its own");

/** Every source of the page's half: its files, and those of the folders below it, which name a file of it by `../`. */
const sources = [
  ...readdirSync(here).filter((f) => f.endsWith(".ts") && !f.endsWith(".d.ts")).map((f) => ["", f]),
  ...["tests", "tests/takes", "types"].flatMap((below) => (existsSync(`${here}/${below}`) ? readdirSync(`${here}/${below}`).filter((f) => /\.tsx?$/.test(f) && !f.endsWith(".d.ts")).map((f) => [below, f]) : [])),
];
const writes = [], moves = [];
let crossings = 0;
for (const [below, file] of sources) {
  const name = file.replace(/\.tsx?$/, ""), mine = below === "" ? home(name) : "web", path = `${here}/${below === "" ? "" : `${below}/`}${file}`;
  // What names a file of the page's half: "./x" from one of its files, "../x" from a folder right below it. (tests/takes names none.)
  const dots = below === "" ? "\\." : below === "tests/takes" ? null : "\\.\\.";
  let text = readFileSync(path, "utf8");
  if (dots !== null) {
    text = text.replace(new RegExp(`(\\bfrom\\s+|\\bimport\\s+)"${dots}/([a-z-]+)"`, "g"), (all, word, to) => {
      if (home(to) === "web" || home(to) === mine) return all;
      crossings++;
      return `${word}"velvet/${home(to)}/page/${to}"`;
    });
  }
  if (mine === "web") writes.push([path, text]);
  else {
    moves.push([`${WEB}/${file}`, `${folderOf(mine)}/${file}`]);
    writes.push([`${root}${folderOf(mine)}/${file}`, text]);
  }
}
/** A list whose lines begin with a file's path. */
function renamed(list) {
  const was = readFileSync(`${root}${list}`, "utf8");
  let lines = 0;
  const now = was.replace(new RegExp(`^${WEB}/([a-z-]+)\\.ts( |$)`, "gm"), (all, name, end) => {
    if (home(name) === "web") return all;
    lines++;
    return `${folderOf(home(name))}/${name}.ts${end}`;
  });
  writes.push([`${root}${list}`, now]);
  return lines;
}
const breaks = renamed("common/breaks.txt"), any = renamed("scripts/any-places.txt");
/** Who else names one of the files by its path: a test that takes it in, a comment, a page of the docs. (A tsconfig.json names both places already.) */
const PATH = new RegExp(`\\bweb/browser/(${[...REACTIVE, ...CORE].join("|")})\\.ts\\b`, "g");
const done = new Set([...writes.map(([path]) => path), `${here}/move.mjs`]);
let others = 0;
for (const file of execFileSync("git", ["-C", root, "grep", "-lE", "web/browser/[a-z-]+\\.ts", "--", ".", ":!*tsconfig.json"], { encoding: "utf8" }).split("\n").filter((f) => f !== "")) {
  const path = `${root}${file}`, was = readFileSync(path, "utf8"), now = was.replace(PATH, (all, name) => `${home(name)}/src/page/${name}.ts`);
  if (done.has(path) || was === now) continue;
  others++;
  writes.push([path, now]);
}
if (moves.length !== REACTIVE.length + CORE.length) stop(`${moves.length} files to move, and the lists name ${REACTIVE.length + CORE.length}`);

for (const side of ["reactive", "core"]) mkdirSync(`${root}${folderOf(side)}`, { recursive: true });
for (const [from, to] of moves) execFileSync("git", ["-C", root, "mv", from, to]);
for (const [path, text] of writes) writeFileSync(path, text);
console.log(`move: ${moves.length} files moved, ${crossings} imports cross a border now, ${breaks} lines of common/breaks.txt and ${any} of scripts/any-places.txt renamed, and the paths in ${others} other files`);
