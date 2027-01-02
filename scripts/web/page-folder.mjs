// web: page-folder.mjs <an app's folder> <what `velt build --host velvet/wasm` made of it, or -> <folder> [the record of its packages]: makes a folder with what a server has to give,
// and nothing else: the page, the program, their JavaScript, and the app's files. These lie in `assets` beside its package.velt; assets.json is the list of
// their names and sizes that a page goes by (packages/files/src/web/assets-page.velt), and an app without files has neither. What was in the folder
// goes, when this made it; `-`: only the files, into a folder that is there. (Velt's `--host` build takes no files along yet.)
// The files that its packages bring, `src/assets` of each, lie in `package-assets/<name>` beside them, and stand in the same list with a `/` before
// them, which no name of an app's file can have. Which packages there are and where they lie says the record that `velt install` leaves in target/velt.
import { cpSync, existsSync, mkdirSync, readdirSync, readFileSync, realpathSync, rmSync, statSync, writeFileSync } from "node:fs";
import { join, resolve, sep } from "node:path";

const [app, built, out, record = newest(join(app, "target/velt"))] = process.argv.slice(2);
const SERVED = ["index.html", "page.mjs", "velt_web.mjs", "velt_modules.mjs", "hosts", "program.wasm"];
// (As velvet/files finds them on a desktop: no name that begins with a point.)
const plain = (name) => !name.startsWith(".");

if (built !== "-") {
  if (existsSync(out)) {
    if (!existsSync(join(out, "program.wasm"))) throw new Error(`page-folder: ${out} is there, and isn't a page's`);
    rmSync(out, { recursive: true });
  }
  mkdirSync(out, { recursive: true });
  for (const name of SERVED) cpSync(join(built, name), join(out, name), { recursive: true });
  // What a server that compresses doesn't tell (packages/wasm/src/page.mjs).
  const page = readFileSync(join(out, "page.mjs"), "utf8");
  const sized = page.replace(/^const SIZE = \d+;$/m, `const SIZE = ${statSync(join(out, "program.wasm")).size};`);
  if (sized === page) throw new Error("page-folder: page.mjs has no line for the program's size");
  writeFileSync(join(out, "page.mjs"), sized);
}
/** The record of the last install; undefined: there was none. */
function newest(folder) {
  if (!existsSync(folder)) return undefined;
  const all = readdirSync(folder).filter((name) => /^install-.*\.json$/.test(name)).map((name) => join(folder, name));
  return all.sort((a, b) => statSync(b).mtimeMs - statSync(a).mtimeMs)[0];
}

/** The names under `dependencies` in a package.velt. (`{ path: … }` and the like stand in braces of their own; a comment may hold anything.) */
function dependenciesIn(text) {
  const plain = text.replace(/("(?:[^"\\]|\\.)*")|\/\/.*|\/\*[\s\S]*?\*\//g, (_, quoted) => quoted ?? "");
  const begin = /\bdependencies\s*:\s*\{/.exec(plain);
  if (begin === null) return [];
  const from = begin.index + begin[0].length;
  let [depth, at, own] = [1, from, ""];
  for (; depth > 0 && at < plain.length; at++) {
    depth += plain[at] === "{" ? 1 : plain[at] === "}" ? -1 : 0;
    if (depth === 1 && plain[at] !== "}") own += plain[at];
  }
  return [...own.matchAll(/(?:"([^"]+)"|([\w$]+))\s*:/g)].map(([, quoted, bare]) => quoted ?? bare);
}

/** The packages that the program has, with their folders: what it depends on, directly or through another, and not what tests alone use. */
function packagesOf(record) {
  const all = JSON.parse(readFileSync(record, "utf8")).packages, found = new Map();
  const visit = (one) => {
    // (The record has what the tests use among the others, so the names are package.velt's: what isn't named there isn't served.)
    for (const name of dependenciesIn(readFileSync(join(resolve(app, one.root), "package.velt"), "utf8"))) {
      const next = all.find((other) => other.name === name);
      if (next === undefined || found.has(name)) continue;
      found.set(name, resolve(app, next.root));
      visit(next);
    }
  };
  visit(all[0]);
  return found;
}

const names = (folder, begins) => readdirSync(folder).flatMap((name) => {
  const path = join(folder, name);
  return statSync(path).isDirectory() ? names(path, `${begins}${name}/`) : [begins + name];
});
const list = {};
/** Copies what is visible in `from` to the folder `to` of the page, and has it in the list as `said` and its name; `others`: it is a package's. Gives how many. */
function take(from, to, said, others = false) {
  if (!existsSync(from)) return 0;
  const root = realpathSync(from);
  // (An app's links are its own. One in a package may lead to any file of this machine, and all that is taken is served.)
  const stays = (path) => {
    if (!others || realpathSync(path) === root || realpathSync(path).startsWith(root + sep)) return true;
    console.warn(`page-folder: ${path} leads out of its package, and stays behind`);
    return false;
  };
  cpSync(from, join(out, to), { recursive: true, dereference: true, filter: (path) => path === from || (plain(path.split(/[\\/]/).at(-1)) && stays(path)) });
  const all = names(join(out, to), "").sort();
  for (const name of all) list[said + name.normalize("NFC")] = statSync(join(out, to, name)).size;
  return all.length;
}
const own = take(join(app, "assets"), "assets", "");
let brought = 0;
for (const [name, folder] of record === undefined ? [] : packagesOf(record)) {
  const to = `package-assets/${name.replaceAll("/", ".")}`;
  brought += take(join(folder, "src/assets"), to, `/${to}/`, true);
}
if (own + brought > 0 || existsSync(join(app, "assets"))) {
  writeFileSync(join(out, "assets.json"), JSON.stringify(list));
  console.log(`${own} files of the app${brought === 0 ? "" : `, ${brought} of its packages`}`);
}
