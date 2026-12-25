// textmate, a tool: writes down what vscode-textmate makes of files, line by line.
//   node packages/textmate/tools/reference.mjs <folder with vscode-textmate> <languages.json> <theme.json> <out.json> <file> …
// What the tests have was made with the files of tests/samples, from the root:
//   node packages/textmate/tools/reference.mjs <folder> packages/textmate/tests/grammars/languages.json \
//     packages/textmate/tests/themes/dark_plus.json packages/textmate/tests/fixtures/samples.json packages/textmate/tests/samples/*.txt

import { closeSync, openSync, writeSync } from "node:fs";
import { dirname, relative } from "node:path";
import { engine, linesOf, scopeFor } from "./engine.mjs";

const [modules, languagesFile, themePath, out, ...files] = process.argv.slice(2);
const { INITIAL, languages, registry, grammar } = await engine(modules, languagesFile, themePath);

const made = openSync(out, "w");
let separator = "[\n";
for (const file of files) {
  // The samples end with .txt, so that nothing takes them for code of ours.
  const scope = scopeFor(languages, file.replace(/\.txt$/, ""));
  const g = scope === null ? null : await grammar(scope);
  if (g === null) {
    console.log(`${file}: no grammar`);
    continue;
  }
  const names = new Map();
  const nameOf = (scopes) => {
    const key = scopes.join(" ");
    if (!names.has(key)) {
      names.set(key, names.size);
    }
    return names.get(key);
  };
  const tokens = [];
  const scopes = [];
  let state = INITIAL;
  for (const line of linesOf(file)) {
    const plain = g.tokenizeLine(line, state);
    const packed = g.tokenizeLine2(line, state);
    scopes.push(plain.tokens.flatMap((t) => [t.startIndex, nameOf(t.scopes)]));
    tokens.push([...packed.tokens].map((n) => n | 0));
    state = packed.ruleStack;
  }
  writeSync(
    made,
    separator +
      JSON.stringify({
        path: relative(dirname(out), file),
        scope,
        palette: Array.from(registry.getColorMap(), (c) => c ?? ""),
        names: [...names.keys()],
        tokens,
        scopes,
      }),
  );
  separator = ",\n";
}
writeSync(made, "\n]\n");
closeSync(made);
