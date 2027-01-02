# velvet/3d/game

What a game needs beside drawing: actions with names, played with keys, mouse, gamepads and fingers alike; time in steps of one length; cameras; and `Game`,
which runs the parts that a game is made of.

**Runs on:** macOS (Apple chips), Windows 11 (x64) and Linux (x64).

```sh
velt add velvet/3d/game
```

In `package.velt`: `allowNative: ["velvet/gpu", "velvet/platform"]`, as Velt asks before it uses a package's C.

```ts
import { Game, Part } from "velvet/3d/game";

class Clock extends Part {
  seconds: f64 = 0.0;
  override before(dt: f64): void {
    this.seconds += dt;
  }
}

function main() {
  const game = new Game({ rate: 60.0 });
  const clock = game.use(new Clock());
  // (A window's pictures call this, at whatever pace they come. Here they come 50 times a second.)
  for (let t = 0.0; t <= 1.0; t += 0.02) {
    game.frame(t);
  }
  console.log(clock.seconds.toFixed(1));
}
```

```text
1.0
```

[A game, from an empty folder](https://github.com/velt-lang/velvet/blob/main/docs/game.md): a ground, somebody who walks, coins, a sound, settings and a test.
