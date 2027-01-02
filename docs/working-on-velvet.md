# Working on Velvet itself

What it takes to build this repository: the compiler first, then a checkout. Who only uses Velvet needs none of it: [the README](../README.md).

## The compiler

Velvet needs a build of Velt newer than its last release (0.6.0), at commit `42d93977c2`, and an installed `velt` to link it with:

```sh
git clone https://github.com/velt-lang/velt && cd velt && git checkout 42d93977c2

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

## The checkout

In this repository, with that toolchain linked:

```sh
source scripts/env.sh
velt install
cd apps/hello && velt run
```

`scripts/env.sh` chooses the toolchain and leads the apps, which name Velvet by version, to the packages of this checkout. The graphics
library takes Rust 1.93.1, which rustup fetches by itself. Without Rust the build ends with `building a Rust crate needs cargo (…): install
Rust from https://rustup.rs, or use the package's published bundle`.

`scripts/check.sh` runs every check. How the work is split and what comes next: [the plan](epics/README.md).
