# E15 · The command that packs, first part: Linux

**Plan, to be agreed before code.** [Pack an app from its own folder](E15-pack.md)
says what `velt pack` is at the keyboard and what every system's part
must prove. This page is the next step towards it: where the program
lives, what it is made of, what moves out of `scripts/package.sh`, what
it needs of Velt, and the order of the work. Linux comes first; the other
systems follow its shape.

## What it makes, and what has really run

`velt pack` itself needs a coming Velt; until then the same program is
started by `velt run` ([below](#the-scripts-afterwards)).

| Command | Makes | Packed on | Really run | Not run yet |
|---|---|---|---|---|
| `velt pack linux` | `.tar.gz` | Linux | Hello and Hearth, unpacked and started on a bare Debian 13; an app outside this repository | another processor than x86-64 |
| `velt pack windows` | `.zip` | Windows | its parts by tests, with made-up programs | the whole pack, on Windows |
| `velt pack mac` | `.dmg` | a Mac | its parts by tests, with made-up programs | the whole pack, on a Mac; Apple's signature and its check of the file |
| `velt pack web`, a window in a page | a folder, `site/` | any; tried on Linux | Hello and the gallery in Chromium; an app outside this repository, and its second version laid over an open first one | Safari, Firefox; packed on Windows or a Mac |
| `velt pack web`, a server that writes its pages | `.tar.gz` for Linux | Linux | the shelf, on a bare Ubuntu 22.04, walked through from a browser | the page's own script: needs a coming Velt |
| `velt pack android --variant …` | `.apk` to try | any; tried on Linux | Google's tools take the file, with a made-up library in it | with a real library, in an emulator, on a phone: needs a coming Velt, and the host's `classes.dex` |
| `velt pack android`, for the store | `.aab` | any; tried on Linux | the key: a JDK's own `keytool` and `jarsigner`, with a made-up bundle | `aapt2` and `bundletool` for it, a real library, Play: needs a coming Velt |
| `velt pack ios --simulator` | the `.app`, signed for nobody | a Mac with Xcode | its parts by tests, with made-up programs and tools | on a Mac: needs a coming Velt |
| `velt pack ios` | `.ipa`, and the `.app` too where it isn't the store's | a Mac with Xcode | the same, and with made-up profiles | on a Mac, on a device; the store |

`--plan` works for each of them on any machine. A file that holds a
private key stops all of them.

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
goes along, unless the notice names its systems: `systems: ["linux"]`, as
Wayland's do. A server for the web is a program for Linux, and has those
too. A notice for another system is looked for all the same: one that is
missing stops the pack everywhere.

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

## The web, the next part

**A plan, to be agreed before code.** `velt pack web` makes one of two
things, as an app on the web is one of two things. Which, is read from
the `dependencies` in its `package.velt`, and `--plan` says it first:

| The app has | It is | One hands on |
|---|---|---|
| `velvet/native` | a window in a page: its program runs in the browser | the folder `target/web/<variant>/site/`, for any server of files |
| `velvet/web/ssr` | pages that a server of its own writes | the archive `target/web/<variant>/<name>-<version>-web-linux-x86_64.tar.gz`, for a machine with Linux |

With both it stops: `This package has a window and a server. Pack them
from a package each.` With neither: `Web needs velvet/native or
velvet/web/ssr.` Nothing is guessed from the files.

What is built lies in `work/` beside the result; the result is written as
`.new` and takes its place whole or not at all. The writer is
`src/tools/pack/web.velt`: bytes in, entries and reasons out, as for the
desktops. The only program it starts is `velt`.

### A window in a page

Made on any desktop, by `velt build --release --host velvet/wasm`.

```text
site/
  index.html              the one file that changes its content under its name
  app.webmanifest
  icon-192.png  icon-512.png  icon-180.png
  LICENCES.txt
  app-3f9c01d2a4b8/       all that belongs to this build
    page.mjs  velt_web.mjs  velt_modules.mjs  hosts/…
    program.wasm
    assets/…  assets.json
    package-assets/<package>/…
```

- **Each build has a folder of its own,** named by a sum over the paths and
  bytes of its entries in their order, so the same source gives the same
  name on every system. `index.html` is made last, as it names the folder.
  Two versions never mix: a page that somebody has open goes on loading
  its own files as long as the old folder is there. So the new folder is
  uploaded first, `index.html` last, and the old folder goes days later.
  A browser may keep the folder for good and asks for `index.html` each
  time. For this `page.mjs` and the list of files have to look beside
  themselves (`import.meta.url`), and not beside the page as today.
- **`index.html`** is the one of `velvet/wasm`, with the title, `lang`, the
  icons, the manifest and the variant's name put in, each written as HTML
  takes it. A place that isn't there exactly once stops the pack. An
  author writes no HTML and no JavaScript.
- **The address:** all paths are relative, so the folder may lie anywhere.
  An app whose router has a `base` says it as `web.scope` too; the page
  then gets `<base href>`, as `/shop/books/7` would else look for its files
  under `/shop/books/`. The server then gives `index.html` for every
  address below that has no file, which the command says at its end.
- **The manifest** has what `app.config.velt` says under `web`; without a
  word there it says `display: "browser"`, and no browser offers to install
  the app. The icon's sizes are made from `icon` unless `web.icons` names
  them, and then each picture's real size is checked, before the build. A page
  has one title: `locales` can't change it, nor are `opens` and `scheme` told
  to a browser yet, and the pack says so. No service worker:
  what works offline is the app's matter.
- **`appVariant()`** reads the name from the page: `velvet.variant`, the word
  that Android's manifest has for it. A name that is none is an error, as on
  a phone.
- **Checked before it is done:** every module that `velt_modules.mjs`
  imports is there; the program is one of WebAssembly; the unpacked size
  stands in `page.mjs`; the list names each file with its size, those of
  packages with a `/` before them as `velvet/files` reads it; no entry
  holds a path of this machine. The gallery's program, built with today's
  compiler, holds none.
- **Made small once:** beside the program and each script lies a `.br`, the
  same file by brotli, for a server that is told to hand it out. Velt's
  library makes it; where there is Node, that makes the program's, as it
  finds more. What Node gives is unpacked and compared first. Packed twice
  the files are the same byte for byte; a `.br` is too where Node, in the
  same version, was there both times. The app's own files go along as they
  are, and a `.br` among them is the app's.
- **Said at the end:** the size, plain, with gzip and with brotli, and what
  the server has to send: https, `application/wasm`, `index.html` with `no-cache`, and for
  an app with threads the two Cross-Origin headers. No file for one host's
  own way of setting headers.

### Pages with a server

What is handed on is a program that listens, with its files beside it: the
Linux archive without what belongs to a desktop (no `.desktop` file, no
icon, no `install.sh`).

```text
<name>-<version>-web-linux-x86_64/
  START.txt               what it has to be given where it runs, and how it starts
  bin/<name>              the server
  share/velvet-variant
  share/LICENCES.txt
  share/assets/…          the server's own files: no request reaches one by itself
  share/package-assets/…
  share/public/…          what anybody may fetch: the stylesheet, pictures, the page's script
```

- **A file in `public/` can be read by everybody.** That line stands in bold
  in the guide too. It is a folder of its own, so that nobody has to
  remember which file is private: what
  the app has in `public/` beside its `package.velt` goes to `share/public/`,
  `assets/` stays the program's. A name that begins with a point goes along
  in neither, which the pack says, but for `public/.well-known/`, where others
  look for an app's links and a security address, and a link that leads out stops the pack, as today: it is the
  same walk as for `assets/`.
- **Where the secrets are not.** Not in the archive, and not in the plan or in
  a message. A key, a password or a database's address is read by the
  server from its surroundings as it starts. The packer reads no such
  variable and packs no `.env`. A file with a private key in it
  stops the pack, with the file's name, on every system. For a server so do a
  store of keys, a `.env` under another name and a database: by what begins
  the file, or by its name. What somebody writes into the source is in the program: no packer can tell.
- **The page's script** is made by `velt build --js`, which needs a coming
  Velt, into `public/`, with a sum in its name. What is the server's alone
  can't get into it: the build refuses such a file, and a test holds a
  word of a server's file against the script. Until then an app is packed
  without a script, and says so; the shop works that way.
- **Linux first, and made on Linux:** the program is for the machine it is
  built on, and that is where servers run. Its libraries and its glibc are
  held against the same list as a desktop program's, without the window's.
  The entries are a list of its own in `web.velt`; the archive and the
  look at the program are `tar.velt` and `elf.velt` as they are.
- **Licences** go along for each package that is in the server or in the
  page's script.
- **What it has to be given:** only its author knows which variables it reads,
  so the app's file names them, `web.environment`, each in words and never
  with its value. `START.txt` says them to who runs the server, and the
  command says their names at its end. Where the file names none, both say
  that.

It doesn't make a container, a service's file or a copy on somebody's
machine: each is one line of somebody else's tool around this archive.

### What it needs of others

| What | Whose |
|---|---|
| One function that answers for `share/public/`: types, how long to keep, a name's sum; today the shelf and the shop each have their own, told by a variable where the folder is | `velvet/web/ssr` |
| `velt build --js`, and where an app names the file its page begins with | Velt |

### Order

1. **Done.** `web.velt` for a window, compared file by file with what
   `scripts/web/page-folder.mjs` makes of Hello and the gallery: the same,
   but for the folder that each build has for itself. `velvet/wasm` tells
   the modules where that is (`home` of `host`), and `velvet/files` asks
   there.
2. **Done.** Title, language, icons, manifest, `web.scope`, the variant.
   `web-manifest.velt` writes the manifest from the plan, as the other
   systems' own files are written; `web-index.velt` puts the words into the
   page, `web-icons.velt` makes the pictures.
3. **Done, but for what goes.** `scripts/outside/pack-web.sh`: an app that
   has Velvet from a registry alone is packed twice with the same result,
   and served from a folder below the site's root; then a second version is
   laid over the first while that is open. The first reads its own file
   still, and without its folder it can't. A stray file stays behind, and a
   title with `</title>` in it is a text. Typing and scrolling were tried
   with the gallery. `web-app.sh` and `page-folder.mjs` go when each app
   that is opened in a browser has an `app.config.velt`, and the pinned
   Velt starts `velt pack`; `told.mjs` goes then too.
4. **Done.** Pages with a server, by the shelf, without a script:
   `web-server.velt` names the entries, `not-for-others.velt` says what stops
   a pack. `scripts/web/shelf-packed.sh` leaves a key, a database, a folder of
   data and an `.env` beside the app and looks that none of it is in the
   archive; unpacks that elsewhere, starts the program from another folder with
   an empty environment, and walks through it with scripts off. Once by hand
   the same archive ran in a bare Ubuntu 22.04, in a container with nothing
   of ours: glibc 2.35, no user's rights, a disk that can't be written.
5. The script, with the shelf, when the compiler writes one.
6. A small server of files for trying a folder on one's own machine, so that
   nobody needs another program to look at their page. Proposed as a second
   command of `velvet/app`; its name isn't decided.

**Later, and not in 0.7.0:** pages that are written while packing and need no
server.

### How others do the web

- [Flutter](https://docs.flutter.dev/deployment/web) makes one folder,
  `build/web`, and leaves serving to others. Its newer way puts a sum of the
  content into the names of files, keeps those for good and `index.html`
  never, and advises to leave the last version's files beside the new ones.
  **We take** all of that. **Otherwise:** the sum is the folder's and not each
  file's, so names in the program stay as written. What it costs: a new
  version loads unchanged files once more.
- [Next.js](https://nextjs.org/docs/app/api-reference/config/next-config-js/output)
  makes a `standalone` folder with a small server and only the files it
  needs; `public` and the static files are left out, to be copied by hand or
  given to a CDN, and a `.env` that the build read goes along. **We take** the
  server with its files and nothing to install. **Otherwise:** what the
  browser fetches is in the archive, as without it the page is bare, and
  no `.env` ever is.
- [SvelteKit's server](https://svelte.dev/docs/kit/adapter-node) is a folder
  that is started with its settings from the surroundings: the port, the
  address it is known by, how many proxies stand before it; `.env` files
  aren't read there. **We take** the same line between what is packed and
  what is said at the start. **Otherwise:** it writes packed copies (`.br`,
  `.gz`) of each file; ours leaves that to the server in front until somebody
  measures that it should be ours.

## Android, the next part

**Agreed; the order of work below says what is there.** Today `scripts/android/` makes an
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
5. The archive, by `zip.velt`: `classes.dex`, `lib/arm64-v8a/`, `assets/`,
   `package-assets/` and LICENCES.txt at its root. Libraries and files are left
   as they are: the host reads them where they lie. A name that
   `velvet/files` can't be asked for is refused.
6. Signed, last: `apksigner` for an `.apk`; `bundletool build-bundle`, then
   `jarsigner` for a bundle, as
   [`apksigner` can't sign one](https://developer.android.com/build/building-cmdline#sign_cmdline).
   The bundle's configuration says
   `uncompressedGlob: ["assets/**", "package-assets/**"]`, or a store
   would pack the app's files smaller and no read would work.
7. Looked at again: our reader against the list, `apksigner verify`, and
   `aapt2 dump badging` against the plan (id, version, build).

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

1. **Done.** `zip.velt` with entries as they are and at their places,
   `elf.velt` for arm64, the tools' commands as lists of words: on any
   machine, with made-up files.
2. **Written, not started on a phone yet.** Google's tools take the file of
   a try that has a made-up library. Still to come: a try of Hello,
   compared with what `scripts/android/pack.sh` makes, and started in an
   emulator.
3. The `classes.dex` and the text libraries with their packages: an app
   outside the repository.
4. **The bundle is written, and `bundletool` has never seen it.** A JDK's own
   `keytool` and `jarsigner` took the password by the standard input, and
   the file they signed was read rightly. Still to come: `bundletool` makes
   the `.apk` of it that is then started.

### What the store's bundle needs, to be tried

- [`bundletool`](https://github.com/google/bundletool/releases), a `.jar` of
  Google's with a free licence. Nobody here has downloaded it. It is named
  with `--bundletool`, and started by the same Java as the rest.
- Perhaps another `aapt2`: Google's page
  [says](https://developer.android.com/build/building-cmdline#build_bundle) that
  the one in the SDK's build tools doesn't go with `bundletool`, and names one in its
  Maven repository. We start the SDK's. If `bundletool build-bundle` refuses
  what that makes, the other needs an option of its own here.
- The words of `BundleConfig.json` are from Google's
  [page](https://developer.android.com/build/building-cmdline#bundleconfig) and its
  format: whether the files of `assets/` and `package-assets/` come out as
  they are, and a library at 16 KB, is seen in the `.apk` that
  `bundletool build-apks --mode=universal` makes.
- The app's own key:
  `velt pack android --keystore ../keys/app.p12 --alias my --passwords-stdin --bundletool ../bundletool.jar`,
  with the keystore's password on the first line of the standard input and
  the key's on the second, where it has its own. Before the build the key
  signs a small file, which alone shows that both are right, and its
  certificate has to hold
  [until after 22 October 2033](https://developer.android.com/studio/publish/app-signing#considerations).
  A key that lies in the project is refused, as it would go along with the
  source.

### Decided, for Android

- The `classes.dex` is in Git, with a test of its sources' sums and the
  command that makes it written beside it.
- The store gets the bundle. An `.apk` for other stores would be an
  option later.

## iPhone and iPad, the next part

**Agreed; the order of work below says what is there.** Like the Mac's
part it runs on a Mac, here with Xcode. `--plan` works anywhere.

### What it makes

| | `--simulator` | `--variant staging` | the store |
|---|---|---|---|
| For | the simulator on this Mac | the devices that a profile names | App Store Connect |
| File | `Hello.app` | `Hello.app`, `Hello-0.1.0-staging.ipa` | `Hello-0.1.0.ipa` |
| Signed by | nobody (ad hoc) | `--identity name --profile file` | the same, by a certificate and a profile for the store |

`--simulator` is a word of its own, as the simulator is no copy of the
app but another system to build for. An `.ipa` is a zip file with
`Payload/Hello.app` in it. The pack sends nothing: Apple's Transporter or
`altool` does that.

**It asks no account, registers no device and makes no certificate.**
Xcode makes a profile for one id when something with that id is built for
a device. A command of ours that does this with an empty app is a later
part, and says first what it will make in the account.

### The steps

1. The plan is whole, and Xcode has the system's kit.
2. The profile is read before anything is built. It is for this id, it
   hasn't ended, it is for devices or for the store as asked, and it
   allows each right that the plan asks for. `--identity` names exactly
   one of the certificates that are in it, by its sum or by words of its
   name, and that one signs. The keychain is never listed: `codesign`
   alone looks into it. No team, device or person is in any sentence.
3. The icon becomes a full square of 1024 pixels. One that can be seen
   through is laid on `launch.background`; without that it is refused, as
   a phone shows black there. `actool` makes its pictures of it, and of
   the first frame's colour and picture.
4. `velt build --release` for the device or the simulator. The program is
   read: for Apple's chips and for the right one of the two systems, from
   no newer iOS than the plan promises, and bound to nothing but what
   Apple gives every app.
5. The folder: the program beside its files, `assets/` and
   `package-assets/` among them, so that `velvet/files` finds both where
   it looks first. The `Info.plist` gets what the build alone knows, and
   what `actool` wants in it.
6. `codesign`, with the rights that the plan asks for and no others that the
   profile would allow. Then the app is read again: signing may write into
   the program and add its list, and change nothing else.

### How others do it, for iPhones

- [Flutter](https://docs.flutter.dev/deployment/ios): `flutter build ipa`
  makes Xcode's archive and an `.ipa`, `--export-method` says what for, and
  Transporter or `altool` sends it. **We take** one file, sent by Apple's
  own tool. **Otherwise:** there is no Xcode project in an app's folder, and who
  signs is always said and never picked by itself.
- [.NET MAUI](https://learn.microsoft.com/en-us/dotnet/maui/ios/deployment/publish-cli)
  names a key and a profile, and the profile decides what the app is for.
  **We take** those two words. **Otherwise:** a profile of the other kind
  is refused, and a PC doesn't build by way of a Mac on the network.
- [Tauri](https://v2.tauri.app/distribute/app-store/) writes an Xcode
  project and builds that. **Not taken:** it has to be kept in step.

### Order of work

1. **Written, never run on a Mac.** The simulator's and a device's app: each
   program of Apple's is started by a list of words, and made-up ones
   stand in their place in the tests.
2. On a Mac, compared file by file with an app that was put together by hand;
   then started in the simulator and on a device.
3. The `.ipa`: taken apart again it must still be signed rightly, and
   install.
4. The command that gets a profile.
5. The store. Apple asks for
   [the kit of iOS 26](https://developer.apple.com/news/upcoming-requirements/)
   or a later one there.
6. `ios.icons`, for the dark and tinted: written, not seen on a phone yet.

The build for both systems needs a coming Velt.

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
