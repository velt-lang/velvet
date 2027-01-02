# velvet/packs

Many files in one, found by name and read in pieces by any thread: a `Pack` is a `Files` of `velvet/files`. **Not published yet** (`private: true`).

**Runs on:** macOS (Apple chips), Windows 11 (x64) and Linux (x64).

```sh
velt add velvet/files
velt add velvet/packs
```

In `package.velt`: `allowNative: ["velvet/files"]`, as Velt asks before it uses a package's C.

```ts
import { mkdirSync, writeFileSync } from "velt/fs";
import { Folder } from "velvet/files";
import { Pack, writePack } from "velvet/packs";

async function main() {
  mkdirSync("game/levels", { recursive: true });
  writeFileSync("game/levels/garden.txt", "a pond");
  await writePack("game.pack", new Folder("game"));
  const game = await Pack.open("game.pack");
  console.log(game.list("").join(), (await game.read("levels/garden.txt")).length);
}
```

```text
levels/garden.txt 6
```
