# velvet/kit

Components with a look for a window of `velvet/native`, light and dark, by the roles of a theme: buttons, fields, tables, trees, dates, colours, toasts.

**Runs on:** macOS (Apple chips), Windows 11 (x64) and Linux (x64); in a browser with `velvet/wasm`, which is new ([which browsers were tried](https://github.com/velt-lang/velvet/blob/main/docs/framework/browsers.md)).

```sh
velt add velvet/native
velt add velvet/kit
```

In `package.velt`: `jsx: { importSource: "velvet/native" }`, and `allowNative: ["velvet/gpu", "velvet/platform", "velvet/text"]`, as Velt asks before
it uses a package's C.

```tsx
import { Badge, Button } from "velvet/kit";
import { component, run, signal } from "velvet/native";

const Likes = component(() => {
  const likes = signal<i64>(0);
  return () => (
    <view style={{ direction: "row", padding: 24.0, gap: 12.0 }}>
      <Button onPress={() => { likes.value++; }}>Like</Button>
      <Badge>{likes.value}</Badge>
    </view>
  );
});

async function main() {
  await run({ title: "likes", width: 320.0, height: 120.0 }, () => <Likes />);
}
```

[All components and what each takes](https://github.com/velt-lang/velvet/blob/main/docs/kit.md).
