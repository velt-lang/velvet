// common: a page that says hello, beside a program that only prints: how long a check and a release build take after a change, and which of our
// packages the page takes in. usage: node hello.mjs <package> <its folder> <a folder to work in>; prints as page.mjs does.

import { spawnSync } from "node:child_process";
import { existsSync, mkdirSync, readFileSync, writeFileSync } from "node:fs";
import { relative, resolve } from "node:path";
import { fileURLToPath } from "node:url";

const [name, folder, work] = process.argv.slice(2).map((p, i) => (i === 0 ? p : resolve(p)));
const manifest = (called, more) => `import type { Package } from "velt/package";\n\nexport const pkg: Package = { name: "${called}", version: "0.0.1", entry: "main.velt"${more} };\n`;
// What the program needs beside the package itself: of what the common apps need (common/run/gather.mjs) only what it names, as an app would.
const drive = readFileSync(`${folder}/hello-drive.velt`, "utf8");
const more = existsSync(`${folder}/program.json`) ? JSON.parse(readFileSync(`${folder}/program.json`, "utf8")) : {}, root = fileURLToPath(new URL("../../", import.meta.url));
const needs = { [name]: folder, ...Object.fromEntries(Object.entries(more.dependencies ?? {}).filter(([n]) => drive.includes(`"${n}"`) || drive.includes(`"${n}/`)).map(([n, path]) => [n, resolve(root, path)])) };
const dependencies = Object.entries(needs).map(([n, path]) => `"${n}": { path: ${JSON.stringify(relative(`${work}/hello`, path))} }`).join(", ");
const programs = {
  hello: [`, dependencies: { ${dependencies} }, jsx: { importSource: "${name}" }`,
    (n) => `import { component } from "${name}";\nimport { whole } from "./drive";\n\nconst App = component(() => () => <main><h1>Hello ${n}</h1></main>);\n\nasync function main() {\n  console.log(await whole(<App />));\n}\n`],
  empty: ["", (n) => `async function main() {\n  console.log("hello ${n}");\n}\n`],
};
const velt = (at, ...args) => {
  const begun = process.hrtime.bigint(), done = spawnSync("velt", args, { cwd: at, encoding: "utf8" });
  if (done.status !== 0) throw new Error(`velt ${args.join(" ")} in ${at}:\n${done.stdout}${done.stderr}`);
  return Number(process.hrtime.bigint() - begun) / 1e6;
};
const ms = {};
for (const [who, [more, main]] of Object.entries(programs)) {
  const at = `${work}/${who}`;
  mkdirSync(at, { recursive: true });
  writeFileSync(`${at}/package.velt`, manifest(who, more));
  if (who === "hello") writeFileSync(`${at}/drive.velt`, drive);
  for (let i = 0; i < 6; i++) {
    writeFileSync(`${at}/main.velt`, main(`${process.pid}-${i}`));
    const check = velt(at, "check"), build = velt(at, "build", "--release", "-o", "program");
    // The first fills what is kept.
    if (i > 0) for (const [what, t] of [["check", check], ["build", build]]) (ms[`hello ${what}`] ??= {})[who] = Math.min(ms[`hello ${what}`][who] ?? Infinity, t);
  }
}
const lock = JSON.parse(readFileSync(`${work}/hello/velt.lock.json`, "utf8"));
const taken = lock.packages.map((p) => p.name).filter((n) => n !== "hello"), engine = taken.filter((n) => !/^velvet(\/(core|reactive|web|web\/html|web\/ssr))?$/.test(n));
const out = Object.fromEntries(Object.entries(ms).map(([k, v]) => [k, [v.hello, v.empty]]));
out["hello takes in others' packages"] = [engine.length, null];
if (engine.length > 0) console.error(`     a hello page takes in ${engine.join(", ")}`);
console.log(JSON.stringify(out));
