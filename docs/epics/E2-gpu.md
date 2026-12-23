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
| 6 (d) No GPU | `VELTUI_GPU=none`: calls are checked and recorded, nothing drawn. | The suite in that mode |

**Merged 2026-12-23.** Left: tests of scene, testkit and the apps that read pixels must be skipped, and say so,
when `hasGpu()` is false; pacing (task 3) is to be measured again on a quiet Mac before `platform-drain.patch`
is taken or thrown away.
