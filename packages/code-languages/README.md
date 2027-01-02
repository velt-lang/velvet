# velvet/code/languages

The languages and colour themes that VS Code comes with, and Velt's, for `velvet/code`. Each is a module of its own, and a program carries those that it
imports. **Not published yet** (`private: true`).

**Runs on:** macOS (Apple chips), Windows 11 (x64) and Linux (x64).

```sh
velt add velvet/code/languages
```

In `package.velt`: `allowNative: ["velvet/gpu", "velvet/platform", "velvet/text"]`, as Velt asks before it uses a package's C.

```ts
import { languageOf } from "velvet/code/languages";
import { typescript } from "velvet/code/languages/typescript";

function main() {
  console.log(languageOf("main.ts"), typescript.id);
}
```

```text
typescript typescript
```

The grammars and themes are others' work: `NOTICE` says whose each is and under which licence. Who hands on a program with one of them hands on its licence too.
