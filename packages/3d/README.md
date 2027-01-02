# velvet/3d

A 3D engine: a world of objects, their materials and lights, shadows, fog, bloom, sky, mirrors, glTF models with animation, and the renderer that draws
them. It knows no window and no TSX: `velvet/canvas3d` shows a world in a page, `velvet/3d/game` has what a game needs besides.

**Runs on:** macOS (Apple chips), Windows 11 (x64) and Linux (x64).

```sh
velt add velvet/gpu
velt add velvet/3d
```

In `package.velt`: `allowNative: ["velvet/files", "velvet/gpu", "velvet/media"]`, as Velt asks before it uses a package's C.

```ts
import { Camera, Geometry, Light, Material, Renderer, rgb, vec3, World } from "velvet/3d";
import { Format, Texture, TextureUse } from "velvet/gpu";

function main() {
  const world = new World();
  const material = new Material({ color: rgb(0xd04020), roughness: 0.4 });
  world.add({ geometry: Geometry.sphere(1.0), material });
  world.add({ light: Light.sun({ shadows: true }) });
  const camera = new Camera({ position: vec3(0.0, 0.0, 4.0) });
  // Any texture is a target: a window's picture, or as here one that is read back.
  const target = Texture.create(64, 64, Format.Rgba8, TextureUse.Target | TextureUse.Read);
  new Renderer({ format: Format.Rgba8 }).render(world, camera, target);
  const middle = (32 * 64 + 32) * 4;
  console.log(target.read()[middle] > 0 ? "the ball is there" : "nothing was drawn");
}
```

```text
the ball is there
```
