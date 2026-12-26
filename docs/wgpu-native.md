# wgpu-native: which library, and why our own build

Velvet draws through [wgpu-native](https://github.com/gfx-rs/wgpu-native), a library that `scripts/fetch-native.sh` downloads and
checks by its SHA-256. The version is v29.0.1.1 everywhere.

| System | The library |
|---|---|
| macOS | its makers' release, as they built it |
| Linux, Windows | the same release with one later change of theirs, built by us: this repository's release `wgpu-native-v29.0.1.1-small-blocks` |

## Why

wgpu asks the graphics driver for memory in blocks and hands out pieces of them. By default its first blocks are 128 MB for the
card and 64 MB for what the processor shares with it. An empty window uses less than 1 MB of that, and holds it all; on a computer
whose graphics are part of the processor it is ordinary memory that nobody else gets. wgpu can start with 8 and 4 MB instead
(`MemoryHints::MemoryUsage`), but v29.0.1.1 of wgpu-native has no way to ask for it. Its makers have added one since
([#619](https://github.com/gfx-rs/wgpu-native/pull/619)), in no release yet.

MB of the card's memory that the program holds, with large blocks and with small ones:

| | Linux, Intel UHD 630 | Linux, GeForce GTX 1050 Ti | Windows, GeForce RTX 3080 Ti Laptop |
|---|---|---|---|
| empty | 205, 25 | 198, 18 | 176, 56 |
| `apps/hello` | 213, 49 | 198, 34 | 176, 56 |
| `apps/neon`, a city | 1401, 1253 | 1241, 1142 | 1203, 973 |

On Linux "empty" is an empty window; on Windows the first two were drawn without a window. There the program's own memory (its
private bytes) shrinks too: 325 to 146 MB when empty, 327 to 148 for hello, 1923 to 1521 for the city.

The city's pictures took as long either way. Linux: 0.0 % difference on the GeForce, and on the Intel card none that stood out of
runs which differ by up to 10 % from each other. Windows: 0.0 % where the card kept its speed; it is a laptop's and slows down when
it is hot, so over all views 1 to 2 % could hide.

Metal has no such blocks, so the Mac keeps the published library. It reads the wish and passes it by, and so does any other
wgpu-native without the change: `packages/gpu/native/wgpu.c` asks on every system alike.

## What is in it

Their tag v29.0.1.1 (commit `6aed5095`) and `scripts/wgpu-native/small-blocks.patch`: #619 as they wrote it, without its line in
the changelog. Nothing else is changed, and their `Cargo.lock` is used as it is. `packages/gpu/native/include/webgpu/wgpu.h` is
the header with that change. The archive has the library, the headers, the patch and both licence texts (MIT, Apache 2.0).

## How it is made

`scripts/wgpu-native/build.sh <new folder>`, on Windows and on Linux; its first lines say what it needs. It uses Rust 1.93.1, which
the published library names too. The Linux library must run on systems with glibc 2.28 or later, as the published one does: the
script refuses to pack one that asks for a newer one. No check and no normal build runs it.

On each of the two systems, two builds in different folders gave the same archive byte for byte, so its sum can be checked by
building it. On Windows that takes the same Visual Studio build tools as well, which the script doesn't fix.

## The test

`packages/gpu/tests/none.test.velt` sees that Velvet asks for small blocks, for each new device. That the library heeds it can be
seen only by the memory: no function of wgpu-native tells the size of its blocks. `scripts/memory.sh` looks at that, on Linux: it
fails when an empty window holds more than 40 MB of the card's memory. To see it fail, name the makers' library in
`VELVET_WGPU_LIB`. No check runs it; it is for whoever compares a round with the last one, and for a new wgpu-native.

## What it means for tests of memory

A test that wants to see that nothing is left can't ask the card. wgpu's allocator (gpu-allocator 0.28) always keeps the last of
the blocks that many things share, though it is empty, and each new block is twice the size of the one before, up to a limit. With
small blocks the one it keeps is therefore 8 or 16 MB, whichever empties last. On Windows a city of `apps/neon` with its people,
made and ended five times, left 248, 257, 248, 257 and 248 MB. The makers' library left 433 MB each time, as its blocks for the
card are all of one size. So such tests run with `VELVET_GPU=none`, which counts each buffer and texture to the byte.

## With each new version

`packages/gpu/native/limits.c` reads wgpu's own words for a shader that has too much of something ("Too many bindings of type …,
limit is …, count was …") and says it plainly. With other words it would pass them on as they are. `packages/gpu/tests/limits.test.velt`
sees that on a graphics card; with `VELVET_GPU=none` the words are ours, so that run proves nothing here.

## When it goes

With the makers' next release that has #619: `fetch-native.sh` takes theirs on every system again, and `scripts/wgpu-native/` and
this page go. What stays is the wish in `wgpu.c`.
