# Velvet in a browser, by WebAssembly

A trial, not a port (2026-12-26, Velt 0.6.0 at `42aada81d1`). The question: does it run, and what would a port cost? **It runs**:
core with its layout, text, input, lists and movement, six of the kit's controls, and the 3D engine with sky, sun and shadows,
drawn by the browser's own WebGPU. No shader was changed. The code is `apps/web` and the files named `native_web.velt` and
`src/web/*.mjs` in gpu and text (platform and media have a `native_web.velt` that says no to nearly everything).

What was looked at: Chromium 159 without a window on Linux, where a program (SwiftShader) stands in for the graphics card.
And on Windows with an NVIDIA card, Chrome 159 and Edge, also without a window: no error on any page.

**Open: nobody has seen it in a window yet.** Without one these browsers show no WebGPU canvas on the page, it stays white, though
the pictures are drawn; read back (`&copied`) they are right. A page of plain JavaScript without Velvet stays as white on both
machines, so it is the browser. Not looked at either: Firefox, Safari, a phone or tablet. No figure is the card's own time.

## What runs

| | |
|---|---|
| Pressing, dragging, typing, wheel, fingers | right, tried with the browser's own events |
| Text | by the browser's canvas, letter by letter: no ligatures, no kerning, no right-to-left |
| List of 10,000 rows | right; a page in which nothing moves draws nothing |
| 3D: cube, mirror ball, sun with shadows, sky | right by eye; not compared with a native picture |
| Memory that grows in the middle of a picture | right (`apps/web/src/grow.velt`; three breaks tried, all noticed) |
| What we dispose is freed on the card | right (the same program; pipelines are kept on purpose) |
| Tests of math, threads, reactive, layout, levels, physics, in node | all that were run pass but 6, which want files on a disk; 3 files of reactive were not built |

Not there: sound, video, images from files, windows, menus, the clipboard, an input method, screen readers, files on a disk, HTTP
by our own code, and reads that keep the thread (`read`, `waitForGpu`: they throw and name the one to use instead).
Lists of textures are missing in browsers; no package or app of ours uses them today.

## The figures

LLVM at `-Os`, its `llc` at `-O3`; the box all at `-O3`. The files came from the same machine, so no network is in the times.
"First turn": all that the program does before it first waits. The times are from four or more runs each, the box's from one.

| | Box | Core alone | Six controls | 3D |
|---|---|---|---|---|
| Module, MB | 1.66 | 16.14 | 18.49 | 5.12 |
| gzip, MB | 0.52 | 3.68 | 4.15 | 1.31 |
| First turn, ms | about 9 | 74 to 96 | 86 to 96 | 47 |
| First picture after the page began, ms | not taken | 310 to 366 | 330 to 385 | 327 to 368 |
| Memory, MB | 8.8 | 11.3 | 11.5 to 11.7 | 10.4 |

A picture of the six controls takes 0.5 ms of the processor while only a square turns, and 7 ms on average (14 at most) while one
presses, types and rolls. A call from Velt into the page costs about 0.1 µs, and 4 MB of numbers handed to it 0.9 ms.

Building the six controls takes about 6 minutes, 5 of them in `llc`. The **whole kit doesn't get through LLVM in 15 GB** of memory:
39,756 functions, 1.16 GB of its text. Whoever imports from the kit's index gets all of it, on every system: a tiny native app grows
from 30.7 to 73.7 MB. That is the first thing to mend, and it helps every app.

On Windows with the NVIDIA card, while other work ran beside it, so roughly:

| | Core alone | Six controls | 3D |
|---|---|---|---|
| First picture, Chrome, ms | 412, 423 | 3091, 3092, as the browser's first page | 446, 512 |
| First picture, Edge, ms | 455 | 498 | 516 |
| First turn, ms | 155 to 172 | 144, 159 | 49 to 83 |
| Processor a picture in Chrome, middle (longest), ms | 0.5 (3.5) | 0.7 (4.3) | 0.4 (0.9) |

A Chrome that has just begun says for some seconds that there is no card. The page asks again for 10 s before it gives up; the box as
the first page of all then had its first picture after 3.0 and 5.5 s.

### Work that goes to other threads today

A browser gives the module one thread. Middle times in ms, on this one machine:

| | WebAssembly (node) | native, cranelift | native, LLVM |
|---|---|---|---|
| A tree's shape | 19 | 11 | 7 |
| The leaves' picture | 73 | 80 | 48 |
| Bark | 20 | 19 | 13 |
| A tree's far card | 257 | 303 | 167 |
| JSON of 12 million letters | 52 | 56 | 30 |
| A level of 20,000 things | 124 | 121 | 73 |

So WebAssembly is 1.5 to 2.7 times slower than a shipped native build, and the longest piece holds the page for a quarter of a second,
15 pictures. Without threads such work has to be cut into pieces, or be done before (in the files that the page loads).

## What a real port needs, in order

1. **Smaller modules**: an app gets only the controls it uses. (Core alone is most of the size of six controls, so core too.)
2. **A look at real cards and browsers**, a phone among them, with the figures above taken there.
3. **Text as it is elsewhere**: our own shaping in the module, or the browser's for whole lines. The canvas gives no glyphs.
4. **What a page has to have**: an input method (a hidden field), the clipboard, links, addresses, and a tree for screen readers. This
   is the largest piece.
5. **Loading**: images decoded by the browser, files by `fetch`, both of which can only be waited for with `await`.
6. **Tests**: the packages' own, in a browser, with their golden images.
7. **Threads**, if games are wanted (below).
8. Sound (an AudioWorklet), video, gamepads, the pointer held.

## What Velt would have to do

1. **Threads**: `background()`, its scheduler and collector over shared memory, a worker for each. The page has to be sent with the
   headers `Cross-Origin-Opener-Policy: same-origin` and `Cross-Origin-Embedder-Policy: require-corp`, and its own thread may never
   wait on a lock.
2. **Building in reasonable memory**: `llc` gets one file and one thread; the start of the module alone is 277,000 lines.
3. **Module constants that nobody uses** left out: they are why an index brings everything.
4. `velt test` for this target. The tests above ran by a script of ours.
5. A file with `declare c` that is loaded but not used counts as needing its library, and one hears of it only when linking, after
   minutes.
6. Host functions that take `f32[]`, or an address: we copy into a lent piece of memory instead.
7. Errors without the absolute paths of the machine that built the module: every file of a dependency is in there with its own, in
   native release builds too.
8. C for this target (our own C, text shaping). Where a file is chosen by the target, both must have the same signatures to the letter.

## To try it

```sh
source scripts/env.sh
cd apps/web
VELT_LLVM_OPT=s velt build --release --target wasm32-unknown-unknown src/cube.velt -o <folder>/cube.wasm
```

Copy `page/*`, gpu's and text's `src/web/*.mjs` beside it, serve the folder on `localhost` (WebGPU wants a secure page: https or
localhost) and open `/?cube`; `/?app`, `/?plain` and `/?box` are the others. The line at the bottom says the card, the browser and the
times. `&copied` is for a browser without a window, which never shows a WebGPU canvas.
