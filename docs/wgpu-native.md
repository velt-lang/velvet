# wgpu-native: which library, and why our own build

Velvet draws through [wgpu-native](https://github.com/gfx-rs/wgpu-native), a library that `scripts/fetch-native.sh` downloads and
checks by its SHA-256. The version is v29.0.1.1 everywhere.

| System | The library |
|---|---|
| macOS | its makers' release, as they built it |
| Linux, Windows | the same release with one later change of theirs, built by us |

(Until our two archives are published, `fetch-native.sh` takes the makers' release there too. Everything works with it; only the
memory below is not saved.)

## Why

wgpu asks the graphics driver for memory in blocks and hands out pieces of them. By default its first blocks are 128 MB for the
card and 64 MB for what the processor shares with it. An empty window uses less than 1 MB of that, and holds it all; on a computer
whose graphics are part of the processor it is ordinary memory that nobody else gets. wgpu can start with 8 and 4 MB instead
(`MemoryHints::MemoryUsage`), but v29.0.1.1 of wgpu-native has no way to ask for it. Its makers have added one since
([#619](https://github.com/gfx-rs/wgpu-native/pull/619)), in no release yet.

Measured on Linux, MB of the card's memory that the program holds, with large blocks and with small ones:

| | Intel UHD 630 | GeForce GTX 1050 Ti |
|---|---|---|
| an empty window | 205, 25 | 198, 18 |
| `apps/hello` | 213, 49 | 198, 34 |
| `apps/neon`, a city | 1401, 1253 | 1241, 1142 |

The city's pictures took as long either way: 0.0 % difference on the GeForce, and on the Intel card none that stood out of runs
which differ by up to 10 % from each other.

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

## The test

`packages/gpu/tests/none.test.velt` sees that Velvet asks for small blocks, for each new device. That the library heeds it can be
seen only by the memory: no function of wgpu-native tells the size of its blocks.

## When it goes

With the makers' next release that has #619: `fetch-native.sh` takes theirs on every system again, and `scripts/wgpu-native/` and
this page go. What stays is the wish in `wgpu.c`.
