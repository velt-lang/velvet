# velvet/workbench

The frame of a code editor's app: tabs, panels, a palette, and plugins that make up all the rest. **Not published yet** (`private: true`).

**Runs on:** macOS (Apple chips), Windows 11 (x64) and Linux (x64).

```sh
velt add velvet/code
velt add velvet/native
velt add velvet/workbench
```

In `package.velt`: `jsx: { importSource: "velvet/native" }`, and `allowNative: ["velvet/gpu", "velvet/platform", "velvet/text"]`, as Velt asks before
it uses a package's C.

```tsx
import { Typeface } from "velvet/code";
import { run } from "velvet/native";
import { Bench, Workbench } from "velvet/workbench";

async function main() {
  const bench = new Bench({ roots: ["."], languageOf: (_path, _first) => null });
  const type = new Typeface();
  await run({ title: "bench", width: 900.0, height: 600.0 }, () => <Workbench bench={bench} type={type} />);
}
```
