# velvet/3d/ways

Finds ways: the ground that people can walk on, worked out from the shapes that stand on it, and how they get from here to there. No window and no graphics card in it.

**Runs on:** wherever Velt does: it has no code of a system. Tested on macOS (Apple chips), Windows 11 (x64) and Linux (x64).

```sh
velt add velvet/math
velt add velvet/3d/physics
velt add velvet/3d/ways
```

```ts
import { Shape } from "velvet/3d/physics";
import { Finder, Ground } from "velvet/3d/ways";
import { vec3 } from "velvet/math";

function main() {
  const ground = new Ground({ radius: 0.3, height: 1.8 });
  ground.add(Shape.box(20.0, 1.0, 20.0), vec3(0.0, -0.5, 0.0));
  // A wall in the middle: one has to go around it.
  ground.add(Shape.box(0.4, 3.0, 10.0), vec3(0.0, 1.5, 0.0));
  ground.build();
  const way = new Finder(ground).find(vec3(-4.0, 0.0, 0.0), vec3(4.0, 0.0, 0.0));
  console.log(way.reached, way.length > 12.0);
}
```

```text
true true
```

`velvet/3d/crowd` has many walk along such ways at once.
