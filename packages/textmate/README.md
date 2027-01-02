# velvet/textmate

Highlights source text with VS Code's TextMate grammars and colour themes. No window and no editor in it. **Not published yet** (`private: true`).

**Runs on:** wherever Velt does: it has no code of a system. Tested on macOS (Apple chips), Windows 11 (x64) and Linux (x64).

```sh
velt add velvet/textmate
```

```ts
import { Registry, START } from "velvet/textmate";

const NUMBERS = `{ "scopeName": "source.numbers", "patterns": [{ "match": "[0-9]+", "name": "constant.numeric" }] }`;

function main() {
  const registry = new Registry((scope) => scope === "source.numbers" ? NUMBERS : null);
  const { tokens } = registry.grammar("source.numbers")!.scopesOfLine("a 42", START);
  console.log(tokens.map((t) => `${t.start} ${t.scopes.join(" ")}`).join(", "));
}
```

```text
0 source.numbers, 2 source.numbers constant.numeric
```

VS Code's own grammars and themes, as modules: `velvet/code/languages`. What is of others in it: `NOTICE`.
