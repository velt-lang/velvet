# velvet/sound

Sounds from files or made from nothing, and a mixer that plays many at once, in groups and in space.

**Runs on:** macOS (Apple chips), Windows 11 (x64) and Linux (x64); in a browser with `velvet/wasm`, which is new ([which browsers were tried](https://github.com/velt-lang/velvet/blob/main/docs/framework/browsers.md)). (Core Audio, WASAPI, PipeWire or ALSA.)

```sh
velt add velvet/sound
```

In `package.velt`: `allowNative: ["velvet/files", "velvet/sound"]`, as Velt asks before it uses a package's C.

```ts
import { Mixer, tone } from "velvet/sound";

async function main() {
  const mixer = new Mixer();
  mixer.start();
  const coin = tone({ pitch: 988.0, seconds: 0.08 }, { pitch: 1319.0, seconds: 0.3, after: 0.08 });
  mixer.play(coin);
  await new Promise<void>((done) => setTimeout(done, 500));
  mixer.close();
}
```

`Sound.load` reads a short file whole, `Track.open` a long one while it plays: WAV, FLAC and MP3 on every system.
