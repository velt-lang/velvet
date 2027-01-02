# velvet/3d/game/thumbs

The controls of a game on a touch screen, drawn over its picture: a stick while a thumb holds it, and the buttons. `Input.thumbs()` of `velvet/3d/game` says
where they are.

**Runs on:** macOS (Apple chips), Windows 11 (x64) and Linux (x64), where its tests draw it; phones are on their way.

```sh
velt add velvet/gpu
velt add velvet/3d/game
velt add velvet/3d/game/thumbs
```

In `package.velt`: `allowNative: ["velvet/gpu", "velvet/platform"]`, as Velt asks before it uses a package's C.

```ts
// src/controls.velt
import { Input } from "velvet/3d/game";
import { Thumbs } from "velvet/3d/game/thumbs";
import type { Texture } from "velvet/gpu";

const thumbs = new Thumbs({ symbols: { jump: "up" } });

/** After the game's own picture. */
export function drawControls(target: Texture, scale: f64, input: Input, seconds: f64): void {
  thumbs.draw(target, scale, input.thumbs(), seconds);
}
```
