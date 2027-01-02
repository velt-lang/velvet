// scripts/outside (tool): what icons weigh. usage: node many.mjs <new folder> <folder of installed packages>, with the trial's registry and home set.
// It makes a package `many` of 51 marks in one file, each an export of its own, publishes it, and builds the same server and the same page's script with
// none of them, with one and with fifty. A mark that an app doesn't name must not be in what is built; an app that takes all 51 in one table shows that
// this would be seen. Said are the bytes of the program (as a release) and of the script.
// $COMMON_NODE, as for page.mjs.

import { execFile } from "node:child_process";
import { mkdirSync, readFileSync, statSync, writeFileSync } from "node:fs";
import { join, resolve } from "node:path";
import { gzipSync } from "node:zlib";
import { promisify } from "node:util";
import { fileURLToPath } from "node:url";
import { pageScript } from "./page-script.mjs";

const [work, installed] = process.argv.slice(2).map((p) => resolve(p));
const limit = fileURLToPath(new URL("../limit.pl", import.meta.url));
const ALL = 51, run = promisify(execFile);
const velt = (cwd, ...words) => run("perl", [limit, "900", "velt", ...words], { cwd, maxBuffer: 1 << 24 }).catch((e) => { throw new Error(`many: velt ${words.join(" ")}: ${e.stdout}${e.stderr}`); });
const file = (path, text) => { mkdirSync(join(path, ".."), { recursive: true }); writeFileSync(path, text); };
const manifest = (name, rest) => `import type { Package } from "velt/package";\n\nexport const pkg: Package = { name: "${name}", version: "1.0.0", ${rest} };\n`;

/** A mark's path data, which no other has any long part of: some 200 letters, as an icon of a set has. */
function path(n) {
  let d = `M${n}.${1000 + n} 2`;
  for (let i = 1; d.length < 200; i++) d += `L${(n * 7 + i * 3) % 24}.${(n * 7919 + i * 104729) % 9000 + 1000} ${(n + i * 5) % 24}`;
  return `${d}Z`;
}
/** The part by which a mark is looked for. */
const sign = (n) => path(n).slice(0, 60);
const numbers = (count) => Array.from({ length: count }, (_, i) => i + 1);

const many = join(work, "many");
file(join(many, "package.velt"), manifest("many", 'dependencies: { "outlines": "^1.0.0" }'));
file(join(many, "src/lib.velt"), `import type { Outline } from "outlines";\n\n${numbers(ALL).map((n) => `export const mark${n}: Outline = { box: 24, d: "${path(n)}" };`).join("\n")}\n`);
await velt(many, "install");
await velt(many, "publish");

/** Installs, one app after the other: on Windows two at once can't put the same package into the cache. */
let last = Promise.resolve();
const install = (folder) => (last = last.then(() => velt(folder, "install")));

/** An app that names `count` of the marks; `table`: all of them, in one. (Its program has the ending that Windows would add.) */
async function app(name, count, table = false) {
  const folder = join(work, name), used = numbers(count).map((n) => `mark${n}`);
  file(join(folder, "package.velt"), manifest(name, 'jsx: { importSource: "velvet/web" }, dependencies: { "many": "^1.0.0", "outlines": "^1.0.0", "outlines/web": "^1.0.0", "velvet/web": "^0.1.0", "velvet/web/ssr": "^0.1.0" }'));
  const named = used.length === 0 ? "" : `import { ${used.join(", ")} } from "many";\n`;
  const shown = table ? `{[${used.join(", ")}].map((one) => <Icon key={one.d} outline={one} size={20} />)}` : used.map((mark) => `<Icon outline={${mark}} size={20} />`).join("\n      ");
  file(join(folder, "src/page.velt"), `import { component } from "velvet/web";\nimport { Icon } from "outlines/web";\nimport { ring } from "outlines/set";\n${named}\nexport const Page = component<{}>(() => () => (\n    <p>\n      <Icon outline={ring} size={20} />\n      ${shown}\n    </p>\n));\n`);
  file(join(folder, "src/main.velt"), 'import { pageText, ServerOut } from "velvet/web/ssr";\nimport { Page } from "./page";\n\nasync function main() {\n  const out = new ServerOut(new Request("http://localhost/"), new AbortController().signal);\n  console.log(await pageText((to) => Page({}, to), out));\n}\n');
  await install(folder);
  const program = join(folder, "program.exe"), script = join(folder, "page.js");
  await velt(folder, "build", "src/main.velt", "--release", "--backend", "cranelift", "-o", program);
  await pageScript({ app: folder, installed, contents: 'import { start } from "velvet"; import { Page } from "./src/page.velt"; start(Page, document.getElementById("app"));', outfile: script });
  const { stdout: html } = await run(program);
  const js = readFileSync(script), bytes = readFileSync(program);
  const inside = (where) => numbers(ALL).filter((n) => where.includes(sign(n))).length;
  return { count, program: statSync(program).size, script: js.length, gzip: gzipSync(js, { level: 9 }).length, html: inside(html), inProgram: inside(bytes), inScript: inside(js) };
}

const [none, one, fifty, table] = await Promise.all([app("none", 0), app("one", 1), app("fifty", 50), app("table", ALL, true)]);
for (const a of [none, one, fifty, table]) {
  for (const [where, found] of [["page", a.html], ["program", a.inProgram], ["script", a.inScript]]) {
    if (found !== a.count) throw new Error(`many: an app that names ${a.count} marks has ${found} of the ${ALL} in its ${where}`);
  }
}
const more = (a, what) => `${a[what] - none[what]}`;
console.log(`many: none of a set's marks is in an app that doesn't name it. Bytes more with 1 and with 50: the program ${more(one, "program")} and ${more(fifty, "program")}, the script ${more(one, "script")} and ${more(fifty, "script")} (gzip ${more(one, "gzip")} and ${more(fifty, "gzip")})`);
