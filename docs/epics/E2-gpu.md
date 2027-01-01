# E2: GPU API

**Folder:** `packages/gpu`. **Goal:** the small API the renderer and 3D share, complete and hard to misuse.
**Done when:** its tests pass on Metal, and it can run with no GPU in CI.

| Task | What | Test |
|---|---|---|
| 1 (a) Resources | Mipmaps, array and cube textures, MSAA targets, partial buffer writes, read back without blocking, freeing in flight. | Pixels read back |
| 2 (b) Pipelines | Several colour targets, stencil, cached pipelines by description, pipelines made off the first thread, WGSL includes, shader errors with file and line. | Each state shown by a pixel |
| 3 (c) Frame pacing | S2 measured 49 ms from tick to screen where two frames (33 ms) is the goal, on Metal and wgpu alike. Find where it goes: display link timing, drawable count, acquiring late. | A benchmark, before and after, on a quiet machine |
| 4 (c) Device loss | Lost device, no memory, hidden and minimised windows. | A device destroyed on purpose |
| 5 (d) Timing | GPU timestamps by pass, labels in Xcode captures. | Times of a known heavy pass |
| 6 (d) No GPU | `VELVET_GPU=none`: calls are checked and recorded, nothing drawn. | The suite in that mode |

**Merged 2026-12-23.** Left: tests of scene, testkit and the apps that read pixels must be skipped, and say so,
when `hasGpu()` is false; pacing (task 3) is to be measured again on a quiet Mac before `platform-drain.patch`
is taken or thrown away.

## What one shader may have

WebGPU promises every shader 16 textures and 8 storage buffers. velvet/gpu asks the card for up to 64 and 16, and for no more than
it has: Intel's UHD 630 has 102 textures on Linux, Apple's M4 128, others far more. `mostTextures()` says how many there are. What must
run on every card stays within 16, or has another way there; `leastGpuForTest` makes the card there is such a one. A group has 96
bindings at most.

**Arrays of textures.** A shader says `var images: binding_array<texture_2d<f32>, 1024>;` and reads `images[n]` with another n in each
pixel, all in one draw call. `new Textures([…])` is what is bound there. `mostInArray()`: up to 1024, or 0 on a card without them, which
needs another way. All cards that were asked have them (docs/spikes/texture-arrays); iPhones before the A13 and an unknown share of
Android's don't.
- wgpu makes no layout for such a shader: `native/layouts.c` does, from the shader's text. So the length must be a number there, and
  the groups and bindings too, and an `alias` isn't followed.
- Beside an array every texture of floats is taken for one that can be filtered. A card that can't filter 32-bit floats refuses
  `R32f`, `Rg32f` and `Rgba32f` there, though they are only loaded.
- The array's group can have no uniform buffer (wgpu's rule). Bindings made for one pipeline fit every other that uses
  the same in the array's group, whichever of its functions reads it; but for a buffer that is written.
- wgpu looks at each texture of an array for each pass, 0.3 to 0.5 us each: many images are better layers of a few large textures.

## Shaders written in Velt: `@gpu`

`@gpu function move(bodies: Body[], dt: f32, i: u32) { … }` in place of a text in WGSL: ordinary Velt, checked by the compiler
and printed at build time. The compiler's part is Velt's (velt #5800, with `Math` on `f32`, velt #3375). Velt prints the
functions and describes their parameters; ours is all that knows a graphics card:

- `run(move, bodies, dt)`: buffers, groups and bindings by the description, the pipeline kept.
- One function, two sides: `run` computes on the graphics card, or on the processor where there is none or when it is told to
  (`on: "processor"`). A `GpuArray` knows where its newest numbers are, so both sides and what draws see each other's in the
  order they were asked for. On the processor on one thread: Velt copies an array for another one.
- Structs of the app laid out for the graphics card, and read back.
- **Pictures** (`GpuPixels`, and a `GpuFunction` with a loop over the pixels of a picture). A `GpuPixels` runs its function for
  every pixel of a pass; the last parameter is the pixel, a `Vec2f`, and a function without it doesn't compile. Textures and
  samplers are those on the graphics card, a struct may lie there already (`GpuValue`), so that several functions share it.
  - `draw(pass, args)` takes its arguments apart each time, half a microsecond with a `GpuValue`, 2.5 with a struct of eight
    numbers. `bind(args)` does it once: its draws make the same calls as a pipeline of our own and take no memory
    (`bench/pixels.velt`).
  - `GpuFunction.bind(args)` is the same for what computes: its `run(pass)` goes into a `ComputePass` that is open, so that
    the ten steps of a glow are one pass and not ten.
  - What is bound is kept while the same things are given, 32 of them for one function, and goes when a texture among them is
    disposed.
  - **A function over textures needs a graphics card.** `run` and `draw` never do it on the processor. The function itself is an
    ordinary one: a test, or who wants one pixel of it, calls it with `Texture2D.of(…)`.
- Vertex stages, and materials of velvet/3d (`new Shader`), from such functions: `E8-shaders-in-velt.md`.
- Programs that Velt can test against: particles, a wave, the wet street.

Until then everything is written in WGSL, own shaders and particles too, and changes over one at a time. A version of our own,
with overloaded operators and `when(…)` for `if`, was planned and is dropped: it would be a second style for a short time.
