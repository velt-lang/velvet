# velvet/tune

Tools for development: choose something in the running app, change its values, see them in the next picture, and they are written into the source. Only an app that is
built with it has any of it. **Not published yet** (`private: true`). It works in Velvet's own gallery, by `scripts/tune.sh` of the repository, which makes the marked copy of the sources; for any
app it is on its way.

**Runs on:** macOS (Apple chips), Windows 11 (x64) and Linux (x64).

```sh
velt add velvet/native
velt add velvet/tune
```

In `package.velt`: `jsx: { importSource: "velvet/native" }`, and `allowNative: ["velvet/gpu", "velvet/platform", "velvet/text"]`, as Velt asks before
it uses a package's C.

```tsx
import { component, run } from "velvet/native";
import { Tune } from "velvet/tune";

const Page = component(() => () => <text>Tune me</text>);

async function main() {
  await run({ title: "tuned", width: 900.0, height: 600.0 }, () => (
    <Tune sources="src" copy="target/pages">
      <Page />
    </Tune>
  ));
}
```
