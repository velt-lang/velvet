# velvet/scene

What a picture shows, as a list in painting order, and what draws it on the graphics card: boxes, shadows, gradients, text, pictures, glass. `velvet/native` paints
with it; by itself it is for whoever draws something of their own.

**Runs on:** macOS (Apple chips), Windows 11 (x64) and Linux (x64); in a browser with `velvet/wasm`, which is new ([which browsers were tried](https://github.com/velt-lang/velvet/blob/main/docs/framework/browsers.md)).

```sh
velt add velvet/gpu
velt add velvet/scene
```

In `package.velt`: `allowNative: ["velvet/gpu", "velvet/text"]`, as Velt asks before it uses a package's C.

```ts
import { Format, Texture, TextureUse } from "velvet/gpu";
import { Renderer, rgb, Scene, WHITE } from "velvet/scene";

function main() {
  const target = Texture.create(64, 64, Format.Rgba8, TextureUse.Target | TextureUse.Read);
  const [scene, renderer] = [new Scene(), new Renderer(Format.Rgba8)];
  scene.begin(64.0, 64.0, 1.0);
  scene.rect(8.0, 8.0, 16.0, 16.0, rgb(0xff0000));
  renderer.render(scene, target, WHITE);
  const pixels = target.read();
  const at = (10 * 64 + 10) * 4;
  console.log(pixels.slice(at, at + 3).join());
}
```

```text
255,0,0
```
