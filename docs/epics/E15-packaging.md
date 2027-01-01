# E15: Packaging

**Folders:** `scripts/package.sh`, `scripts/package/`, `apps/*/app.config.velt`, `packages/app`. **Goal:** somebody who has neither Velt nor this
repository gets one file, and starts the app by a double click. **Done when:** `hello` and Hearth do so on a clean macOS, Windows
and Linux, and a test on each system fails when a file is left out. Nothing is uploaded by any of this.

## One command

`scripts/package.sh <app>`, run on the system it is for, writes to `target/package/`. The steps are the same everywhere. Linux is
packed by `packages/app`'s own program ([The command that packs](E15-pack-command.md)), and `scripts/package/appimage.sh` makes the
AppImage of its archive; what differs on the others lies in `scripts/package/{mac,win}.sh`. Velt builds and links, and has nothing
for icons, folders or archives.

1. Build by `velt build --release`, by LLVM. On Linux in the checkout as it stands, and the script says so when something isn't
   committed; on the others in a fixed folder outside anybody's home, from a copy of the current commit.
2. Lay out the folder: program (the graphics library is in it), the app's own files, icon, licences.
3. Refuse it if the program names a folder of the machine, or needs a library or a glibc that isn't on the list below.
4. Start it from another folder and wait for its first picture, then make the archive.

| | Made | What is special |
|---|---|---|
| Linux | `Hearth-0.1.0-linux-x86_64.tar.gz`; then an AppImage of the same folder | `bin/hearth`, `share/` with the `.desktop` file, icon, licences. A `.desktop` file must name the program by its whole path or have it on `PATH`, so `install.sh` in it puts both into `~/.local` (and takes them out again). The AppImage needs no installing |
| macOS | `Hearth-0.1.0-macos-arm64.dmg` with `Hearth.app` and a link to Applications | `scripts/app.sh` does most of it today. New: version, file types and licences come from the app; `hdiutil` makes the `.dmg` |
| Windows | `Hearth-0.1.0-windows-x64.zip`, a folder with `Hearth.exe` | Velt links every program as a console program, so a double click would open a black window too: the script changes that field in the finished file. Icon and version are added to it as resources. An installer comes later |

## What an app says about itself

Name, version and description are in `package.velt`. The rest is in `apps/<app>/app.config.velt`
([E15 · What the system knows about an app](E15-app-config.md)), which is read as data and never run:

```ts
import type { AppConfig } from "velvet/app";

export const app: AppConfig = {
  title: "Hearth",
  id: "io.github.velt_lang.Hearth",
  icon: "icon.png",
  category: "music",
  opens: ["wav", "flac", "mp3", "m4a"],
  linux: { opens: ["wav", "flac", "mp3"] },
};
```

- `scripts/package.sh` asks `packages/app` for the app's plan for this system and variant, and is given its files: each system's
  own (the `.desktop` file, `Info.plist`), the name of the variant where the program reads it, and the values it read of
  `app.txt` before. `VELVET_VARIANT_PACKED` names another copy than the store's; it lands in `target/package/<variant>/`.
- `icon`: a square PNG of 1024 pixels; the script makes each system's sizes.
- `category`, `opens`: words of our own; one table in `packages/app` (`src/kinds.velt`) turns them into each system's names.
- An app that still has an `app.txt` is packed from that as before, but not on Linux. One with both files is refused.

## How it finds its files

| What | Today | To do |
|---|---|---|
| Graphics library | In the program | Nothing |
| Shaders | In the program | Nothing |
| An app's files | In the folder `assets` beside its `package.velt`, always: `assets()` of `velvet/files` finds them beside the program where it is packed (`assets`, `../share/assets`, `../Resources/assets`), and else going up from the program to the folder with `package.velt`; never where it was started. `package.sh` takes them along by itself | Nothing. No line in `app.txt`, no function in `vui.h` |
| An app's files on Android | Inside the .apk, under `assets/`, stored as they are; `assets()` gives them as parts of that one file (`packages/files/src/stored.velt`). They have no path of their own | Nothing |
| The city's people (`apps/neon/src/files.velt`) | `assets/people`, fetched, not in Git | Nothing |
| glTF files with pictures beside them | By the path given | By name, `loadGltf(name, { from: assets() })` |
| Settings | The user's folder; `scripts/env.sh` turns them off here | Nothing |
| Fonts, hyphenation, ICU | The system's | Nothing; see below |
| Places in error messages | Whole paths of the machine that built it: 9,000 in Hearth, a home folder among them | Step 1 above. Better: Velt gets an option for it |

Songs given on the command line work, and so does "open with" on Linux and Windows. macOS sends an event for it that `platform`
doesn't take yet. A second file starts a second player.

## What Linux must have

Tried on Debian and Ubuntu images with nothing but the packages for this, X11 and Mesa's lavapipe (Vulkan on the processor):

| | Debian 12 | Debian 13 | Ubuntu 24.04 |
|---|---|---|---|
| `hello`, linked by the system's linker on Ubuntu 24.04 | doesn't start: needs glibc 2.38 | | |
| `hello`, linked by Velt's own linker | runs | | |
| Hearth, linked by Velt's own linker | runs, but shows nothing on X11 when drawn by the processor | runs | runs |

(Hearth's window is see-through. For such a one Mesa 22.3's lavapipe hands X pictures of depth 24 where the window has 32, and X
refuses them; `hello` made see-through shows the same, Hearth made solid doesn't. Mesa of Debian 13 and Ubuntu 24.04 does it right. A
graphics card's driver gives X its pictures in another way, so there it should not matter; that is not tried.)

- **Velt's own linker is a must for shipping:** the program then needs glibc 2.30 and the graphics library 2.28. Our pinned
  toolchain is built without it (`--no-bundled-linker`), so packages take a second one beside it (below), named by
  `VELVET_PACKAGE_TOOLCHAIN`. A Velt without one says so, and nothing is packed.
- **Asked for:** a Vulkan driver and `libvulkan1`; FreeType, HarfBuzz, fontconfig and one font; libxkbcommon; libwayland-client
  and -cursor, or libX11 with Xcursor, Xi, Xrandr and Xfixes. Every desktop has them, so we don't bring them along.
- **Better with:** ICU (else word and line ends are guessed), libhyphen, D-Bus, PipeWire or ALSA, fonts for other scripts.
- **Icon:** a desktop finds it by the program's name, which a window tells on Wayland and X11 alike; the `.desktop` file is called the same.
- **To mend:** whoever lacks a library sees nothing: the message goes to a terminal that isn't there.
- **Not opened yet:** M4A, which nothing decodes on Linux; the `.desktop` file leaves it out.

## Making one on Linux

```sh
VELVET_PACKAGE_TOOLCHAIN=velvet-kit scripts/package.sh hello
scripts/package/try-linux.sh target/package/Hello-0.1.0-linux-x86_64.tar.gz
```

`try-linux.sh` takes docker. It starts the package in a clean container from another folder, and once more without each of its files.
The AppImage is started there as root; a user's own needs `fusermount3`, which desktops have, and that is still to be tried by hand.

The toolchain with Velt's own linker, beside the pinned one, from the folder where Velt was built (`lld` from LLVM 18 or newer):

```sh
host=x86_64-unknown-linux-gnu
cp -r dist/velt-0.6.0-$host ../kit && mkdir -p ../kit/lib/velt && cp -L "$(command -v lld)" ../kit/lib/velt/lld
target/release/velt-kit build --target $host --lld ../kit/lib/velt/lld --out ../kit/lib/targets/$host
velt toolchain link velvet-kit "$PWD/../kit"
```

## Making one on a Mac

`scripts/package.sh hello`, then `scripts/package/try-mac.sh target/package/Hello-0.1.0-macos-arm64.dmg`. **Written without a Mac, so no app has been
packed there yet.** What is still to be seen there:

- It takes the system's linker, as Velt's own can't link a large program for a Mac (velt #4905), and asks it for macOS 11
  (`MACOSX_DEPLOYMENT_TARGET`). A program that needs a newer one is refused.
- `try-mac.sh` sees that the program opens a window, on the screen for a moment, but not what is in it: one program sees another's windows
  only by the user's leave.
- What an app opens isn't told to macOS until `platform` takes the event for it (task 6).
- `VELVET_SIGN` names a Developer ID; without it the app is signed for itself only, as `scripts/app.sh` does. That one stays until
  this one has made a package, and the apps that use it have an `app.config.velt`.

## Making one on Windows

The folder holds the program and, as Velt links the C of packages as libraries on Windows, our `velt_c_*.dll` that it needs.
In Git Bash, `scripts/package.sh hello`, then `scripts/package/try-windows.sh target/package/Hello-0.1.0-windows-x64.zip`. **`hello` was packed so and tried on
one PC with Windows 11: it runs from another folder, and without any one of its files `try-windows.sh` says so.** That PC has our tools on it;
no clean Windows was tried. What is known, and how:

- `scripts/package/pe.pl` puts icon and version into a finished program and makes it one without a console window. A small program
  so changed was read rightly by Windows' own functions as Wine has them, and by two other tools.
- A window has the icon of its program (`packages/platform/native/win/window.c`); the test of it passes in Wine.
- `icons.ps1` makes the icon's eight sizes, and the finished program has them.
- `try-windows.sh` starts the program on a desktop that nobody sees, and Windows gives a picture of what the graphics card drew there
  (`PrintWindow`). Somebody has to be logged on: without that no window can show anything.
- A program without a console has no output. Whether Velt's `console.log` takes that calmly is to be seen too.
- With `VELVET_PACKAGE_LINKER=system` Visual Studio's linker is taken. A program that then asks for `vcruntime140.dll` is refused, as not every
  Windows has it. What Velt's own linker makes doesn't ask for it.

## Size

| MB | Program | Graphics library, stripped | Unpacked | `.tar.gz` | `.AppImage` |
|---|---|---|---|---|---|
| `hello` | 21.5 | 7.7 | 29 | 11.6 | 11.3 |
| Hearth | 24.0 | 7.7 | 32 | 12.7 | 12.3 |

The program is stripped already. Of `hello`'s 17 MB of code 42 % is `core`, 21 % Velt's std, 12 % `scene`, 4 % `text`: an app of
one button has the menus, fields, toasts and lists of all. That is work for E7 and for Velt, not for this epic; here it is only
measured, for each package made. A release build of `hello` with nothing cached takes about 4 minutes on 4 cores.

## Licences that go along

In one file, `LICENCES.txt`, put together by the script from texts kept in `scripts/package/licences/`, and in the app's own "About" later.
`scripts/package/licences.py` writes those texts from each project's lock file, once for each version we pin.

- Velvet: MIT or Apache 2.0. Velt's runtime and std: the same, with its `NOTICE` (parts from fdlibm, Arm, TypeScript) and mimalloc (MIT).
- wgpu-native: MIT or Apache 2.0. It is made of 67 Rust packages on Linux, 89 on all systems together: MIT, Apache 2.0, Zlib, BSD, ISC
  and Unicode, whose notices must be kept. They stand in `packages/gpu/LICENCE-wgpu-native.txt`, so whoever takes that package has them
  too. The file also names the one later change of its makers that is in it.
- The AppImage's start program: MIT, with libfuse (LGPL) and others inside.
- Wayland's protocol files (MIT); dr_libs (public domain, only where sound is). FreeType, HarfBuzz and others are opened, not shipped.
- The app's own: the city's people (MIT, with their `NOTICE.txt`).

## Signing: the owner decides

Without it everything works, after a warning. **macOS** says that it can't check the app; one allows it once in the system's settings.
Without a warning it takes an Apple Developer account (paid by the year), a "Developer ID" certificate, the hardened runtime and
Apple's notarization at each release. **Windows** shows SmartScreen's warning; it takes a code signing certificate (paid by the year,
its key on a hardware token or in a cloud service), and a new one is trusted only after some downloads. **Linux** asks for nothing;
a SHA-256 beside the file will do. The script takes a certificate's name from the environment and signs only when there is one.

## Tasks

| Task | What | Test |
|---|---|---|
| 1 Linux | `scripts/package.sh`, `app.txt` and an icon for `hello` and Hearth, `.tar.gz`, licences; `WM_CLASS`; Hearth on Debian 12 | In a clean container, from another folder: the first picture comes, and doesn't with any one file left out |
| 2 AppImage | The same folder in one file. Its start program is another project's, pinned by its sum | The same; and by hand a double click on GNOME and KDE |
| 3 macOS | `.app` and `.dmg` from `app.txt`; `scripts/app.sh` goes | The same, on a Mac without the checkout's paths |
| 4 Windows | `.zip`; no console window, icon, version | The same, on a hidden desktop |
| 5 The app's folder | `assets()` is there; the city as a package | Started elsewhere, it has its people |
| 6 Opened files | macOS' event; one player, not two | A song opened while it runs plays in the same window |

## Decided

- The `id` begins with `io.github.velt_lang` for now. The owner is asked before anything is published, as for signing and for the icons,
  which are plain ones until then.
- The graphics library is built from its source with the program (`docs/wgpu-native.md`), by its makers' lock file. A package is refused when
  that source has another version than the list of licences was made for.
- The oldest Linux: Debian 12 and Ubuntu 22.04. So nothing may ask for more than glibc 2.35, and the script refuses what does. Ubuntu 22.04
  itself is still to be tried.

## Open questions

1. Signing: pay for either, and when?
2. The AppImage's start program holds libfuse, whose licence (LGPL) asks that its source can be had. Is a link to it enough for us?
