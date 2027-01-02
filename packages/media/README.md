# velvet/media

PNG and JPEG files as pixels, decoded by the system or, where it has nothing for that, by this package itself.

**Runs on:** macOS (Apple chips), Windows 11 (x64) and Linux (x64); in a browser with `velvet/wasm`, which is new ([which browsers were tried](https://github.com/velt-lang/velvet/blob/main/docs/framework/browsers.md)).

```sh
velt add velvet/media
```

In `package.velt`: `allowNative: ["velvet/media"]`, as Velt asks before it uses a package's C.

```ts
import { readFileBytes } from "velt/fs";
import { decodeAside } from "velvet/media";

async function main() {
  const { width, height, pixels } = await decodeAside(await readFileBytes("photo.jpg"));
  console.log(`${width} x ${height}, ${pixels.length} bytes`);
}
```

It decodes on another thread. For a picture in a window `velvet/pictures` is less to write.
