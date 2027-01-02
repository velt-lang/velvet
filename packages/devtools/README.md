# velvet/devtools

What an app's pictures cost, and what a game's engine sees: figures over the app that a key shows, and the same for programs. An app that doesn't import it
has none of it.

**Runs on:** macOS (Apple chips), Windows 11 (x64) and Linux (x64).

```sh
velt add velvet/native
velt add velvet/devtools
```

In `package.velt`: `jsx: { importSource: "velvet/native" }`, and
`allowNative: ["velvet/files", "velvet/gpu", "velvet/media", "velvet/platform", "velvet/text"]`, as Velt asks before it uses a package's C.

```tsx
import { FrameStats } from "velvet/devtools";
import { component, run } from "velvet/native";

const Page = component(() => () => (
  <view style={{ padding: 24.0 }}>
    <text>F3 shows what a picture costs</text>
    <FrameStats />
  </view>
));

async function main() {
  await run({ title: "figures", width: 480.0, height: 320.0 }, () => <Page />);
}
```

`velvet/devtools/scene` looks into a game of `velvet/3d/game`, `velvet/devtools/view` into a `<canvas3d>`.
