// web: which package each file of the page's half belongs to (docs/framework/page-half-plan.md), and that none takes anything from a package above it: the
// page's signals nothing but each other, the core's files nothing of what makes or finds elements, neither a name of the DOM. The files move when this holds.
// usage: node sides.mjs [folder]; prints what crosses, and exits 1 if anything does.
import { readdirSync, readFileSync } from "node:fs";
import { fileURLToPath } from "node:url";

const folder = process.argv[2] ?? fileURLToPath(new URL("./", import.meta.url));
/** `velvet/reactive`'s half for a page. */
const REACTIVE = ["signal", "state", "frame", "view", "scopes", "owner", "replace"];
/** `velvet/core`'s: what knows no element. All other files are `velvet/web`'s, or its router's. */
const CORE = ["own-path", "props", "stores", "watch", "ref", "dev", "data", "refresh", "sent", "cx", "part", "component", "begins", "scope"];
/** What only a page has. (A type of a program's own, `Element` of JSX, is none of these.) */
const DOM = /\b(document|window|HTML[A-Za-z]*Element|addEventListener|removeEventListener|Node|Text|Range)\b/;
const side = (name) => (REACTIVE.includes(name) ? 0 : CORE.includes(name) ? 1 : 2);
const names = ["velvet/reactive", "velvet/core", "velvet/web"];
let crossed = 0;
for (const file of readdirSync(folder).filter((f) => f.endsWith(".ts") && !f.endsWith(".d.ts")).sort()) {
  const name = file.slice(0, -3), own = side(name), text = readFileSync(`${folder}/${file}`, "utf8");
  if (own === 2) continue;
  for (const [, from] of text.matchAll(/^(?:import|export) [^;]*? from "\.\/([^"]+)";/gms)) {
    if (side(from) > own) {
      crossed++;
      console.log(`${file} (${names[own]}) takes from ${from}.ts (${names[side(from)]})`);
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
console.log(crossed === 0 ? "the page's half: no file takes from a package above its own" : `the page's half: ${crossed} that cross`);
process.exit(crossed === 0 ? 0 : 1);
