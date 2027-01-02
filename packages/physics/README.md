# velvet/3d/physics

A physics engine: bodies, joints, questions such as what a ray hits, characters that walk, cars and landscapes. It knows no window and no graphics card, and the same calls
give the same result.

**Runs on:** wherever Velt does: it has no code of a system. Tested on macOS (Apple chips), Windows 11 (x64) and Linux (x64).

```sh
velt add velvet/3d/physics
```

```ts
import { Shape, vec3, World } from "velvet/3d/physics";

function main() {
  const world = new World();
  world.add({ type: "fixed", shape: Shape.box(50.0, 1.0, 50.0), position: vec3(0.0, -0.5, 0.0) });
  const ball = world.add({ shape: Shape.sphere(0.5), position: vec3(0.0, 5.0, 0.0) });
  for (let i = 0; i < 180; i++) {
    world.step(1.0 / 60.0);
  }
  console.log(world.between(ball, 1.0).position.y.toFixed(1));
}
```

```text
0.5
```
