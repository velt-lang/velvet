# velvet/files

An app's files by their names, whether they lie in its folder `assets`, in another folder, in several laid over each other, or in a package.

**Runs on:** macOS (Apple chips), Windows 11 (x64) and Linux (x64); in a browser with `velvet/wasm`, which is new ([which browsers were tried](https://github.com/velt-lang/velvet/blob/main/docs/framework/browsers.md)).

```sh
velt add velvet/files
```

In `package.velt`: `allowNative: ["velvet/files"]`, as Velt asks before it uses a package's C.

```ts
import { mkdirSync, writeFileSync } from "velt/fs";
import { Folder } from "velvet/files";

async function main() {
  mkdirSync("game/levels", { recursive: true });
  writeFileSync("game/levels/garden.txt", "a pond");
  const files = new Folder("game");
  const bytes = await files.read("levels/garden.txt");
  console.log(files.list("levels/").join(), bytes.length);
}
```

```text
levels/garden.txt 6
```

`assets()` gives the files that lie beside the app's own `package.velt`, in `assets`.
