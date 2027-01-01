// common: whether a style's value that packages/web-html/src/style.ts calls whole stays in its property: random ones, read by a browser. usage: node styles.mjs [seed]
// Each is written as a server does it, between other properties; those have to be as written then, and nothing else may be set.
// $COMMON_NODE: a folder with esbuild (scripts/quick.sh makes it). $BROWSER: the Chromium to use. No network.

import { readFileSync } from "node:fs";
import { createRequire } from "node:module";
import { fileURLToPath, pathToFileURL } from "node:url";

// (A copy with a break in it is tried from the repository's folder.)
const root = process.env.VELVET_ROOT ?? fileURLToPath(new URL("../../", import.meta.url));
const { withBrowser } = await import(pathToFileURL(`${root}/scripts/web/browser.mjs`));
const { transformSync } = createRequire(`${process.env.COMMON_NODE}/`)("esbuild");
const rule = transformSync(readFileSync(new URL("../../packages/web-html/src/style.ts", import.meta.url), "utf8"), { loader: "ts", format: "iife", globalName: "rule" }).code;

/** In the page. Few signs, so that those which matter come together; and many, so that none is forgotten. */
function look(seed) {
  const few = ["url(", "(", ")", "[", "]", "\"", "'", "\u00a0", "\u000b", " ", "a", "/", "*", ",", "\n", "\ufeff"];
  const many = [...few, "\\", "/*", "*/", "URL( ", "1px", "red", "\f", "\r", "\t", "!important", ":", "@", "#", "--", "-->", "<!--", "u\\72l(", "calc(1px + ", "var(--b", "\u0000", "é", "src(", "%", "U+1", "=", "|", "0e3", ";", "{", "}"];
  const names = ["width", "--a", "background", "font-family"];
  // (Math.imul: a plain product is more than a number holds, and the same few values come again and again.)
  const next = (n) => {
    seed = (seed + 0x6d2b79f5) | 0;
    let t = Math.imul(seed ^ (seed >>> 15), 1 | seed);
    t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t;
    return ((t ^ (t >>> 14)) >>> 0) % n;
  };
  const out = [], esc = (s) => s.replace(/&/g, "&amp;").replace(/"/g, "&quot;"), place = document.createElement("div");
  const seen = new Set();
  for (const signs of [few, many]) {
    for (let n = 0; n < 30000; ) {
      let value = next(2) === 0 ? "url(" : "";
      for (let k = 3 + next(7); k > 0; k--) value += signs[next(signs.length)];
      if (!/["'([]/.test(value) || seen.has(value) || !rule.isWhole(value)) continue;
      n++;
      seen.add(value);
      for (const name of names) {
        place.innerHTML = `<p style="top:1px;${esc(`${name}:${value}`)};height:3px;color:red;"></p>`;
        const { style } = place.firstChild;
        const more = [...style].some((s) => !["top", "height", "color", name].includes(s) && !s.startsWith(`${name}-`));
        if (more || style.top !== "1px" || style.height !== "3px" || style.color !== "red") out.push(`${name}: ${JSON.stringify(value)}`);
      }
    }
  }
  return { kept: seen.size, out };
}

let found;
await withBrowser(".", { path: process.env.BROWSER, flags: process.platform === "linux" ? ["--no-sandbox"] : [] }, async (tab) => {
  const { result, exceptionDetails: e } = await tab.send("Runtime.evaluate", { expression: `${rule};(${look})(${Number(process.argv[2] ?? 7)})`, returnByValue: true });
  if (e) throw new Error(e.exception?.description ?? e.text);
  found = result.value;
});
for (const one of found.out.slice(0, 8)) console.log(`RED  it leaves its property: ${one}`);
console.log(`${found.out.length === 0 ? "ok  " : "RED "} ${found.kept} different random values that are whole, ${found.out.length} leave their property`);
process.exit(found.out.length === 0 ? 0 : 1);
