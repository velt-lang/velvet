// web: that no file of the page's half takes anything from a package above its own (docs/framework/page-half-plan.md): the page's signals
// (packages/reactive/src/page) nothing but each other, the core's files (packages/core/src/page) those and each other, and neither a name of the DOM.
// usage: node sides.mjs [the folder packages]; prints what crosses, and exits 1 if anything does.
import { readdirSync, readFileSync } from "node:fs";

const packages = process.argv[2] ?? new URL("../../", import.meta.url).pathname;
/** Each package's folder for a page, and what its files may import beside each other. */
const SIDES = [
  ["velvet/reactive", "reactive/src/page", /^\.\//],
  ["velvet/core", "core/src/page", /^\.\/|^velvet\/reactive\/page\//],
];
/** What only a page has. (A type of a program's own, `Element` of JSX, is none of these.) */
const DOM = /\b(document|window|HTML[A-Za-z]*Element|addEventListener|removeEventListener|Node|Text|Range)\b/;
let crossed = 0, files = 0;
for (const [name, folder, may] of SIDES) {
  for (const file of readdirSync(`${packages}/${folder}`).filter((f) => f.endsWith(".ts") && !f.endsWith(".d.ts")).sort()) {
    const text = readFileSync(`${packages}/${folder}/${file}`, "utf8");
    files++;
    for (const [, from] of text.matchAll(/^(?:import|export) (?:[^;]*? from )?"([^"]+)";/gms)) {
      if (!may.test(from)) {
        crossed++;
        console.log(`${folder}/${file} (${name}) takes from ${from}`);
      }
    }
    text.split("\n").forEach((line, i) => {
      const code = line.replace(/\/\/.*$|\/\*\*.*?\*\/|^\s*\*.*$/g, "").replace(/"[^"]*"|'[^']*'|`[^`]*`/g, '""');
      const found = code.match(DOM);
      if (found !== null) {
        crossed++;
        console.log(`${folder}/${file}:${i + 1} (${name}) names ${found[1]}`);
      }
    });
  }
}
console.log(crossed === 0 && files > 0 ? `the page's half: none of ${files} files takes from a package above its own` : `the page's half: ${crossed} that cross, of ${files} files`);
process.exit(crossed === 0 && files > 0 ? 0 : 1);
