// web: which package each file of the page's half belongs to (docs/framework/page-half-plan.md), and that none takes anything from a package above it: the
// page's signals nothing but each other, the core's files nothing of what makes or finds elements, neither a name of the DOM. Holds before the move (all in
// this folder) and after it (packages/reactive/src/page, packages/core/src/page): a file is read where it is.
// usage: node sides.mjs [this folder]; prints what crosses, and exits 1 if anything does, or if a file of the lists is nowhere.
import { existsSync, readFileSync } from "node:fs";
import { resolve } from "node:path";
import { fileURLToPath } from "node:url";

const folder = resolve(process.argv[2] ?? fileURLToPath(new URL("./", import.meta.url))), packages = resolve(folder, "../..");
/** `velvet/reactive`'s half for a page. */
export const REACTIVE = ["signal", "state", "frame", "view", "scopes", "owner", "replace"];
/** `velvet/core`'s: what knows no element. All other files are `velvet/web`'s, or its router's. */
export const CORE = ["own-path", "props", "stores", "watch", "ref", "dev", "data", "refresh", "sent", "cx", "part", "component", "begins", "scope"];
/** What only a page has. (A type of a program's own, `Element` of JSX, is none of these.) */
const DOM = /\b(document|Document|window|location|history|HTML[A-Za-z]*Element|addEventListener|removeEventListener|MutationObserver|Node|Text|Comment|Range)\b/;
const side = (name) => (REACTIVE.includes(name) ? 0 : CORE.includes(name) ? 1 : 2);
const names = ["velvet/reactive", "velvet/core", "velvet/web"];
/** Where a file of the lists is: in its package once it has moved, else here. */
export const placeOf = (name, all = packages, here = folder) => {
  const moved = `${all}/${["reactive", "core"][side(name)]}/src/page/${name}.ts`;
  return existsSync(moved) ? moved : `${here}/${name}.ts`;
};
/** Whose file an import names: one beside it, or another package's page folder by its name; 3: something else, which no file below web may take. */
const from = (path) => {
  const m = /^(?:\.|velvet\/(?:reactive|core)\/page)\/([a-z-]+)$/.exec(path);
  return m === null ? 3 : side(m[1]);
};
function check() {
  let crossed = 0;
  for (const name of [...REACTIVE, ...CORE]) {
    const at = placeOf(name), own = side(name), file = at.slice(packages.length + 1);
    if (!existsSync(at)) {
      crossed++;
      console.log(`${name}.ts (${names[own]}) is nowhere`);
      continue;
    }
    const text = readFileSync(at, "utf8");
    for (const [, path] of text.matchAll(/^(?:import|export) (?:[^;]*? from )?"([^"]+)";/gms)) {
      if (from(path) > own) {
        crossed++;
        console.log(`${file} (${names[own]}) takes from ${path}${from(path) < 3 ? ` (${names[from(path)]})` : ""}`);
      }
    }
    text.split("\n").forEach((line, i) => {
      const code = line.replace(/\/\/.*$|\/\*\*.*?\*\/|^\s*\*.*$/g, "").replace(/"[^"]*"|'[^']*'|`[^`]*`/g, '""');
      const found = code.match(DOM);
      if (found !== null) {
        crossed++;
        console.log(`${file}:${i + 1} (${names[own]}) names ${found[1]}`);
      }
    });
  }
  console.log(crossed === 0 ? `the page's half: none of ${REACTIVE.length + CORE.length} files takes from a package above its own` : `the page's half: ${crossed} that cross`);
  return crossed === 0;
}
if (resolve(process.argv[1]) === fileURLToPath(import.meta.url)) process.exit(check() ? 0 : 1);
