# Velvet

Smooth native interfaces and 3D games, written in TSX and compiled by [Velt](https://github.com/velt-lang/velt).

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
  meet the system and the GPU.
- **Components as in [SignalX](https://github.com/signalxjs/core):** setup runs once and returns the render function; signals say
  what changed.
- **Everything on the GPU:** Metal today, Direct3D 12 and Vulkan next, through [wgpu](https://github.com/gfx-rs/wgpu-native).

## State

Early, and moving fast: names change without notice, and nothing is released yet. It runs on **macOS with an Apple chip**.
**Linux** runs on Vulkan, in windows of Wayland and X11, with input methods, gamepads, PNG pictures and sound; text comes next.
**Windows** has begun. The code for each system is kept apart in `native/<os>` folders.

| Part | Package | State |
|---|---|---|
| Components, signals, lists, slots, errors, async | `core`, `reactive` | works |
| Styles, looks by state, focus, keys, pointer | `core` | works |
| Scrolling, lists of any length | `core` | works |
| Layout (flexbox), text, 2D drawing | `layout`, `text`, `scene` | works |
| 3D: lamps, shadows, fog, bloom, glTF | `scene3d` | works |
| Input for games, gamepads, sound | `game`, `sound` | works |
| Physics: boxes, balls, joints, a character that walks and jumps | `physics` | works |
| *Lamplight*, a small game (the picture above) | `apps/game` | to be played |
| Transforms, blur and glass, springs and transitions | `core`, `scene` | works |
| Menus and dialogs, text input, 3D as elements in TSX | | on their way |
| Component kit, showcase, accessibility, developer tools | | planned |

Speed is measured, not hoped for: `apps/bench` has the pages and `docs/epics` the goals. Best so far, on an Apple M4 that was busy
with other work: a frame of scrolling through 100,000 rows of unknown height takes 0.17 ms of CPU (median).

## Building

Velvet needs a build of Velt newer than its last release (0.6.0), at commit `3187572aa8`:

```sh
git clone https://github.com/velt-lang/velt && cd velt && git checkout 3187572aa8
scripts/package.sh --no-bundled-linker --no-archive
velt toolchain link velvet "$PWD/dist/velt-0.6.0-aarch64-apple-darwin"
```

Then, in this repository:

```sh
scripts/fetch-native.sh          # wgpu-native, checked against its sum
source scripts/env.sh
velt install
cd apps/hello && velt run
```

`scripts/check.sh` runs every check. How the work is split and what comes next: `docs/epics/README.md`.

## Licence

[MIT](LICENSE-MIT) or [Apache 2.0](LICENSE-APACHE), as you choose. Parts of `packages/platform` come from Velt
(`packages/platform/ORIGIN.md`).
