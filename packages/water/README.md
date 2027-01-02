# velvet/3d/water

Water with waves in which things float or sink, for a game of `velvet/3d/game`. What is seen of it and what things float on is the same surface.

**Runs on:** macOS (Apple chips), Windows 11 (x64) and Linux (x64).

```sh
velt add velvet/3d
velt add velvet/3d/game
velt add velvet/3d/physics
velt add velvet/3d/water
```

In `package.velt`: `allowNative: ["velvet/files", "velvet/gpu", "velvet/media", "velvet/platform"]`, as Velt asks before it uses a package's C.

```ts
import { vec3 } from "velvet/3d";
import { Game } from "velvet/3d/game";
import { Shape, World } from "velvet/3d/physics";
import { Floats, Water } from "velvet/3d/water";

function main() {
  const bodies = new World();
  const game = new Game({ physics: (dt) => bodies.step(dt), rate: 60.0 });
  const lake = game.use(new Water({ at: vec3(0.0, 0.0, 0.0), size: [60.0, 60.0], waves: { height: 0.1 } }));
  game.use(new Floats(bodies, lake));
  // (Kilograms in a cubic metre: water has 1000.)
  const crate = bodies.add({ shape: Shape.box(1.0, 1.0, 1.0), position: vec3(0.0, 3.0, 0.0), density: 400.0 });
  for (let t = 0.0; t < 10.0; t += 1.0 / 60.0) {
    game.frame(t);
  }
  const { y } = bodies.between(crate, 1.0).position;
  console.log(y > -0.5 && y < 0.5 ? "it floats" : "it is gone");
}
```

```text
it floats
```

`Sheet` draws it: `game.use(new Sheet(world, lake, camera))`.
