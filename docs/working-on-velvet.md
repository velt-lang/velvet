# Working on Velvet itself

What it takes to build this repository: the compiler first, then a checkout. Who only uses Velvet needs none of it: [the README](../README.md).

## The compiler

Velvet is built by one commit of Velt: the line `commit=` of `scripts/framework-toolchain.sh` names it. On macOS and Linux that script does all of it, in this repository: it fetches
that commit, builds it beside an installed `velt`, and links it under a name of its own, which `scripts/env.sh` chooses.

```sh
scripts/framework-toolchain.sh
```

On Windows it is done by hand, in Git Bash, in a clone of [Velt](https://github.com/velt-lang/velt) at that commit:

```sh
pwsh -NoProfile -File scripts/package.ps1 -NoBundledLinker -NoArchive
velt toolchain link velvet "$(cygpath -m "$PWD")/dist/<the folder it made>"
```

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

`scripts/check.sh` is what a change has to pass. `scripts/check.sh --full` also checks the types of whole packages, and breaks the code to see that the tests notice. How the work is split and what comes next: [the plan](epics/README.md).
