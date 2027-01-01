# E15 · The command that packs, first part: Linux

**Plan, to be agreed before code.** [Pack an app from its own folder](E15-pack.md)
says what `velt pack` is at the keyboard and what every system's part
must prove. This page is the next step towards it: where the program
lives, what it is made of, what moves out of `scripts/package.sh`, what
it needs of Velt, and the order of the work. Linux comes first; the other
systems follow its shape.

## Today, and what is wrong with it

`scripts/package.sh <app>` packs an app of `apps/`. It is Bash with Perl
inside, takes the commit by `git archive`, builds in one fixed folder and
reads licence texts out of this repository. An app that has Velvet as a
package has none of that. Since step 2 the scripts already ask
`packages/app` for the plan and its files (`velvet-files`); what they
still do themselves is build, check the program, lay out the folder,
gather the licences and make the archive.

## One program, in `velvet/app`

`packages/app/tools/pack.velt`, with its parts under `tools/pack/`. It
stands beside `src/` and not in it: what an app imports from `velvet/app`
can't reach it, so nothing of the packer is linked into an app. It uses
Velt's library and `velvet/app`'s own modules alone, no other package:
a tool's own dependencies don't come along with a package.

(The earlier page put it into `velvet/native`. `velvet/app` already
holds the reader, the plan and each system's writers, and an app that
packs has it written down.)

| Part | What it does | Comes from |
|---|---|---|
| `pack.velt` | Reads the arguments, prints help, calls the rest in order, turns a refusal into one message and an exit code (2 usage, 1 refused or failed, 0 made). | new |
| `arguments.velt` | `[system] [--variant name] [--plan]` as data; every wrong word has its sentence from the other page. | new |
| plan and files | `planOf`, `packedFiles`: the plan, the `.desktop` file, the variant's name. | there (`src/`) |
| `build.velt` | Starts the Velt that started us: `build --release -o <work>/<name>`, each argument by itself, no shell. | `package.sh` |
| `elf.velt` | Reads a program's dynamic part itself, as `pe.velt` will a Windows program: the newest glibc it asks for, the libraries it needs. Refuses more than glibc 2.35 and a library outside the list. No `objdump`: nobody has binutils by nature. | `linux.sh` `fits` |
| `paths-inside.velt` | Looks through a file for the project's, the cache's and the home folder, in UTF-8 and UTF-16LE, without regard to capitals. Says which kind was found, never the path. | `common.sh` `names_no_folder` |
| `assets.velt` | The visible files under `assets/`, one entry each; refuses a link that leads out. | `common.sh` `assets` |
| `notices.velt` | The licences of what goes along, from the packages themselves (below). | `common.sh` `licences` |
| `tar.velt` | Writes the archive: entries sorted by name, owner and group 0, fixed rights, then `gzip` of Velt's library. Reads it back and compares it with the list. | GNU `tar` |
| `linux.velt` | The folder's layout: `bin/<name>`, `share/<name>.desktop`, `.png`, `velvet-variant`, `assets/`, `LICENCES.txt`, `install.sh`. Every entry named; nothing is taken because it lies in a folder. | `linux.sh` |

Every reader takes text or bytes and gives data, so each is tested
without a compiler, an SDK or another system: a small made-up program
that asks for a newer glibc, an archive with one entry too many, a
program with a home folder in two-byte letters. These are the negative
cases of `scripts/package-test.sh`, carried over one by one, each with
its break.

The only program it starts on Linux is `velt`.

**Writing the archive and reading the program ourselves** are done
otherwise than the other page says (it asks GNU `tar`, `gzip` and
`objdump`); both are decided. A tar file is a
header of 512 bytes for each entry; written in Velt it is the same on
every system, needs no `tar.exe` on Windows later, and the order and the
owner are ours by construction and not by options. The AppImage stays
out of this part: it fetches a start program, and a pack fetches nothing.

## The scripts afterwards

`scripts/package.sh` keeps its name and its use in this repository and
becomes a few lines: go to `apps/<app>`, run the program, which until
Velt starts a package's commands is `velt run <velvet/app>/tools/pack.velt --`.
`scripts/package/linux.sh` and the Linux half of `common.sh` go when the
program's output equals theirs for Hello and Hearth: the same list of
entries, each file's bytes, the same rights. `try-linux.sh` stays as it
is; it is the proof on a clean system and takes only the archive.

`git archive` and the fixed build folder go too. The program packs the
folder as it stands, as `velt build` does, and says so when Git knows of
changes that aren't committed — if there is a Git at all; it is not
needed.

## Licences without this repository

Today their texts are read from files of this checkout. Outside it the
only source is the packages an app has. Proposed: a package that brings
something with a notice of its own says so in its `needs.velt`, and
ships the text:

```ts
export const needs = {
  notices: [{ title: "wgpu-native", file: "LICENCE-wgpu-native.txt" }],
};
```

Read as data like the rest of that file, for every package the lock
reaches, also those that come through another. A named file that is
missing stops the pack. Velvet's own two licences and Velt's come with
`velvet/app`. What is reached goes along: a package has no way to say
"only sometimes". The line in `needs.velt` is agreed.

## What it needs of Velt

Asked of Velt's coordinator through ours; nothing here is built around
a guess.

1. **A package's commands** (`tools` in `package.velt`, run only when
   typed, arguments and exit code passed through). Decided there. We
   need in addition that the files of a tool travel in the published
   package though they are outside `src/`.
2. **What a tool is told:** the path of the Velt that runs it, and for
   each package the lock reaches the folder its files lie in. Today
   `project.velt` finds them for a workspace beside the lock; for a
   package from a registry only Velt knows the place.
3. **Release programs that name no folder:** needs a coming Velt.
4. **Velt's own linker in the Velt people install**, on Linux: the
   system's links for that system's glibc and newer. Without it the
   glibc check refuses on every newer distribution.
5. **Where a build writes:** `-o` is there; whether the cache and the
   temporary folder can be set for one child alone is to be asked.

Not needed: a way to tell `velt build` the variant. The packer writes
the name beside the program and `appVariant()` reads it there; one
program serves every copy.

## How others do it

- [.NET's `dotnet publish`](https://learn.microsoft.com/en-us/dotnet/core/tools/dotnet-publish)
  restores, builds and writes one folder that is "ready for deployment",
  under the project's output by configuration and system, and calls
  itself the only supported way to prepare an app. It makes no
  installer. **We take** the one command that does the steps before it
  by itself and the fixed place under `target/`. **Otherwise:** it may
  publish for another system from any machine, as its programs are
  carried by a runtime; ours are linked for one system, so a desktop is
  packed on itself.
- [Flutter's page for Linux](https://docs.flutter.dev/deployment/linux)
  leaves the formats to tools beside it: a snap by `snapcraft`, AppImage,
  deb and rpm by a community tool, Flatpak by another. **We take** the
  split: first a folder that runs, then formats as later parts.
  **Otherwise:** our first result is already an archive one can hand on,
  not a folder that waits for a second tool.
- [Tauri's page on AppImage](https://tauri.app/distribute/appimage/)
  says to build on the oldest system one means to support, as glibc
  breaks on older ones, and recommends a container for it; its AppImage
  brings every library along and grows by tens of megabytes. **We
  take** the warning, and answer it otherwise: Velt's linker links for
  an old glibc on any machine, and the pack reads the program and
  refuses one that asks for more. Nothing is brought along that every
  desktop has.

## Order of work

1. The readers and the writer of the archive (`elf`, `paths-inside`,
   `assets`, `tar`), each with tests and breaks. No program is built.
2. `pack.velt` for Linux inside this repository: Hello and Hearth,
   compared entry by entry with what `linux.sh` makes, then
   `try-linux.sh` on a clean system. `package.sh` calls it; `linux.sh`
   goes.
3. The notices from packages, once the line in `needs.velt` is agreed.
4. An app in an empty folder outside the checkout, when Velt has what
   points 1 to 3 above ask: both spellings of the command, a stray file
   beside the program that must stay behind, a path from
   `import.meta.filename` that must be refused.
5. Windows, then the Mac, by the same parts (`pe.velt` for `pe.pl`, a
   zip written as the tar is). Web and phones after them, each a part
   of its own.

## Decided

- The tar is written in Velt, and the program's dynamic part is read in
  Velt: no GNU `tar`, no `objdump`.
- `notices` in `needs.velt`, without a condition.
- The AppImage is a later part.
