# velvet/3d/particles

Rain, sparks, steam and dust for a world of `velvet/3d`, worked out on the graphics card. All of one kind are one object of the world.

**Runs on:** macOS (Apple chips), Windows 11 (x64) and Linux (x64).

```sh
velt add velvet/3d
velt add velvet/3d/particles
```

In `package.velt`: `allowNative: ["velvet/files", "velvet/gpu", "velvet/media"]`, as Velt asks before it uses a package's C.

```ts
import { vec3, World } from "velvet/3d";
import { Particles } from "velvet/3d/particles";

function main() {
  const world = new World();
  const sparks = new Particles({ capacity: 2000, rate: 400.0, life: [0.4, 1.0], speed: [2.0, 4.0], gravity: -9.8 });
  world.add({ particles: sparks, position: vec3(0.0, 1.0, 0.0) });
}
```

They go on with the world's own time: `world.time`, before each picture.
