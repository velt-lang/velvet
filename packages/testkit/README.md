# velvet/testkit

Draws TSX of `velvet/native` without a window, so that a test can look at it, press in it, and compare it with the picture that was kept (`velvet/golden`).

**Runs on:** macOS (Apple chips), Windows 11 (x64) and Linux (x64). It takes a graphics card, or Vulkan's in software.

```sh
velt add velvet/native
velt add --dev velvet/testkit
```

In `package.velt`: `jsx: { importSource: "velvet/native" }`, and `allowNative: ["velvet/gpu", "velvet/platform", "velvet/text"]`, as Velt asks before
it uses a package's C.

```tsx
// tests/box.test.velt
import { expect, it } from "velt/test";
import { rgb } from "velvet/native";
import { picture } from "velvet/testkit";

it("is blue all over", () => {
  const drawn = picture(20.0, 20.0, () => <view style={{ width: 20, height: 20, background: rgb(0x0000ff) }} />);
  // (Two pixels a point.)
  expect(`${drawn.width} ${drawn.pixels.slice(0, 3).join()}`).toBe("40 0,0,255");
});
```
