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

`packages/app/src/tools/pack.velt`, with its parts under
`src/tools/pack/`: a published package carries what lies below `src/`.
No module that an app imports from `velvet/app` imports anything of
`tools/`, and a test holds that: nothing of the packer is linked into an
app. It uses
Velt's library and `velvet/app`'s own modules alone, no other package:
a tool's own dependencies don't come along with a package.

`packing.velt` there is the steps in their order, on a machine that is
handed in, so that a test gives its own; `pack.velt` hands it the real
one.

`pack.velt` is the one place in Velvet's Velt code that asks
which system it runs on: a packer is about systems, and `velt pack` with
nothing named means this one. All below it takes the system as a value.

(The earlier page put it into `velvet/native`. `velvet/app` already
holds the reader, the plan and each system's writers, and an app that
packs has it written down.)

| Part | What it does | Comes from |
|---|---|---|
| `pack.velt` | Reads the arguments, prints help, calls the rest in order, turns a refusal into one message and an exit code (2 usage, 1 refused or failed, 0 made). | new |
| `arguments.velt` | `[system] [--variant name] [--plan]` as data; every wrong word has its sentence from the other page. | new |
| plan and files | `planOf`, `packedFiles`: the plan, the `.desktop` file, the variant's name. | there (`src/`) |
| `build.velt` | Starts the Velt that started us: `build --release -o <work>/<name>`, each argument by itself, no shell, with Velt's own linker asked for (`VELT_LINKER=bundled`): a Velt without it says so, and the program runs from glibc 2.31 on. | `package.sh` |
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

**Done for Linux.** `scripts/package.sh` keeps its name and its use in this repository and
becomes a few lines there: go to `apps/<app>`, run the program, which until
Velt starts a package's commands is `velt run <velvet/app>/src/tools/pack.velt --`.
`scripts/package/linux.sh` is gone: the program's output equalled its
for Hello and Hearth, the same list of entries, each file's bytes, the
same rights. Its AppImage is made of the packed archive by
`appimage.sh`. `common.sh` stays for the Mac's and Windows' scripts. `try-linux.sh` stays as it
is; it is the proof on a clean system and takes only the archive.

`git archive` and the fixed build folder go too. The program packs the
folder as it stands, as `velt build` does, and says so when Git knows of
changes that aren't committed — if there is a Git at all; it is not
needed.

## Licences without this repository

The only source is the packages an app has. A package that brings
something with a notice of its own says so in its `src/app.needs.velt`,
and ships the text:

```ts
export const needs = {
  notices: [{ title: "wgpu-native", file: "LICENCE-wgpu-native.txt" }],
};
```

Read as data like the rest of that file, for every package the lock
reaches, also those that come through another. A named file that is
missing, empty or outside its package stops the pack. Velvet's own two
licences and Velt's come with `velvet/app`, the graphics library's with
`velvet/gpu`, those of Wayland's protocols with `velvet/platform` and the
sound decoders' with `velvet/sound`; a test holds each against the file it
was made from, and that each of our packages names what it holds of
somebody else's. A package that names none has the licences beside its
`package.velt` taken along whole, those that Velt publishes with it
(`LICENSE`, `COPYING`, `NOTICE` and the like), and the pack says so in a
line; one without any is named once, and the pack goes on. What is reached
goes along: a package has no way to say
"only sometimes", so Wayland's stand in every system's package.

## What it needs of Velt

Asked and answered.

1. **A package's commands** (`tools` in `package.velt`): needs a coming
   Velt. `velvet/app` names `pack`, so a project that has the package has
   `velt pack`, and `velt tool velvet/app pack` where another package has
   a command of that name too. Only who types it runs it. Arguments and
   exit code pass through. Until then the program is started by
   `velt run`.
2. **What a tool is told:** `VELT_TOOL_INFO` names a file with the Velt
   that runs, the project and its packages with their folders
   (`src/installed.velt`). Then the lock isn't asked: a package from a
   registry is read in its own folder, the packages of the app's tests
   alone are left out, and the build is done by the Velt that was typed.
   A file of another make stops the pack: nothing is guessed. Without it
   `project.velt` finds a workspace's packages beside the lock.
3. **The linker:** the program asks for Velt's own for its build.

Not needed: a way to tell `velt build` the variant. The packer writes
the name beside the program and `appVariant()` reads it there; one
program serves every copy.

## Android, the next part

**Plan, to be agreed before code.** Today `scripts/android/` makes an
app from this checkout, by shell and Python. [Android](E15-pack.md#android)
says what the finished command must prove; this is how we get there.

### What it makes

| | `velt pack android --variant staging` | `velt pack android` (store) |
|---|---|---|
| For | A phone in the hand, a tester | Google Play |
| File | `Hello-0.1.0-staging.apk` | `Hello-0.1.0.aab` |
| Processors | arm64 | arm64; the store makes what each phone gets |
| Key | One for tries, made once for this user, outside every project | The app's own, named by `--keystore` and `--alias`. Without it nothing is made |
| Goes onto a phone by | `adb install`, or a tap on the file | The store alone: [a bundle can't be installed](https://developer.android.com/build/building-cmdline#build_bundle) |

The store's file is a bundle and no `.apk`, otherwise than the other page
says: Play has asked new apps for
[its own signing](https://developer.android.com/studio/publish/app-signing#app-signing-google-play)
since August 2021, which goes with bundles. Each copy but `store` is a
try, as everywhere. An emulator on a PC wants x86_64: with the first try
there, as a second folder of libraries in the same `.apk`.

### What it needs on the machine

| | A try | The store | Said when it is missing |
|---|---|---|---|
| A Velt that builds for Android | yes | yes | Needs a coming Velt |
| A JDK, 17 or later (`JAVA_HOME`, else the path) | `keytool`, and Java for `apksigner` | `jarsigner`, and Java for `bundletool` | `Android needs Java. Install JDK 17 or later.` |
| The SDK (`ANDROID_HOME`): platform 36, build tools | `aapt2`, `apksigner` | `aapt2` | `Android needs build-tools and platforms;android-36. Install them with Google's sdkmanager.` |
| `bundletool` (`--bundletool file`) | no | yes | `A bundle for the store needs bundletool. Download it from Google's page and name it with --bundletool.` |

The pack fetches none of these and accepts nobody's licence for them.
Any of the three desktops can do it. What we spare people:

- **No `javac` and no `d8`.** The host's Java is ours and the same in every
  app, so `velvet/platform` brings it as a finished `classes.dex`. A test
  holds the list of its sources' sums beside it: who changes the Java and
  forgets the file sees red.
- **No `zip`, no `zipalign`.** `zip.velt` learns to leave an entry as it is
  and to begin it at a multiple of 16 KB, as the libraries want it.
- **No NDK**, if Velt links for Android by itself. To be seen; else it is
  one line more in the table.
- **FreeType and HarfBuzz**, which `text.sh` fetches today, have to come
  with `velvet/text`, or no app outside this repository can be packed.

### The steps

1. The plan and its files: manifest, names by language, icon in its
   layers. All there since step 3, and none seen by `aapt2` yet.
2. `velt build --release` for `aarch64-linux-android`, as a library.
3. `elf.velt` learns arm64: only libraries that
   [every Android lets an app open](https://developer.android.com/ndk/guides/stable_apis),
   and pages of 16 KB.
4. `aapt2 compile` and `link`: our files become the manifest and the
   table of resources.
5. The archive, by `zip.velt`: `classes.dex`, `lib/arm64-v8a/`, `assets/` and
   `package-assets/`, LICENCES.txt among them. Libraries and files are left
   as they are: the host reads them where they lie. A name that
   `velvet/files` can't be asked for is refused.
6. Signed, last: `apksigner` for an `.apk`; `bundletool build-bundle`, then
   `jarsigner` for a bundle, as
   [`apksigner` can't sign one](https://developer.android.com/build/building-cmdline#sign_cmdline).
   The bundle's configuration says `uncompressedGlob: ["assets/**"]`, or a
   store would pack the app's files smaller and no read would work.
7. Looked at again: our reader against the list, `apksigner verify`, and
   `aapt2 dump badging` against the plan (id, version, name, permissions).

A password is read from standard input alone (`--passwords-stdin`) and
handed on the same way: never a word of a command, which others on the
machine can see. The key for tries protects nothing, so its password is
no secret either; it lies in the user's own data folder, and `store`
refuses it even when it is named.

### How others do it, for Android

- [Flutter](https://docs.flutter.dev/deployment/android): `flutter build
  appbundle` for the store, `flutter build apk` beside it, both by Gradle;
  the key's password stands in a file of the project that one must keep
  out of Git. **We take** the bundle for the store and one file to
  install for a try. **Otherwise:** no Gradle, and no file with a
  password.
- [Google's own page](https://developer.android.com/build/building-cmdline#build_bundle)
  has the way without Gradle: `aapt2`, a zip for the one module,
  `bundletool`, `jarsigner`. **We take** it as it is. It warns that
  the SDK's `aapt2` doesn't go with `bundletool` and names another
  download. Whether that is still so has to be tried; if it is, the
  table above gets a line.

### Order of work

1. `zip.velt` with entries as they are and at their places, `elf.velt` for
   arm64, the tools' commands as lists of words: on any machine, with
   made-up files.
2. A try of Hello, compared with what `scripts/android/pack.sh` makes, and
   started in an emulator.
3. The `classes.dex` and the text libraries with their packages: an app
   outside the repository.
4. The bundle; `bundletool` makes the `.apk` of it that is then started.

### To be decided

1. The `classes.dex` in Git: a made file, of 1,500 lines of Java, for a JDK's
   compiler and `d8` less on everybody's machine. Proposed: yes.
2. The bundle as the one file for the store. An `.apk` for other stores
   and for a page of one's own would be an option later. Proposed: yes.
3. Steps 2 to 4 need the SDK on a machine of ours, whose licence somebody
   has to accept.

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
2. **Done.** `pack.velt` for Linux inside this repository: Hello and Hearth,
   compared entry by entry with what `linux.sh` makes, then
   `try-linux.sh` on a clean system. `package.sh` calls it; `linux.sh`
   goes.
3. **Done.** The notices from packages.
4. An app in an empty folder outside the checkout, by
   `scripts/outside/pack.sh`: both spellings of the command, a stray file
   beside the program that stays behind, a path from
   `import.meta.filename` that is refused. It needs the coming Velt.
5. **Written, not run on Windows yet.** Windows: `pe.velt` reads a
   program, `pe-dress.velt` gives it its icon, its words and no console,
   `png.velt` makes the icon's sizes, `zip.velt` the archive, and
   `windows.velt` lays out the folder. No Perl, no PowerShell and no
   `tar.exe`, which [the other page](E15-pack.md) still asks for: so the
   package is the same wherever its tests run. `scripts/package/win.sh`
   goes when a real run gave what it gives.
6. The Mac by the same parts, its `.icns` too. Web and phones after it,
   each a part of its own.

## Decided

- The tar is written in Velt, and the program's dynamic part is read in
  Velt: no GNU `tar`, no `objdump`.
- `notices` in `app.needs.velt`, without a condition.
- The AppImage is a later part.
