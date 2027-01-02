# velvet/math

Vectors, turns, matrices, and shapes to ask about: rays, boxes, spheres, planes. Metres and radians, y up, right-handed, `f64` everywhere. All
of them are values, so nothing here takes memory.

**Runs on:** wherever Velt does: it has no code of a system. Tested on macOS (Apple chips), Windows 11 (x64) and Linux (x64).

```sh
velt add velvet/math
```

```ts
import { degrees, Quat, vec3 } from "velvet/math";

function main() {
  const ahead = vec3(0.0, 0.0, -2.0);
  const turned = Quat.fromEuler(0.0, degrees(90.0), 0.0).rotate(ahead);
  console.log(turned.x.toFixed(1), ahead.length());
}
```

```text
-2.0 2
```

`velvet/3d` and `velvet/3d/physics` give these types again by the same names: whoever uses one of them needn't name this package.
