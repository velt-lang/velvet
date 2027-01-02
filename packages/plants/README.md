# velvet/3d/plants

Trees that grow by rules and a seed, whole woods of them, and the grass, ferns and ivy between them, for a world of `velvet/3d`. No file comes with it: bark and leaves are
drawn by code.

**Runs on:** macOS (Apple chips), Windows 11 (x64) and Linux (x64).

```sh
velt add velvet/3d
velt add velvet/3d/plants
```

In `package.velt`: `allowNative: ["velvet/files", "velvet/gpu", "velvet/media"]`, as Velt asks before it uses a package's C.

```ts
import { Geometry, vec3, World } from "velvet/3d";
import { barkMaterial, leafMaterial, TreeKind } from "velvet/3d/plants";

function main() {
  const world = new World();
  const oak = TreeKind.oak({ height: 8.0 });
  const tree = oak.grow(7);
  const [wood, leaves] = [new Geometry(tree.wood), new Geometry(tree.leaves!)];
  const [bark, green] = [barkMaterial(oak), leafMaterial(oak)];
  // One tree, shown twice.
  for (const position of [vec3(0.0, 0.0, 0.0), vec3(9.0, 0.0, -4.0)]) {
    world.add({ geometry: wood, material: bark, position });
    world.add({ geometry: leaves, material: green, position });
  }
}
```
