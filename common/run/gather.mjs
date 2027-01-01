// common: puts a program of the common apps together. usage: [ONLY=<apps>] [LEFT_OUT=<apps>] [WITH=<apps>] node gather.mjs <package> <its folder> <to> <main file, "server/main.velt">
// common/run/steps.velt and target.velt go with it, for a target written in Velt. The files are copied, since the package a file lies in says whose JSX it is; `velvet` becomes the target's name in the copies.

import { copyFileSync, existsSync, mkdirSync, readdirSync, readFileSync, writeFileSync } from "node:fs";
import { basename, dirname, relative, resolve } from "node:path";
import { fileURLToPath } from "node:url";

const [name, folder, to, main] = process.argv.slice(2);
const common = fileURLToPath(new URL("../", import.meta.url));
mkdirSync(`${to}/src`, { recursive: true });

/** Only written when it is another one, so that a build that has nothing to do stays quick. */
function put(file, text) {
  if (!existsSync(file) || readFileSync(file, "utf8") !== text) writeFileSync(file, text);
}
const copy = (from, file) => put(file, readFileSync(from, "utf8").replace(/from "velvet(\/[\w/]+)?"/g, (_, sub) => `from "${name}${sub ?? ""}"`));

// What the program itself needs beside the framework, and the apps it can't have yet, with the reason: program.json.
const more = existsSync(`${folder}/program.json`) ? JSON.parse(readFileSync(`${folder}/program.json`, "utf8")) : {};
// What one main file alone needs of Velt's own packages, or can't have, stands beside it, under its name: server/listen.json, bench/server.json.
const own = `${common}${main.replace(/\.velt$/, ".json")}`;
if (existsSync(own)) {
  const mine = JSON.parse(readFileSync(own, "utf8"));
  more.velt = { ...more.velt, ...mine.velt };
  more.without = { ...more.without, ...mine.without };
}
// $ONLY: the apps that the program has and no others, "calls,send"; $LEFT_OUT: those it hasn't. What is written is compared between such programs.
const only = process.env.ONLY ? process.env.ONLY.split(",") : null;
for (const left of process.env.LEFT_OUT ? process.env.LEFT_OUT.split(",") : []) more.without = { ...more.without, [left]: "left out" };
// $WITH: the apps that it has though its list leaves them out.
for (const kept of process.env.WITH ? process.env.WITH.split(",") : []) if (more.without) delete more.without[kept];
const apps = readdirSync(`${common}apps`).filter((f) => /\.tsx?$/.test(f) && !(basename(f, ".tsx") in (more.without ?? {})) && (only === null || !f.endsWith(".tsx") || only.includes(basename(f, ".tsx"))));
for (const f of apps) copy(`${common}apps/${f}`, `${to}/src/${f}`);
for (const f of readdirSync(`${common}${dirname(main)}`)) if (/\.(velt|tsx?)$/.test(f)) copy(`${common}${dirname(main)}/${f}`, `${to}/${f}`);
for (const f of ["steps.velt", "target.velt"]) copy(`${common}run/${f}`, `${to}/${f}`);
if (existsSync(`${folder}/drive.velt`)) copyFileSync(`${folder}/drive.velt`, `${to}/drive.velt`);

const names = apps.filter((f) => f.endsWith(".tsx")).map((f) => basename(f, ".tsx")), upper = (n) => n[0].toUpperCase() + n.slice(1);
put(`${to}/apps.velt`, `// Made by common/run/gather.mjs: every common app by its name.

import type { Element } from "${name}";
${names.map((n) => `import { App as ${upper(n)} } from "./src/${n}.tsx";`).join("\n")}

export function appOf(name: string): Element | null {
  switch (name) {
${names.map((n) => `    case "${n}":\n      return <${upper(n)} />;`).join("\n")}
    default:
      return null;
  }
}
`);
// (With / on Windows too: the path is written into a package file, where a \ begins something else.)
const at = (path) => relative(resolve(to), resolve(path)).replaceAll("\\", "/");
const needs = { [name]: at(folder), ...Object.fromEntries(Object.entries(more.dependencies ?? {}).map(([n, path]) => [n, at(`${common}../${path}`)])) };
// Velt's own packages that are in no registry yet, by their folder among them: "velt": { "velt/net/http/server": "http-server" }. scripts/env.sh says where they are.
// Only a program whose main file imports one has it: the others build on a machine that hasn't fetched them.
const entry = readFileSync(`${common}${main}`, "utf8");
for (const [n, sub] of Object.entries(more.velt ?? {})) {
  if (!entry.includes(`from "${n}"`)) continue;
  if (!process.env.VELT_PACKAGES) {
    console.error(`gather: ${n} is one of Velt's own packages, and they aren't on this machine: scripts/framework-toolchain.sh fetches them (then source scripts/env.sh again)`);
    process.exit(1);
  }
  needs[n] = `${process.env.VELT_PACKAGES}/${sub}`;
}
put(`${to}/package.velt`, `import type { Package } from "velt/package";

export const pkg: Package = {
  name: "common-${basename(to)}",
  version: "0.0.1",
  entry: "${basename(main)}",
  allowNative: ${JSON.stringify(more.allowNative ?? [])},
  dependencies: {
${Object.entries(needs).map(([n, path]) => `    "${n}": { path: "${path}" },`).join("\n")}
  },
  jsx: { importSource: "${name}" },
};
`);
put(`${to}/without.json`, JSON.stringify(more.without ?? {}));
