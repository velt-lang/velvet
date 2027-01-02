# Velvet

Native apps and 3D games for **macOS, Windows and Linux** from one source, written in TSX and compiled by
[Velt](https://github.com/velt-lang/velt). No browser and no web view inside: Velvet lays out, draws and plays everything itself, on
the GPU.

![Lamplight, a small game made with Velvet](docs/images/lamplight.png)

```tsx
import { component, rgb, run, signal } from "velvet/native";

const Counter = component(() => {
  const count = signal<i64>(0);
  return () => (
    <view style={{ padding: 24.0, gap: 12.0 }}>
      <text>Count: {count.value}</text>
      <view
        style={{
          padding: 8.0,
          radius: 6.0,
          background: rgb(0x3355aa),
          hover: { background: rgb(0x4466cc) },
        }}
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

- **One language.** Layout, text, drawing, 3D, physics and sound are written in Velt, with C and Objective-C only where they
  meet the system and the GPU, and in the sound's real-time thread.
- **Three systems, one code.** An app never asks which system it is on. Windows, input methods, fonts, the clipboard, gamepads and
  sound are each system's own, kept apart in `native/<os>` folders.
- **Everything on the GPU:** Metal, Direct3D 12 and Vulkan, through [wgpu](https://github.com/gfx-rs/wgpu-native).
- **Interfaces and games together.** Lists, text fields and menus stand beside 3D scenes, physics, sound and gamepads, in the same
  language.
- **Components as in [SignalX](https://github.com/signalxjs/core):** setup runs once and returns the render function; signals say
  what changed.

## Your own app

Velvet is a package, and an app is a project of its own that names it. **It is in no registry yet and nothing is released:** until then a
project finds it in a clone of this repository beside it. Install Velt [as below](#velt) first, and Rust from <https://rustup.rs>, then, in
a folder of your choice:

```sh
git clone https://github.com/velt-lang/velvet
mkdir -p counter/src
cd counter
```

Three files. `package.velt` says what the app is and uses:

```ts
import type { Package } from "velt/package";

export const pkg: Package = {
  name: "counter",
  version: "0.1.0",
  jsx: { importSource: "velvet/native" },
  allowNative: ["velvet/gpu", "velvet/platform", "velvet/text"],
  dependencies: { "velvet/native": "^0.1.0" },
};
```

`package.local.velt` says where Velvet lies on this machine. It isn't committed, and goes away once Velvet is in a registry:

```ts
import type { LocalPackage } from "velt/package";

export const local: LocalPackage = { dependencies: { "velvet/native": { path: "../velvet/packages/native" } } };
```

`src/main.velt` is the example above. Then

```sh
export VELT_TOOLCHAIN=velvet
velt install
velt run
```

builds it and opens its window. The first build also makes [wgpu-native](docs/wgpu-native.md), the library that draws, from its source:
half a minute to a minute, once for each clone, and Velt fetches the C compiler it takes. `velt dev` in place of `velt run` keeps the app
open and brings in what you save, and `velt build --release` makes the fast one.

The app's own files, such as pictures and levels, lie in a folder `assets` beside `package.velt`, and `assets()` of `velvet/files` gives them by name, on
every system.

For a browser, `velt build --release --host velvet/wasm` makes a folder `target/velt/counter-web` with the page and its program, and no JavaScript is yours to
write. It takes some minutes; Velt fetches what it needs for that, and uses an installed clang where it finds one. `scripts/web-app.sh <folder>` in the clone does the
same, puts what belongs on a server into `target/velt/counter-page`, with the app's files, and shows it at an address of this machine. Without the script a server needs
`index.html`, `page.mjs`, `velt_web.mjs`, `velt_modules.mjs`, `hosts` and `program.wasm`, and has to give `.wasm` as `application/wasm`. A page may draw only at an https
address or on the machine itself, and takes a browser with WebGPU. `index.html` is written once: change it as you like.

Velvet's other packages are named in the same way, `"velvet/kit": "^0.1.0"` for the components, and found by that one local file.
`allowNative` lists those with code of the system's; `velt install` names what is missing there. `apps/hello` is such a project, as are most of
`apps/`. Which package is for what: [docs/layers.md](docs/layers.md).

## Three systems

| | macOS | Windows | Linux |
|---|---|---|---|
| Runs on | Apple chips | Windows 11, x64 | x64, Wayland and X11 |
| Graphics | Metal | Direct3D 12 | Vulkan |
| Text | Core Text | DirectWrite, ICU | HarfBuzz, FreeType, fontconfig, ICU |
| Sound | Core Audio | WASAPI | PipeWire or ALSA |
| The same tests run there | yes | yes | yes |
| Not there yet | | hyphenation; the first picture of a 3D app takes some seconds | real graphics cards beyond the two that it was tried on, one from NVIDIA and one from Intel |

## State

Early, and moving fast: names change without notice, and nothing is released yet. "Works" means that a test or an app of this repository
runs it on all three systems, where the table doesn't say otherwise.

| Part | Package | State |
|---|---|---|
| Components, signals, lists, slots, errors, async | `velvet/native` | works |
| Styles, themes, looks by state, focus, keys, pointer, touch | `velvet/native` | works |
| Scrolling, lists and tables of any length | `velvet/native` | works |
| Text fields, menus, dialogs, popovers, tooltips | `velvet/native` | works |
| Transforms, blur and glass, springs and transitions | `velvet/native` | works |
| See-through windows, dropped files, the system's dialog for a folder, settings that are kept | `velvet/native` | works |
| Component kit: buttons, fields, tables, trees, dates, colours, toasts, in light and dark | `velvet/kit` | works |
| Layout (flexbox and grid), text, 2D drawing, PNG and JPEG pictures | `velvet/layout`, `velvet/text`, `velvet/scene`, `velvet/media` | works |
| 3D: lamps, shadows, fog, bloom, sky, mirrors, glTF with animation | `velvet/scene3d` | works |
| 3D as elements in TSX | `velvet/canvas3d` | works |
| Shaders of your own on 3D things, in Velt or WGSL | `velvet/scene3d` | works |
| Work of your own on the GPU, in Velt; the same function runs on the processor too | `velvet/gpu` | works |
| Particles: rain, sparks, steam, dust | `velvet/scene3d/particles` | works |
| Trees, wood, rock and moss made by rules; water that things float in | `velvet/scene3d/plants`, `velvet/scene3d/materials`, `velvet/scene3d/water` | works |
| Models of millions of triangles | `velvet/scene3d/fine` | works |
| Physics: bodies, joints, characters, cars, landscapes | `velvet/scene3d/physics` | works |
| People: feet on the ground, borrowed movements, falling and getting up | `velvet/scene3d`, `velvet/scene3d/figure`, `velvet/scene3d/ragdoll` | works |
| Crowds that find their ways | `velvet/scene3d/ways`, `velvet/scene3d/crowd` | works |
| Games: actions for keys, mouse and gamepads, cameras, a steady loop | `velvet/scene3d/game` | works |
| Levels as data files, seen in the running game when they are saved | `velvet/scene3d/levels` | works; an editor for them is on its way |
| Sound: mixer, places in 3D, long files streamed, spectrum | `velvet/sound` | works |
| What a frame costs and what the engine sees, shown over the app | `velvet/devtools` | works |
| Live editing: choose something in the running app, change its values, and they are written into its source | `velvet/tune` | works in the gallery; for any app on its way |
| A code editor, made of these packages | `apps/code` | on its way |
| Screen readers | `velvet/a11y` | Linux: works with Orca. Windows: buttons and menus are told, fields not yet, and no reader was tried. macOS: not there |
| An app as one file to hand on | `scripts/package.sh` | Linux: works, tried on clean systems. Windows: works, tried on one PC. macOS: written, not proved; nothing is signed |
| In a browser: windows, input, text, 2D | `velvet/wasm` | new: `apps/hello` runs in Chromium on Linux, by its tests; no other browser and no phone was tried. No files, sound, input methods or screen readers yet |
| Phones, online play, films in a game, graphics settings | | planned |

`apps/` has what is made with it: *Lamplight* (the picture above) and *Hearth*, a music player, to be played, a city at night, a valley, and
smaller ones. Start one in its folder, with `velt run --release`.

Speed is measured, not hoped for: `apps/bench` has the pages and `docs/epics` the goals. Best so far, on an Apple M4 that was busy
with other work: a frame of scrolling through 100,000 rows of unknown height takes 0.17 ms of CPU (median).

## Velt

Velvet needs a build of Velt newer than its last release (0.6.0), at commit `42d93977c2`, and an installed `velt` to link it with:

```sh
git clone https://github.com/velt-lang/velt && cd velt && git checkout 42d93977c2

# macOS and Linux
scripts/package.sh --no-bundled-linker --no-archive
velt toolchain link velvet "$PWD/dist/<the folder it made>"

# Windows, in Git Bash
pwsh -NoProfile -File scripts/package.ps1 -NoBundledLinker -NoArchive
velt toolchain link velvet "$(cygpath -m "$PWD")/dist/velt-0.6.0-x86_64-pc-windows-msvc"
```

The folder is `velt-0.6.0-aarch64-apple-darwin` on macOS and `velt-0.6.0-x86_64-unknown-linux-gnu` on Linux.

Building Velt takes Rust (rustup) and:

- **Windows:** Visual Studio's Build Tools with "Desktop development with C++", PowerShell 7, and Git for Windows.
- **Linux:** clang 16 or newer. On Ubuntu 24.04: `build-essential clang lld git curl perl unzip`. Velvet itself needs no `-dev`
  packages: the libraries of the desktop are opened when an app starts. To run it, there must be a Vulkan driver.

## Working on Velvet itself

In this repository, with that toolchain linked:

```sh
source scripts/env.sh
velt install
cd apps/hello && velt run
```

`scripts/env.sh` chooses the toolchain and leads the apps, which name Velvet by version, to the packages of this checkout. The graphics
library takes Rust 1.93.1, which rustup fetches by itself. Without Rust the build ends with `building a Rust crate needs cargo (…): install
Rust from https://rustup.rs, or use the package's published bundle`.

`scripts/check.sh` runs every check. How the work is split and what comes next: `docs/epics/README.md`.

## Licence

[MIT](LICENSE-MIT) or [Apache 2.0](LICENSE-APACHE), as you choose. Parts of `packages/platform` come from Velt
(`packages/platform/ORIGIN.md`).
