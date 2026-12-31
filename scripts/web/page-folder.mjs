// web: page-folder.mjs <an app's folder> <what `velt build --host velvet-web` made of it, or -> <folder>: makes a folder with what a server has to give,
// and nothing else: the page, the program, their JavaScript, and the app's files. These lie in `assets` beside its package.velt; assets.json is the list of
// their names and sizes that a page goes by (packages/files/src/web/assets-page.velt), and an app without files has neither. What was in the folder
// goes, when this made it; `-`: only the files, into a folder that is there. (Velt's `--host` build takes no files along yet.)
import { cpSync, existsSync, mkdirSync, readdirSync, readFileSync, rmSync, statSync, writeFileSync } from "node:fs";
import { join } from "node:path";

const [app, built, out] = process.argv.slice(2);
const SERVED = ["index.html", "page.mjs", "velt_web.mjs", "velt_modules.mjs", "hosts", "program.wasm"];
// (As velvet-files finds them on a desktop: no name that begins with a point.)
const plain = (name) => !name.startsWith(".");

if (built !== "-") {
  if (existsSync(out)) {
    if (!existsSync(join(out, "program.wasm"))) throw new Error(`page-folder: ${out} is there, and isn't a page's`);
    rmSync(out, { recursive: true });
  }
  mkdirSync(out, { recursive: true });
  for (const name of [...SERVED, ...(existsSync(join(built, "velt_threads.mjs")) ? ["velt_threads.mjs"] : [])]) cpSync(join(built, name), join(out, name), { recursive: true });
  // What a server that compresses doesn't tell (packages/web/src/page.mjs).
  const page = readFileSync(join(out, "page.mjs"), "utf8");
  const sized = page.replace(/^const SIZE = \d+;$/m, `const SIZE = ${statSync(join(out, "program.wasm")).size};`);
  if (sized === page) throw new Error("page-folder: page.mjs has no line for the program's size");
  writeFileSync(join(out, "page.mjs"), sized);
}
const [from, to] = [join(app, "assets"), join(out, "assets")];
if (existsSync(from)) {
  cpSync(from, to, { recursive: true, dereference: true, filter: (path) => plain(path.split(/[\\/]/).at(-1)) });
  const names = (folder, begins) => readdirSync(folder).flatMap((name) => {
    const path = join(folder, name);
    return statSync(path).isDirectory() ? names(path, `${begins}${name}/`) : [begins + name];
  });
  const all = names(to, "").sort();
  writeFileSync(join(out, "assets.json"), JSON.stringify(Object.fromEntries(all.map((name) => [name.normalize("NFC"), statSync(join(to, name)).size]))));
  console.log(`${all.length} files of the app`);
}
