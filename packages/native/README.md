# velvet/native

Native apps in TSX: elements, styles and events in a window that Velvet lays out and draws itself, on the graphics card. No browser and no web view inside.

**Runs on:** macOS (Apple chips), Windows 11 (x64) and Linux (x64); in a browser with `velvet/wasm`, which is new ([which browsers were tried](https://github.com/velt-lang/velvet/blob/main/docs/framework/browsers.md)).

```sh
velt add velvet/native
```

In `package.velt`: `jsx: { importSource: "velvet/native" }`, and `allowNative: ["velvet/gpu", "velvet/platform", "velvet/text"]`, as Velt asks before
it uses a package's C.

```tsx
import { component, rgb, run, signal } from "velvet/native";

const Counter = component(() => {
  const count = signal<i64>(0);
  return () => (
    <view style={{ padding: 24.0, gap: 12.0 }}>
      <text>Count: {count.value}</text>
      <view
        style={{ padding: 8.0, radius: 6.0, background: rgb(0x3355aa), hover: { background: rgb(0x4466cc) } }}
        onPress={() => {
          count.value++;
        }}
      >
        <text>Add</text>
      </view>
    </view>
  );
});

async function main() {
  await run({ title: "counter", width: 320.0, height: 200.0 }, () => <Counter />);
}
```

[All styles and events](https://github.com/velt-lang/velvet/blob/main/docs/styles.md), and [an app in a window](https://github.com/velt-lang/velvet/blob/main/docs/window.md), step by step.
`velt dev` keeps its window open and brings in what you save. Buttons, fields and tables with a look: `velvet/kit`. 3D in a page: `velvet/canvas3d`.
