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

## Later: shaders written in Velt

`numbers[i] *= 2.0` in place of a text in WGSL. A function is run once with stand-ins for the GPU's values; their operators
(`[Symbol.mul]`, `[Symbol.index]`, `[Symbol.setIndex]` …) write down what is done, and that becomes the WGSL, once for each
pipeline. No change of the compiler is needed: a sketch with indexing, `*=` and `+` passes `velt check`.

- Types are checked by Velt: numbers, whole numbers, bools, vectors, matrices, textures, buffers of structs.
- What can't be overloaded gets a function: `when(a.less(b), () => …).else(…)`, `repeat(n, (i) => …)`, `select`.
- The same for compute, the materials of E8 (task 8) and effects at a picture's end. WGSL as text stays, beside it.
- To settle first: how a mistake names the line in the app's code, and that a Velt `if` on a GPU value is an error and not
  a branch that is taken once.
