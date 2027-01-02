# velvet/pictures

A picture for a window by its name, out of an app's files or a package's: read and decoded on other threads, and back by itself when the graphics card was lost.

**Runs on:** macOS (Apple chips), Windows 11 (x64) and Linux (x64).

```sh
velt add velvet/files
velt add velvet/native
velt add velvet/pictures
```

In `package.velt`: `jsx: { importSource: "velvet/native" }`, and
`allowNative: ["velvet/files", "velvet/gpu", "velvet/media", "velvet/platform", "velvet/text"]`, as Velt asks before it uses a package's C.

```tsx
import { assets } from "velvet/files";
import { run } from "velvet/native";
import { loadImage } from "velvet/pictures";

async function main() {
  // (`assets/anna.jpg`, beside package.velt.)
  const photo = await loadImage("anna.jpg", { from: assets()! });
  await run({ title: "Anna", width: 320.0, height: 240.0 }, () => (
    <view style={{ width: 320.0, height: 240.0, image: photo.value }} />
  ));
}
```
