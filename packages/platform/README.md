# velvet/platform

Windows, input, the clipboard, gamepads and the event loop of each system, in Velt's words. `velvet/native` opens its windows with it; a game that draws
everything itself uses it directly.

**Runs on:** macOS (Apple chips), Windows 11 (x64) and Linux (x64); in a browser with `velvet/wasm`, which is new and tested in Chromium alone.

```sh
velt add velvet/platform
```

In `package.velt`: `allowNative: ["velvet/platform"]`, as Velt asks before it uses a package's C.

```ts
import { App } from "velvet/platform";

async function main() {
  await App.run(async (app) => {
    const win = app.openWindow({ title: "events", width: 320.0, height: 200.0 });
    // (null: the window was closed.)
    for (let e = await win.next(); e !== null; e = await win.next()) {
      console.log(e.kind);
    }
  });
}
```
