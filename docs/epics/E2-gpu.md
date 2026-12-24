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
- Vertex stages, and materials of scene3d (`new Shader`), from such functions: `E8-shaders-in-velt.md`.
- Programs that Velt can test against: particles, a wave, the wet street.

Until then everything is written in WGSL, own shaders and particles too, and changes over one at a time. A version of our own,
with overloaded operators and `when(…)` for `if`, was planned and is dropped: it would be a second style for a short time.
