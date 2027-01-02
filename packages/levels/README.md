# velvet/3d/levels

A game's levels as data files: what stands where. Code says how each kind of thing behaves, and a level that is saved is seen in the running game.

**Runs on:** macOS (Apple chips), Windows 11 (x64) and Linux (x64).

```sh
velt add velvet/3d/levels
```

In `package.velt`: `allowNative: ["velvet/files"]`, as Velt asks before it uses a package's C.

```ts
import { utf8Encode } from "velt/encoding";
import { kind, openLevel, Placed } from "velvet/3d/levels";

class Game {
  readonly lamps: string[] = [];
}

class Lamp extends Placed {}

const LAMP = kind("lamp", { light: 1.0 }, {
  make: (game: Game, thing) => {
    game.lamps.push(`${thing.id} ${thing.values.light}`);
    return new Lamp();
  },
});

const GARDEN = `{ "format": "velvet-level 1", "things": [
  { "id": "gate", "kind": "lamp", "at": [2, 0, 1], "light": 3 }
] }`;

async function main() {
  const game = new Game();
  const level = await openLevel("garden", { game, kinds: [LAMP], read: async (_) => utf8Encode(GARDEN) });
  console.log(level.count, game.lamps.join());
}
```

```text
1 gate 3
```
