# wgpu-native: the library that draws, built from its source

Velvet draws through [wgpu-native](https://github.com/gfx-rs/wgpu-native), v29.0.1.1 on every system. Its source lies in
`packages/gpu/native/wgpu-native`, a Rust crate that `packages/gpu/package.velt` names as one of the package's C libraries: Velt builds it
with our C. On macOS and Linux both are in the program, and an app needs no library beside it; on Windows they are DLLs that lie
beside it, as Velt links C there. No system needs a variable or a download of ours.

## What it takes

| Who | Rust | How long |
|---|---|---|
| works in a checkout of Velvet, or names its packages by path | yes | the first build: 28 s on a Mac with an Apple chip, 66 s on Linux with 4 cores. Then nothing, until a file under `packages/gpu/native` changes |
| names them by git | yes, and `VELT_NATIVE_FROM_SOURCE=1`, as building a crate runs its build scripts | the same |
| has them from a registry | no: the libraries go along, built | nothing |

- **Rust 1.93.1**, named in the crate's `rust-toolchain.toml`: rustup fetches it by itself where it is missing. Its 136 crates come from
  crates.io, by the lock file with their sums.
- Without Rust: `building a Rust crate needs cargo (…): install Rust from https://rustup.rs, or use the package's published bundle`.
- When something in our own C changes, cargo looks at the crate again, which takes a second. In a checkout that only has the finished
  library (`scripts/take-graphics.sh` copies it into another one: worktrees and the copies of `scripts/mutate.sh` have theirs so) the
  crate is built anew then.
- `VELVET_WGPU_LIB` names another wgpu-native, for a comparison, in a program that isn't a release (`packages/gpu/src/library_asked.velt`):
  a released app opens the one it has in it and no other. Nothing sets the variable by itself. `scripts/released.sh` looks.

## Why not as its makers release it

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

Metal has no such blocks: there the wish changes nothing. `packages/gpu/native/wgpu.c` asks on every system alike, and a wgpu-native without
the change passes it by.

## What is in it

Their tag v29.0.1.1 (commit `6aed5095`) and `scripts/wgpu-native/small-blocks.patch`: #619 as they wrote it, without its line in
the changelog. Left out is what no build needs, and their addresses; `rust-toolchain.toml` says 1.93.1 in place of 1.93, for which rustup would
fetch another one where it has just this. Their `Cargo.lock` is used as it is.

- `scripts/wgpu-native/source.sh` fetches their tag and proves that the folder is this and nothing else; with `new` it writes the folder.
- `scripts/same-headers.sh`, one of the checks, sees that our C reads the crate by the headers that it is built with.
- Licences: the crate's own two lie in its folder, those of all that it is made of in `packages/gpu/LICENCE-wgpu-native.txt`
  (`scripts/package/licences.py`). `velt publish` takes both along, the latter only by such a name (LICENCE, LICENSE, COPYING or NOTICE, then
  "-" or "."). `scripts/package.sh` puts them beside each app.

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

`source.sh new` with its tag and commits, `licences.py`, and both headers into `packages/gpu/native/include/webgpu`.

`packages/gpu/native/limits.c` reads wgpu's own words for a shader that has too much of something ("Too many bindings of type …,
limit is …, count was …") and says it plainly. With other words it would pass them on as they are. `packages/gpu/tests/limits.test.velt`
sees that on a graphics card; with `VELVET_GPU=none` the words are ours, so that run proves nothing here.

## When the patch goes

With the makers' next release that has #619. What stays is the wish in `wgpu.c`.
