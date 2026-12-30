# Velvet

Native apps and 3D games for **macOS, Windows and Linux** from one source, written in TSX and compiled by
[Velt](https://github.com/velt-lang/velt). No browser and no web view inside: Velvet lays out, draws and plays everything itself, on
the GPU.

![Lamplight, a small game made with Velvet](docs/images/lamplight.png)

```tsx
import { component, rgb, run, signal } from "velvet";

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

Early, and moving fast: names change without notice, and nothing is released yet.

| Part | Package | State |
|---|---|---|
| Components, signals, lists, slots, errors, async | `core`, `reactive` | works |
| Styles, themes, looks by state, focus, keys, pointer, touch | `core` | works |
| Scrolling, lists of any length | `core` | works |
| Text fields, menus, dialogs, popovers, tooltips | `core` | works |
| Transforms, blur and glass, springs and transitions | `core`, `scene` | works |
| Layout (flexbox and grid), text, 2D drawing, PNG and JPEG pictures | `layout`, `text`, `scene`, `media` | works |
| 3D: lamps, shadows, fog, bloom, sky, glTF with animation | `scene3d` | works |
| Physics: bodies, joints, characters, cars, landscapes | `physics` | works |
| Games: actions for keys, mouse and gamepads, cameras, a steady loop | `game` | works |
| Sound: mixer, places in 3D, long files streamed, spectrum | `sound` | works |
| Work of your own on the GPU, in Velt; the same function runs on the processor too | `gpu` | works |
| What a frame costs, shown over the app | `devtools` | works |
| See-through windows, files dropped on a window | `platform` | works; not in TSX yet |
| *Lamplight*, a small game (the picture above) | `apps/game` | to be played |
| 3D as elements in TSX | | on its way |
| Shaders of your own on 3D things, particles | | on their way |
| Component kit, showcase, screen readers | | planned |

Speed is measured, not hoped for: `apps/bench` has the pages and `docs/epics` the goals. Best so far, on an Apple M4 that was busy
with other work: a frame of scrolling through 100,000 rows of unknown height takes 0.17 ms of CPU (median).

## Building

Velvet needs a build of Velt newer than its last release (0.6.0), at commit `798200b388`, and an installed `velt` to link it with:

```sh
git clone https://github.com/velt-lang/velt && cd velt && git checkout 798200b388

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

Then, in this repository:

```sh
source scripts/env.sh
velt install
cd apps/hello && velt run
```

The first build also makes [wgpu-native](docs/wgpu-native.md), the library that draws, from its source in this repository: half a minute
to a minute, once for each checkout. It takes Rust 1.93.1, which rustup fetches by itself. Without Rust the build ends with
`building a Rust crate needs cargo (…): install Rust from https://rustup.rs, or use the package's published bundle`.

`scripts/check.sh` runs every check. How the work is split and what comes next: `docs/epics/README.md`.

## Licence

[MIT](LICENSE-MIT) or [Apache 2.0](LICENSE-APACHE), as you choose. Parts of `packages/platform` come from Velt
(`packages/platform/ORIGIN.md`).
