// common: writes the table of all common apps, as Velt. usage: node pages.mjs <out.velt>
import { readdirSync, writeFileSync } from "node:fs";
import { basename } from "node:path";

const names = readdirSync(new URL("../apps/", import.meta.url)).filter((f) => f.endsWith(".tsx")).map((f) => basename(f, ".tsx"));
writeFileSync(process.argv[2], `// Made by common/run/pages.mjs: every common app by its name.

import type { Element } from "velvet";
${names.map((n) => `import { App as ${n[0].toUpperCase()}${n.slice(1)} } from "./src/${n}.tsx";`).join("\n")}

export function appOf(name: string): Element | null {
  switch (name) {
${names.map((n) => `    case "${n}":\n      return <${n[0].toUpperCase()}${n.slice(1)} />;`).join("\n")}
    default:
      return null;
  }
}
`);
