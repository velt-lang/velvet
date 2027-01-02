# velvet/3d/level-view

A level in 3D for a program that wasn't built with its game: what its kinds look like, as files. For an editor of levels. Young: it may change with each version.

**Runs on:** macOS (Apple chips), Windows 11 (x64) and Linux (x64).

```sh
velt add velvet/3d/level-view
```

In `package.velt`: `allowNative: ["velvet/files", "velvet/gpu", "velvet/media"]`, as Velt asks before it uses a package's C.

```ts
// src/kinds.velt
import { type Looks, shownKinds } from "velvet/3d/level-view";

/** What an editor opens a level with in place of the game's own kinds (`openLevel` of velvet/3d/levels). */
export function kindsOf(looks: Looks) {
  return shownKinds(looks);
}
```

`readLooks` reads the files, and `velvet/3d/level-view/write` is for the game's own tool that writes them.
