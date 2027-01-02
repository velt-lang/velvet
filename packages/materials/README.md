# velvet/3d/materials

Wood, bark, rock and moss worked out by rules, without an image file: functions that run on the graphics card and on the processor, and ready ones made of them.

**Runs on:** macOS (Apple chips), Windows 11 (x64) and Linux (x64).

```sh
velt add velvet/3d/materials
```

In `package.velt`: `allowNative: ["velvet/files", "velvet/gpu", "velvet/media"]`, as Velt asks before it uses a package's C.

```ts
import { vec3f } from "velt/gpu";
import { wood, woodAt } from "velvet/3d/materials";

function main() {
  // What a trunk is like, and then what it is 2 cm from its middle: a `@gpu` function of yours asks the same for each pixel of an image.
  const trunk = wood({ seed: 2 });
  const here = woodAt(vec3f(0.02, 0.0, 0.0), 0.001, trunk);
  console.log(here.color.x > here.color.z ? "more red than blue" : "no wood");
}
```

```text
more red than blue
```
