# velvet/3d/fine

Models of millions of triangles, prepared ahead so that a picture draws no more of them than it shows. `velvet/3d` draws what this makes.

**Runs on:** wherever Velt does: it has no code of a system. Tested on macOS (Apple chips), Windows 11 (x64) and Linux (x64).

```sh
velt add velvet/3d/fine
```

```ts
import { cutAt, prepare, trianglesOf } from "velvet/3d/fine";

const SIDE: i64 = 100;

async function main() {
  // A field of hills, 100 by 100 squares of two triangles.
  const positions: f32[] = [];
  const indices: u32[] = [];
  for (let z: i64 = 0; z <= SIDE; z++) {
    for (let x: i64 = 0; x <= SIDE; x++) {
      positions.push(x as f32, (Math.sin((x as f64) * 0.1) * Math.cos((z as f64) * 0.1)) as f32, z as f32);
      if (x < SIDE && z < SIDE) {
        const at = (z * (SIDE + 1) + x) as u32;
        const below = at + ((SIDE + 1) as u32);
        indices.push(at, below, at + 1, at + 1, below, below + 1);
      }
    }
  }
  const model = await prepare({ positions, indices });
  const [all, few] = [trianglesOf(model, cutAt(model, 0.0)), trianglesOf(model, cutAt(model, 0.1))];
  console.log(all.length / 3, few.length < all.length / 2);
}
```

```text
20000 true
```
