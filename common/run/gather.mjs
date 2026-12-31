// common: puts a program of the common apps together. usage: node gather.mjs <package> <its folder> <to> <main file, "server/main.velt">
// The files are copied, since the package a file lies in says whose JSX it is; `velvet` becomes the target's name in the copies.

import { copyFileSync, existsSync, mkdirSync, readdirSync, readFileSync, writeFileSync } from "node:fs";
import { basename, dirname, relative, resolve } from "node:path";

const [name, folder, to, main] = process.argv.slice(2);
const common = new URL("../", import.meta.url).pathname;
mkdirSync(`${to}/src`, { recursive: true });

/** Only written when it is another one, so that a build that has nothing to do stays quick. */
function put(file, text) {
  if (!existsSync(file) || readFileSync(file, "utf8") !== text) writeFileSync(file, text);
}
const copy = (from, file) => put(file, readFileSync(from, "utf8").replace(/from "velvet(\/[\w/]+)?"/g, (_, sub) => `from "${name}${sub ?? ""}"`));

const apps = readdirSync(`${common}apps`).filter((f) => /\.tsx?$/.test(f));
for (const f of apps) copy(`${common}apps/${f}`, `${to}/src/${f}`);
for (const f of readdirSync(`${common}${dirname(main)}`)) if (/\.(velt|tsx)$/.test(f)) copy(`${common}${dirname(main)}/${f}`, `${to}/${f}`);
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
put(`${to}/package.velt`, `import type { Package } from "velt/package";

export const pkg: Package = {
  name: "common-${basename(to)}",
  version: "0.0.1",
  entry: "${basename(main)}",
  dependencies: { "${name}": { path: "${relative(resolve(to), resolve(folder))}" } },
  jsx: { importSource: "${name}" },
};
`);
