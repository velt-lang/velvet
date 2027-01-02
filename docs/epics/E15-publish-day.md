# E15 · The day of publishing

Velvet is published together with Velt 0.7.0: 50 packages, one number for all. What can be tried before is tried by `scripts/publish-rehearsal.sh`, in a registry of
the machine that runs it. **A published version is never replaced and never goes away.** So everything that can be wrong is looked at before step 7.

## Before the day

| What | Done when |
|---|---|
| The page's half of `velvet/web` is in the packages ([the plan](../framework/page-half-plan.md), with the next Velt). Today an installed `velvet/web` gives a server's HTML and no page that lives: `mount` and `hydrate` throw | `scripts/publish/open.txt` has no line |
| A page made from the installed packages alone is opened in a browser by the rehearsal: it takes over what the server wrote, and a press counts | the rehearsal does it. Until then `DAY=1` is red, whatever else is right |
| The name `velvet` is ours: who first publishes a package under it owns it and all below | the owner has said with which account |
| The eight private packages: [what each lacks](#what-stays-private) | decided on 2 January: none of them goes out with the first release |
| Each published package's own README.md is right for the day: **it goes out with the package and can't be changed after.** They are written for it and go into the frozen commit (step 2), not before: until then a page's half is made from a checkout, and nine of them say what isn't true yet | `perl scripts/publish/until.pl --packages` finds nothing, and what they say has been run with the compiler of the day: a page's script by `velt build --js` from the installed `velvet/web`, and `velt pack` in a project that has `velvet/app` |
| README.md, `docs/start.md`, `docs/window.md` and the others say how Velvet is installed from the registry | README.md lies ready on a branch and goes into the frozen commit (step 2). The guides follow in step 9. What has to change in them, with file and line: `perl scripts/publish/until.pl` |

**What the public registry takes** (Velt, 2 January): no libraries. A package with C names an address in a release of its own (`native.prebuilt`), and `velt publish` fetches each library from there and
writes its sum into the package. So nobody who installs Velvet needs a compiler for C. 16 MiB an archive, 512 KiB a README; for an account 100 versions and 500 MiB a UTC day: **our 50
packages go out twice in a day and not three times.** The rehearsal holds all four limits.

## The day, in order

"Undo" says what can still be taken back after the step. **Steps 5 and 7 are the owner's:** nobody else makes a public release or publishes.

| | Step | Looked at after it, before the next | Undo |
|---|---|---|---|
| 1 | Velt 0.7.0 is out. Each system installs it **from its release** | `velt --version` says it on each | all |
| 2 | One commit: `perl scripts/velvet-version.pl --set 0.7.0`, and Velt's commit in `scripts/framework-toolchain.sh` and where `scripts/velt-rev.pl` says. **That commit is frozen:** all that follows is made from it. The new README.md is in it, as the rehearsal makes its first app; `main` shows it on the day and not before, since it names Velt 0.7.0. (The libraries' sums change nothing in it: `velt publish` writes them into what it sends) | with that compiler, on macOS, Windows and Linux: `scripts/check.sh --full`, and `DAY=1 scripts/publish-rehearsal.sh` | all |
| 3 | Each system makes its libraries in a fresh checkout of that commit ([below](#the-commands)) | seven files on each | all |
| 4 | The 21 files come together on the machine that publishes, in one folder with nothing else in it | `shasum -a 256` of each is the same there as where it was made | all |
| 5 | **The owner:** the release `v0.7.0` of this repository, at the frozen commit, with the 21 files | `perl scripts/publish/released.pl . 0.7.0 <folder>`: fetches each address without an account, and holds it against the folder | the release can be taken away, as long as nothing is published that names it |
| 6 | The last rehearsal, on the machine that publishes, in a fresh checkout of the frozen commit: `DAY=1 RELEASE=<folder> scripts/publish-rehearsal.sh`. All is as in step 7, but for the registry, which is this machine's | green. It leaves in the folder `record.txt`, each package and the sum of what was sent, and `commit.txt` | all |
| 7 | **The owner. For good:** [the commands](#the-commands), in that checkout. Nobody touches it until it is over | `record.pl` says "50 of 50 packages are there" | `velt yank` hides a version and leaves it there |
| 8 | On each system, in an empty folder with an empty cache, from the public registry: README's first app and its window (the rehearsal has installed and built it by version); a page that a server writes, and a press on it; a small game | all three are right | as 7 |
| 9 | The guides go out, and what README.md still says of before, then it is told | `perl scripts/publish/until.pl` finds nothing | a text can be mended |

## The commands

**Step 3**, on each system, with its own name for `<system>` (`aarch64-apple-darwin`, `x86_64-pc-windows-msvc`, `x86_64-unknown-linux-gnu`). Full paths for `<folder>`:

```sh
cd packages/files && velt native build --target <system> --archive <folder>
cd ../gpu && velt native build --target <system> --archive <folder>
cd ../heapcount && velt native build --target <system> --archive <folder>
cd ../media && velt native build --target <system> --archive <folder>
cd ../platform && velt native build --target <system> --archive <folder>
cd ../sound && velt native build --target <system> --archive <folder>
cd ../text && velt native build --target <system> --archive <folder>
```

**Step 7**, in a new terminal, in the checkout of step 6. Before the first command that can't be taken back:

```sh
velt --version                                                                # 0.7.0
bash scripts/publish/before.sh <folder> https://registry.veltpm.com 0.7.0      # 0 of 50 packages are there; 21 libraries are there as they were made; ok
velt login https://registry.veltpm.com                                        # the account that the owner named
velt owner list velvet                                                        # nobody, or that account
```

`before.sh` only reads. It is red when a variable of Velt's is set (it says the name alone), a local file lies here or in a folder above, the checkout isn't the commit of the last
rehearsal as it is, a library at GitHub's address is another than in the folder, or the registry has a package of this number that isn't the recorded one. Then, and with this it is public:

```sh
velt publish --workspace
perl scripts/publish/record.pl --against <folder>/record.txt https://registry.veltpm.com 0.7.0    # 50 of 50 packages are there
```

Tried on Linux, with stand-ins on the machine itself for GitHub's release and for the registry, and Linux' libraries alone: steps 3, 5 (the comparing), 6 and 7, this one also cut after 6
packages and gone on with. The sums of all 50 were those of `record.txt`. **Not proved before the day:** GitHub's own addresses, which lead on to another host; the public registry; `velt login`.

## Which machine makes which library

| Package | macOS, arm64 | Windows, x64 | Linux, x64 |
|---|---|---|---|
| `files`, `heapcount` | any | any | any |
| `media`, `sound`, `text`, `platform` | **a Mac** (Objective-C takes Apple's headers) | any | any |
| `gpu` (Rust and C) | **a Mac** | **Windows** (from Linux it fails: `math.h` isn't found) | Linux |

"Any" was tried from Linux alone. Simplest is that each system makes all seven for itself. Linux' ask for glibc 2.17 at most, also where they were made on a newer system.

## When one fails in the middle

- **The registry can't be reached, a limit is met, or the command was stopped:** first `before.sh` again, all of it, as before the first command. Is it red, stop: nothing more goes out under this
  number until that is understood. Is it green, it says how many are there; then `velt owner list velvet` and `velt publish --workspace` again, which passes by what is there. Until all are
  there, whoever installs is told which package is missing. (The seven new files `c-headers.json` are the command's own, and `before.sh` knows them.)
- **A library can't be fetched from the release:** that package isn't published, and the command says which. `released.pl` says what is wrong with the release.
- **`… has changed since`:** a file changed between two commands. Stop: back to the commit, then again.
- **Something in a package is wrong, and others are out already:** publish the rest if it does no harm, mend it, and publish all 50 as the next number, 0.7.1, with libraries and a release of its own. A third number has to wait for the next UTC day. Never one package alone: they
  ask for each other by `^` and the number, and one number for all is what we test.
- **It does harm** (a licence missing, a secret, somebody's name): `velt yank` for all packages of the number, not for one. With `velvet/math` alone yanked, an app that had it could no longer add
  `velvet/3d/physics` (tried). A yanked version can still be fetched by who knows it: a secret is changed that same hour, and for anything else that must go the registry's people are asked.
- **Step 8 is red on one system alone:** nothing is told yet, and 0.7.1 follows. The files of the release `v0.7.0` are never changed or taken away: who installs 0.7.0 fetches them, and another file is refused by its sum.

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
| NuGet | [No deleting, only unlisting](https://learn.microsoft.com/en-us/nuget/nuget-org/policies/deleting-packages), as builds depend on what is there; [`--skip-duplicate`](https://learn.microsoft.com/en-us/dotnet/core/tools/dotnet-nuget-push) goes on past what is there; [libraries of each system](https://learn.microsoft.com/en-us/nuget/create-packages/native-files-in-net-packages) lie in one package under `runtimes/<system>/native`, built elsewhere and brought to the machine that packs | **Taken:** libraries are made on each system and come together on one machine. **Otherwise:** they lie in our release on GitHub, the package has their sums, and whoever installs fetches their own system's alone |
