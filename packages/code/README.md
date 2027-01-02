# velvet/code

A code editor for a window of `velvet/native`: `<CodeEditor document={…} />` shows and edits a text of any size. **Not published yet** (`private: true`).

**Runs on:** macOS (Apple chips), Windows 11 (x64) and Linux (x64).

```sh
velt add velvet/native
velt add velvet/code
```

In `package.velt`: `jsx: { importSource: "velvet/native" }`, and `allowNative: ["velvet/gpu", "velvet/platform", "velvet/text"]`, as Velt asks before
it uses a package's C.

```tsx
import { CodeDocument, CodeEditor } from "velvet/code";
import { component, run } from "velvet/native";

const document = new CodeDocument("const a = 1;\n");
const Page = component(() => () => <CodeEditor document={document} style={{ grow: 1.0 }} />);

async function main() {
  await run({ title: "code", width: 640.0, height: 400.0 }, () => <Page />);
}
```

Colours for a language: `velvet/code/languages`.
