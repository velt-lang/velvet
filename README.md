# Velvet

One framework in TSX for apps, pages and games, compiled by [Velt](https://github.com/velt-lang/velt):

- **Windows** on macOS, Windows and Linux, which Velvet lays out and draws itself on the graphics card: no browser and no web view inside.
- **Pages** that a server writes and a script takes over, with functions on the server that are called with their types.
- **2D, 3D and games** on the card, in the same language. iPhone, iPad and Android are on their way.

| ![Hearth, a music player whose window has the shape of the player and burns at its edge](docs/images/hearth.png) | ![Lamplight, a small game: a robot before a bridge between islands that float](docs/images/lamplight.png) |
|---|---|
| [Hearth](apps/player), a music player: a window of its own shape, with a fire drawn by the card | [Lamplight](apps/game), a small game: 3D, physics, sound, a gamepad |

## Your first app

```tsx
import { Button } from "velvet/kit";
import { component, run } from "velvet/native";

const Counter = component(({ signal }) => {
  const count = signal(0);
  return () => (
    <view style={{ padding: 24.0, gap: 12.0, align: "start" }}>
      <text>Count: {count.value}</text>
      <Button onPress={() => { count.value += 1; }}>Add one</Button>
    </view>
  );
});

async function main() {
  await run({ title: "counter", width: 320.0, height: 200.0 }, () => <Counter />);
}
```

`component` takes a function that runs once, and returns what is shown as a second one, which runs again when something it read has changed: here `count`.

It takes [Velt](https://github.com/velt-lang/velt) 0.7.0, and on Linux a Vulkan driver, which most desktops have (Ubuntu's package is `mesa-vulkan-drivers`). In an empty folder, the lines above are `src/main.velt`, and beside `src` stands `package.velt`:

```ts
import type { Package } from "velt/package";

export const pkg: Package = {
  name: "counter",
  version: "0.1.0",
  jsx: { importSource: "velvet/native" },
  allowNative: ["velvet/gpu", "velvet/platform", "velvet/text"],
  dependencies: { "velvet/kit": "^0.1.0", "velvet/native": "^0.1.0" },
};
```

Then

```sh
velt install
velt run
```

opens its window. `velt dev` in place of `velt run` keeps it open and brings in what you save; `velt build --release` makes the fast one.

## And a page

A page's component is written the same way, with HTML's tags:

```tsx
import { component } from "velvet/web";

export const Count = component<{}>(({ signal }) => {
  const pressed = signal(0);
  return () => (
    <button id="count" onClick={() => { pressed.value += 1; }}>
      Pressed {pressed.value} times
    </button>
  );
});
```

The server writes it as `<button id="count">Pressed 0 times</button>`, so it can be read before any script is there. Then the page's script, made from this same
file, takes that button over as it stands, and a press counts. [The first hour](docs/start.md) makes the whole of it, server and all.

## Where it goes on

- **[A page in a browser](docs/start.md)**, the first hour: a server, pages by their address, functions on the server that are called with their types.
- **[An app in a window](docs/window.md)**: pages with a way back, a form, a server, a test, and the app packed. In lists: [styles and events](docs/styles.md), [the kit's components](docs/kit.md).
- **[A whole app](docs/full-stack.md)**: what is kept, signing in, each person's own things.
- **[A package of your own](docs/extending.md)**: components for every target or for one, and C where the system is asked.
- **[A game](docs/game.md)**: a ground, somebody who walks, coins, a sound, settings. [Lamplight](apps/game) is a whole one to read.
- **[Which package is for what](docs/packages.md)**, in a line each: windows, pages, 3D, physics, levels, particles, water and crowds.

## What works where

Velvet is young: names still change. "Yes" means that the tests and the apps of this repository run there. All else says what it is.

| | macOS | Windows | Linux | In a browser | iPhone, iPad, Android |
|---|---|---|---|---|---|
| Tried on | Apple chips | Windows 11, x64 | x64, Wayland and X11; two real cards, NVIDIA and Intel | on Linux alone: pages in Chromium, Firefox and WebKitGTK, windows in Chromium and a little in Firefox ([what works in which](docs/framework/browsers.md)) | an iPad (M4), the simulator of an iPhone, a Pixel 9 Pro XL |
| A window: text, lists, fields, dialogs, the kit | yes | yes | yes | new: small apps and the kit's gallery. It takes WebGPU, and was drawn in Chromium, and in Firefox behind a switch | on its way: a first app on the iPad and the Pixel, a demo of things that move on the iPad; the kit's gallery in simulator and emulator |
| 3D, physics, games | yes | yes; the first picture takes some seconds | yes | new: Lamplight, played by a robot in Chromium | on its way: Lamplight on the iPad, played there by a person; built for Android, not tried |
| Sound | yes | yes | yes | new; nobody has listened yet | on its way |
| Pages with a server | the server: yes | the server: yes | the server: yes | the page: yes, its script made in a checkout of this repository so far | not tried |
| Screen readers | buttons, fields and tables are told, as our tests ask for them by the system's own way; VoiceOver itself wasn't tried | the system is told of buttons and menus, not of fields; no reader was tried | tried with Orca | pages are HTML; a window in a page is told to the browser; no reader was tried | not proved |
| Packed, to hand on | our own apps, and they start; not signed | our own apps, and they start; not signed | yes, tried on clean systems | a window: a folder with the page and its program, for any server with https; a page with its server: an archive for Linux | not yet |

**Not yet, on any of them:** the system's dialog to save a file (one to open is there), a second window for an app of components, a menu bar of the app's own, an icon in the tray. A form or a function of
`velvet/rpc` takes no files, and keeps no connection open (WebSocket). What a server keeps is up to the app, and no database comes with Velvet: [which file of an app changes for one](docs/full-stack-more.md#10-what-comes).

**In your editor:** Velt's [extension for VS Code](https://marketplace.visualstudio.com/items?itemName=andtii.velt); for others, `velt lsp` is the language server.

## Working on Velvet itself

[How to build it and its compiler](docs/working-on-velvet.md), and [how the work is split](docs/epics/README.md).

## Licence

[MIT](LICENSE-MIT) or [Apache 2.0](LICENSE-APACHE), as you choose. Parts of `packages/platform` come from Velt
(`packages/platform/ORIGIN.md`).
