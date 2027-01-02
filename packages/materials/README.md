# velvet/3d/materials

Wood, bark, rock and moss worked out by rules, without an image file: functions that run on the graphics card and on the processor, and ready materials made of them.

**Runs on:** macOS (Apple chips), Windows 11 (x64) and Linux (x64).

```sh
velt add velvet/3d
velt add velvet/3d/materials
```

In `package.velt`: `allowNative: ["velvet/files", "velvet/gpu", "velvet/media"]`, as Velt asks before it uses a package's C.

```ts
import { Geometry, World } from "velvet/3d";
import { wood } from "velvet/3d/materials";

function main() {
  const world = new World();
  world.add({ geometry: Geometry.box(1.0, 0.1, 2.0), material: wood() });
}
```
