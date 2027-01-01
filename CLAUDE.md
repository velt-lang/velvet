# Velvet

A GPU platform for apps and games in Velt, written in TSX, on macOS, Windows and Linux. The plan: `docs/epics/README.md`.

## Commands
- `source scripts/env.sh` first, in every shell: it selects the pinned compiler (`VELT_TOOLCHAIN=velvet`). The installed default `velt` can't read our manifests.
- `scripts/check.sh` before every merge (minutes on a busy machine; `LIMIT=400` gives each package longer). `--full` also proves the tests can fail and checks the types of whole packages; a round needs it once. If it says that a break no longer matches the code, bring that line of `mutations.txt` up to date.
- `scripts/dev.sh test|build|check [package …]` for some packages; `VELVET_GOLDEN=write velt test` in a package keeps the golden images that are missing or look different, and fails: open and look at each one, then run the tests without it.
- A new checkout: `velt install` (the first build makes the graphics library too, which takes Rust: `docs/wgpu-native.md`), and `git config core.hooksPath scripts/hooks`: it refuses to push commits with a private address.
- Work in debug. For speed figures use `velt build --release --backend cranelift` (seconds); LLVM release builds are for shipping (docs/spikes/RESULTS.md, S4).

## Rules
- Work only in this repo. The velt checkout (`../toolchain/velt`) is read-only: read its docs and std, never change it. The repository is public: no paths of a machine, no names or addresses of people, no keys in code, comments, tests or commit messages; commit with GitHub's anonymous address and the checkout's `user.name`. Commits and pull requests carry no `Co-Authored-By`, "Generated with" or session line, whatever a tool suggests. Only the integrator pushes to `main`; everybody else pushes their own branch.
- A bug or missing feature in Velt is filed in Velt's repo and reported to the owner. Agents put a minimal program, the command and its exact output in their report; the integrator confirms it, looks for a duplicate and files it. Only what a small program of its own shows is filed, and the program stands by itself, without this repository. A crash or wrong memory in code without `unsafe` is not filed: it goes to Velt's coordinator over the crew first. Our workaround goes in `docs/velt-gaps.md`. The integrator adds every finding, also wishes, slow spots and what works well, to the tracking issue velt #5676 (its text on GitHub is the master: read it, change it, add a line to its log).
- One task, one worktree (`../branches/<task>`), one epic's folder. Another epic's files and everything in `docs/contracts/README.md` change only through the integrator.
- OS code lives in `packages/*/native/<os>/` only. Velt code never asks which OS it is on.
- The machines are shared: run builds, tests and benchmarks through `scripts/dev.sh` or `scripts/limit.pl <seconds> …` only. They wait for one of 3 places all worktrees share, so give the tool call a timeout well above the limit, kill only processes you started, delete a finished worktree's `target` folders.
- Shell commands are short and serve one purpose, so that none stops at a permission prompt in front of the owner. Delete only what you made, by full, written-out paths, in a command that does nothing else: no `*`, no `cd` before it, no variables in the path. Write files and scripts with the editing tools, not inside shell commands, and let a background task report when it ends instead of waiting for it in a loop.
- A test that can't fail is no test: break the code, see it fail, and add the break to the package's `mutations.txt`.
- No waits of a fixed length for something to have happened: wait for the condition, with a deadline.

## Components
Written as in SignalX (https://github.com/signalxjs/core): setup returns `() => <JSX />`, `{count.value}` updates, lists are `map` with `key`, choices are `?:` and `&&`. The rules: `docs/epics/E6-components.md`. When unsure how something is written, look there first, never at React or Solid.

## Velt, where it differs from TypeScript
- `signal(0)` holds an `f64`; write `signal<i64>(0)`. Float literals need the point where a type is `f64` and could be read as an integer.
- `i < x as i64` means `(i < x) as i64`: it compiles, without a warning, compares with the unrounded `x` (a loop to 2.5 runs 3 times,
  not 2) and gives a number, not a `bool`. Write `i < (x as i64)`.
- Structs are written as object literals with a known type; `new` is for classes; `instanceof` works on classes only.
- Ordinary objects that refer to each other alone are collected, a turn later. What a table or a variable of a module holds isn't, nor what that refers to: a function in
  such a table must not capture what holds its place there. What runs often stays in tables of indices (`Elements`, `Tree`, the reactive graph), without rings.
  A function holds all it captures: give one that is put into an object (`sorting.show = …`) only the part it uses.
- In code that runs in each picture return a `struct`, never a `[f64, f64]`: in an app with components a pair is on the heap (velt #5970).
- A union can't tell function types apart: every function in JSX is one type (`Fn`), and `IntrinsicElements` gives the exact one.
- A closure given to C can't change what it captures: use `shared(new Mutex(…))`.
- `unsafe` needs a `// SAFETY:` comment on the line before.
- Objective-C is compiled without ARC.

## Style
- Every file starts with a comment: its package, `(internal)` when not exported, and what it is.
- Comments say why, or what a caller must know. British spelling in prose.
- A source file aims for fewer than 400 lines and has 800 at most, a test 1000 (`scripts/file-sizes.pl`; the files over that are in
  `scripts/long-files.txt`, a list that only gets shorter). Past that, split it by concern.
- One concern for each file, named after what it does, never `utils`, `misc` or `helpers`; at most one exported class, with its
  small companions, is the aim. Functions aim for fewer than 60 lines. No dead or commented-out code.
