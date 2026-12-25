// textmate, a tool: writes down the grammars of VS Code's extensions as the tests and the other tools take them: which scope is
// in which file, and what the extension says of its language.
//   node packages/textmate/tools/languages.mjs <vscode>/extensions <languages.json>
//   node packages/textmate/tools/languages.mjs <vscode>/extensions <languages.json> <scope> …
// With scopes only those are taken, and their files are copied beside `languages.json`.

import { copyFileSync, existsSync, readdirSync, readFileSync, writeFileSync } from "node:fs";
import { basename, dirname, join, relative } from "node:path";

const [extensions, out, ...wanted] = process.argv.slice(2);
const KINDS = { other: 0, comment: 1, string: 2, regex: 3 };

const manifests = [];
for (const name of readdirSync(extensions).sort()) {
  const file = join(extensions, name, "package.json");
  if (existsSync(file)) {
    manifests.push({ folder: join(extensions, name), contributes: JSON.parse(readFileSync(file, "utf8")).contributes ?? {} });
  }
}

// Numbers for the languages, from 1 on, and the endings of their files.
const numbers = new Map();
const endings = new Map();
for (const { contributes } of manifests) {
  for (const l of contributes.languages ?? []) {
    if (!numbers.has(l.id)) {
      numbers.set(l.id, numbers.size + 1);
      endings.set(l.id, []);
    }
    endings.get(l.id).push(...(l.extensions ?? []), ...(l.filenames ?? []));
  }
}

const grammars = [];
const injections = new Map();
for (const { folder, contributes } of manifests) {
  for (const g of contributes.grammars ?? []) {
    for (const target of g.injectTo ?? []) {
      injections.set(target, [...(injections.get(target) ?? []), g.scopeName]);
    }
    if (wanted.length > 0 && !wanted.includes(g.scopeName)) {
      continue;
    }
    const embedded = Object.entries(g.embeddedLanguages ?? {});
    const kinds = Object.entries(g.tokenTypes ?? {});
    const file = join(folder, g.path);
    const copy = join(dirname(out), basename(file));
    if (wanted.length > 0) {
      copyFileSync(file, copy);
    }
    grammars.push({
      scope: g.scopeName,
      path: relative(dirname(out), wanted.length > 0 ? copy : file),
      language: numbers.get(g.language) ?? 0,
      endings: endings.get(g.language) ?? [],
      embeddedScopes: embedded.map(([scope]) => scope),
      embeddedLanguages: embedded.map(([, id]) => numbers.get(id) ?? 0),
      kindSelectors: kinds.map(([selector]) => selector),
      kinds: kinds.map(([, kind]) => KINDS[kind]),
      balanced: g.balancedBracketScopes ?? ["*"],
      unbalanced: g.unbalancedBracketScopes ?? [],
      injected: [],
    });
  }
}
// VS Code takes the last where two languages have one scope.
const kept = grammars.filter((g, i) => !grammars.slice(i + 1).some((other) => other.scope === g.scope));
for (const g of kept) {
  // An injection into `source` goes into `source.ts` too.
  const parts = g.scope.split(".");
  const all = parts.flatMap((_, i) => injections.get(parts.slice(0, i + 1).join(".")) ?? []);
  g.injected = wanted.length > 0 ? all.filter((s) => wanted.includes(s)) : all;
}
writeFileSync(out, `[\n${kept.map((g) => JSON.stringify(g)).join(",\n")}\n]\n`);
