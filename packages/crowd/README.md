# velvet/3d/crowd

People and enemies who find their ways and go round each other, as a part of a game of `velvet/3d/game`.

**Runs on:** macOS (Apple chips), Windows 11 (x64) and Linux (x64).

```sh
velt add velvet/math
velt add velvet/3d/game
velt add velvet/3d/physics
velt add velvet/3d/crowd
```

In `package.velt`: `allowNative: ["velvet/gpu", "velvet/platform"]`, as Velt asks before it uses a package's C.

```ts
import { Crowd, Ground } from "velvet/3d/crowd";
import { Game } from "velvet/3d/game";
import { Shape, World } from "velvet/3d/physics";
import { vec3 } from "velvet/math";

function main() {
  const bodies = new World();
  bodies.add({ type: "fixed", shape: Shape.box(20.0, 1.0, 20.0), position: vec3(0.0, -0.5, 0.0) });
  const ground = new Ground();
  ground.read(bodies);
  ground.build();
  const game = new Game({ physics: (dt) => bodies.step(dt), rate: 60.0 });
  const crowd = game.use(new Crowd(ground));
  const guard = crowd.add({ at: vec3(-4.0, 0.0, 0.0), speed: 2.0 });
  guard.goTo(vec3(4.0, 0.0, 0.0));
  // (A window's pictures call this. Here ten seconds go by.)
  for (let t = 0.0; t < 10.0; t += 1.0 / 60.0) {
    game.frame(t);
  }
  console.log(guard.position.x.toFixed(0));
}
```

```text
4
```
