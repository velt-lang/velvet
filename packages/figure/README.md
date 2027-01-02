# velvet/3d/figure

People in a game: they walk, stumble when they are bumped, fall when they are hit, and get up again.

**Runs on:** macOS (Apple chips), Windows 11 (x64) and Linux (x64).

```sh
velt add velvet/math
velt add velvet/3d
velt add velvet/3d/game
velt add velvet/3d/physics
velt add velvet/3d/ragdoll
velt add velvet/3d/figure
```

In `package.velt`: `allowNative: ["velvet/files", "velvet/gpu", "velvet/media", "velvet/platform"]`, as Velt asks before it uses a package's C.

```ts
import { World } from "velvet/3d";
import { FigureKind, Figures } from "velvet/3d/figure";
import { Game } from "velvet/3d/game";
import * as physics from "velvet/3d/physics";
import { dummy } from "velvet/3d/ragdoll";
import { vec3 } from "velvet/math";

function main() {
  const [scene, bodies] = [new World(), new physics.World()];
  bodies.add({ type: "fixed", shape: physics.Shape.box(50.0, 1.0, 50.0), position: vec3(0.0, -0.5, 0.0) });
  const game = new Game({ physics: (dt) => bodies.step(dt), rate: 60.0 });
  const people = game.use(new Figures(scene, bodies));
  // (A wooden doll that comes along. A model of your own is read from a glTF file.)
  const anna = people.add(new FigureKind(dummy()), { position: vec3(0.0, 0.0, 0.0) });
  anna.walk(vec3(1.2, 0.0, 0.0));
  for (let t = 0.0; t < 2.0; t += 1.0 / 60.0) {
    game.frame(t);
  }
  console.log(anna.state);
}
```

```text
walking
```
