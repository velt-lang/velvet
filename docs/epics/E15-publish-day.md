# E15 · The day of publishing

Velvet is published together with Velt 0.7.0: 50 packages, one number for all. What can be tried before is tried by `scripts/publish-rehearsal.sh`, in a registry of
the machine that runs it. **A published version is never replaced and never goes away.** So everything that can be wrong is looked at before step 6.

## Before the day

| What | Done when |
|---|---|
| The page's half of `velvet/web` is in the packages ([the plan](../framework/page-half-plan.md)). Today an installed `velvet/web` gives a server's HTML and no page that lives: `mount` and `hydrate` throw | `scripts/publish/open.txt` is empty, and `DAY=1 scripts/publish-rehearsal.sh` is green |
| How the public registry takes libraries: in itself, or only from a release of ours (`native.prebuilt`). Velt's core of a registry refuses packages with libraries unless its host serves them | Velt has said so. In itself: step 4 as it stands. From a release: `native.prebuilt` in the seven manifests, whose addresses need https and can't be rehearsed on one machine |
| The largest library, `velvet/gpu`'s, is under the registry's limit on each system | Velt has named the limit for libraries |
| The name `velvet` is ours: who first publishes a package under it owns it and all below | the owner has said with which account |
| The eight private packages: [what each lacks](#what-stays-private) | the owner has decided |
| README.md, `docs/start.md` and `docs/extending.md` say how Velvet is installed from the registry | the text lies ready on a branch: it goes out after step 7 |

## The day, in order

"Undo" says what can still be taken back after the step.

| | Step | Looked at before it | Undo |
|---|---|---|---|
| 1 | The head is frozen: one commit of `main`. `perl scripts/velvet-version.pl --set 0.7.0` in one commit | `scripts/check.sh --full` green on macOS, Windows and Linux at the commit before | all |
| 2 | Velt 0.7.0 is out. Each system installs it **from its release**, and its commit goes into `scripts/framework-toolchain.sh` | `velt --version` on each | all |
| 3 | `DAY=1 scripts/publish-rehearsal.sh` with that compiler on each of the three systems | step 2 | all |
| 4 | The libraries: in a fresh checkout of the commit, each system builds its own (the table below), and they come together on the machine that publishes, as `<package>/<system>/` | `native.json` in each says 0.7.0: a library made before the number was set is refused | all |
| 5 | A rehearsal of step 6 with those very libraries, on the machine that publishes, into `velt registry serve` | each of the seven has three systems | all |
| 6 | **For good.** `velt login`, then in the order below. Nobody touches the checkout until it is over | `git status --short` is empty; no `package.local.velt` above it; `velt owner list velvet` names nobody, or us | `velt yank` hides a version and leaves it there |
| 7 | On each system, in an empty folder with an empty cache, from the public registry: README's counter, its window; a server's page; a small game | step 6 says "Finished" | as 6 |
| 8 | README.md and the guides go out, then it is told | step 7 on all three | |

**The order of step 6.** `velt publish --workspace` takes no libraries that were made elsewhere: it builds all that a package promises, and one machine can't. What it finds in
`target` from another folder it builds anew. So the seven with libraries go first, one at a time, after the two that they stand on:

```sh
velt publish -p velvet/threads -p velvet/app
velt publish -p velvet/files --native-artifacts <libraries>/files     # then gpu, text, media, sound, platform, heapcount
velt publish --workspace                                              # the other 41; what is there is passed by
```

Tried so on Linux in a local registry, with Linux' and Windows' libraries of six and Linux' of `gpu`.

## Which machine makes which library

| Package | macOS, arm64 | Windows, x64 | Linux, x64 |
|---|---|---|---|
| `files`, `heapcount` | any | any | any |
| `media`, `sound`, `text`, `platform` | **a Mac** (Objective-C takes Apple's headers) | any | any |
| `gpu` (Rust and C) | **a Mac** | **Windows** (from Linux it fails: `math.h` isn't found) | Linux |

"Any" was tried from Linux alone. Simplest is that each system makes all seven for itself: `velt native build` in each of the seven folders, then the folder
`target/velt-native/<system>`. Linux' ask for glibc 2.17 at most, also where they were made on a newer system.

## When one fails in the middle

- **The registry can't be reached, or a limit is met, in `--workspace`:** give the same command again. It passes by what is there and goes on. Tried: the registry was ended after 13
  packages, and the second run published the other 37. Until all are there, whoever installs is told which package is missing.
- **The same at one of the seven:** if the package itself is out, its command says `is already published`. Then `velt publish -p velvet/text --native-only --native-artifacts
  <libraries>/text` adds the libraries that it lacks, and leaves those that are there. Tried with one library taken away. Not by `--workspace`, which would build them.
- **`… has changed since`:** a file changed between two commands. Stop: back to the commit, then again.
- **Something in a package is wrong, and others are out already:** publish the rest if it does no harm, mend it, and publish all 50 as the next number, 0.7.1. Never one package alone: they
  ask for each other by `^` and the number, and one number for all is what we test.
- **It does harm** (a licence missing, a secret, somebody's name): `velt yank` for all packages of the number, not for one. With `velvet/math` alone yanked, an app that had it could no longer add
  `velvet/3d/physics` (tried). A yanked version can still be fetched by who knows it: a secret is changed that same hour, and for anything else that must go the registry's people are asked.
- **Step 7 is red on one system alone:** nothing is told yet, and 0.7.1 follows. A library is never replaced, only added.

## What stays private

With `ALL=1` the rehearsal publishes these too. Each has a README.md, whose first example builds from the installed package.

| Package | If it were published as it is |
|---|---|
| `packs` | nothing is missing. No published package needs it: only the tests of `velvet/3d` do |
| `textmate`, `code/json` | nothing any more: others' licences were not sent, as Velt sends no folder `licences`. Now each has a `NOTICE` (`scripts/publish/notices.pl`) |
| `code/languages` | the same, and it was the worst: 58 texts of licences for VS Code's grammars and themes |
| `code` | needs `textmate`. Young: its names still change |
| `lsp` | nothing is missing |
| `workbench` | needs `code` |
| `tune` | it works in Velvet's own gallery: for another app nothing makes the marked copy of the sources that it asks for |

Everything in `apps/`, `common/` and `scripts/` is a tool or an app of the repository and no package for others.

## How others do it

| | From their documentation | Here |
|---|---|---|
| npm | [`npm publish --workspaces`](https://docs.npmjs.com/cli/v11/commands/npm-publish) goes through all; a name and number can never be used again, even after it was taken away; [taking away](https://docs.npmjs.com/policies/unpublish) is possible for 72 hours, with conditions; `--dry-run` shows what would go | **Taken:** look at the archive before, and never count on taking back. **Otherwise:** no dry run, but a whole registry on one's own machine, which also shows what the one who installs gets |
| crates.io | [A publish is permanent](https://doc.rust-lang.org/cargo/reference/publishing.html); a yank deletes nothing and only keeps new users off; `cargo publish --workspace` orders by dependency, and [isn't atomic](https://blog.rust-lang.org/2025/09/18/Rust-1.90.0/): a failure leaves a part published | **Taken:** dependencies first, and the same command again after a failure. Velt's passes by what is there |
| NuGet | [No deleting, only unlisting](https://learn.microsoft.com/en-us/nuget/nuget-org/policies/deleting-packages), as builds depend on what is there; [`--skip-duplicate`](https://learn.microsoft.com/en-us/dotnet/core/tools/dotnet-nuget-push) goes on past what is there; [libraries of each system](https://learn.microsoft.com/en-us/nuget/create-packages/native-files-in-net-packages) lie in one package under `runtimes/<system>/native`, built elsewhere and brought to the machine that packs | **Taken:** libraries are made on each system and come together on one machine. **Otherwise:** whoever installs fetches their own system's alone |
