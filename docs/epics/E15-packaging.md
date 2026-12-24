# E15: Packaging

**Folders:** `scripts/package.sh`, `scripts/package/`, `apps/*/app.txt`. **Goal:** somebody who has neither Velt nor this
repository gets one file, and starts the app by a double click. **Done when:** `hello` and Hearth do so on a clean macOS, Windows
and Linux, and a test on each system fails when a file is left out. Nothing is uploaded by any of this.

## One command

`scripts/package.sh <app>`, run on the system it is for, writes to `target/package/`. The steps are the same everywhere; what
differs lies in `scripts/package/{mac,win,linux}.sh`. Velt builds and links, and has nothing for icons, folders or archives.

1. Copy the files of the current commit to a fixed folder outside anybody's home, and build there: `velt build --release` by LLVM.
2. Lay out the folder: program, graphics library, the app's own files, icon, licences.
3. Refuse it if the program names a folder of the machine, or needs a library or a glibc that isn't on the list below.
4. Start it from another folder and wait for its first picture, then make the archive.

| | Made | What is special |
|---|---|---|
| Linux | `Hearth-0.1.0-linux-x86_64.tar.gz`; then an AppImage of the same folder | `bin/hearth`, `lib/libwgpu_native.so`, `share/` with the `.desktop` file, icon, licences. A `.desktop` file must name the program by its whole path or have it on `PATH`, so `install.sh` in it puts both into `~/.local` (and takes them out again). The AppImage needs no installing |
| macOS | `Hearth-0.1.0-macos-arm64.dmg` with `Hearth.app` and a link to Applications | `scripts/app.sh` does most of it today. New: version, file types and licences come from the app; `hdiutil` makes the `.dmg` |
| Windows | `Hearth-0.1.0-windows-x64.zip`, a folder with `Hearth.exe` and `wgpu_native.dll` | Velt links every program as a console program, so a double click would open a black window too: the script changes that field in the finished file. Icon and version are added to it as resources. An installer comes later |

## What an app says about itself

Name, version and description are in `package.velt`. Velt refuses keys there that it doesn't know, so the rest is in
`apps/<app>/app.txt`, lines that a shell script reads on all three systems without further tools:

```
title: Hearth
id: io.github.velt_lang.Hearth
icon: icon.png
category: music
opens: wav flac mp3 m4a
files:
```

- `icon`: a square PNG of 1024 pixels; the script makes each system's sizes. Neither app has one yet.
- `category`, `opens`: words of our own; one table in `scripts/package/` turns them into each system's names.
- `files`: folders that go along, such as the city's `people`. `hello` and Hearth have none.

## How it finds its files

| What | Today | To do |
|---|---|---|
| Graphics library | `VELVET_WGPU_LIB`, which `scripts/env.sh` points at the checkout; without it beside the program, in `../lib` (Linux) or `../Frameworks` (macOS) | Nothing |
| Shaders | In the program | Nothing |
| The city's people (`apps/neon/src/files.velt`) | `apps/neon/people` or `people`, seen from where it was *started* | A call in `platform`, `filesFolder()`: `../share/<app>`, `Resources`, or beside the `.exe`. Changes a C header, so it goes to the integrator |
| glTF files with pictures beside them | By the path given | Follows from that call |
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
| Hearth, linked by Velt's own linker | opens, but stays black; why is not known yet | runs | runs |

- **Velt's own linker is a must for shipping:** the program then needs glibc 2.30 and the graphics library 2.28. Our pinned
  toolchain is built without it (`--no-bundled-linker`); a copy with it takes seconds more, given an `lld`.
- **Asked for:** a Vulkan driver and `libvulkan1`; FreeType, HarfBuzz, fontconfig and one font; libxkbcommon; libwayland-client
  and -cursor, or libX11 with Xcursor, Xi, Xrandr and Xfixes. Every desktop has them, so we don't bring them along.
- **Better with:** ICU (else word and line ends are guessed), libhyphen, D-Bus, PipeWire or ALSA, fonts for other scripts.
- **To mend first:** a window on X11 doesn't say which app it belongs to (`WM_CLASS`), so the desktop shows it without our icon. On
  Wayland it does, by the program's name, and the `.desktop` file has to be called the same. And whoever lacks a library sees
  nothing: the message goes to a terminal that isn't there.

## Size

| MB | Program | Graphics library | Unpacked | `.tar.gz` | `.tar.xz` |
|---|---|---|---|---|---|
| `hello` | 21.5 | 9.3 (7.7 stripped) | 30.8 | 11.9 | 7.4 |
| Hearth | 24.0 | 9.3 | 33.4 | 13.0 | 8.0 |

The program is stripped already. Of `hello`'s 17 MB of code 42 % is `core`, 21 % Velt's std, 12 % `scene`, 4 % `text`: an app of
one button has the menus, fields, toasts and lists of all. That is work for E7 and for Velt, not for this epic; here it is only
measured, for each package made. A release build of `hello` with nothing cached takes about 4 minutes on 4 cores.

## Licences that go along

In one file, `LICENCES.txt`, put together by the script from texts kept in `scripts/package/licences/`, and in the app's own "About" later.

- Velvet: MIT or Apache 2.0. Velt's runtime and std: the same, with its `NOTICE` (parts from fdlibm, Arm, TypeScript) and mimalloc (MIT).
- wgpu-native: MIT or Apache 2.0. Its archive has no licence text in it, and it is made of 67 Rust packages: MIT, Apache 2.0, Zlib,
  BSD, ISC and Unicode, whose notices must be kept. The list is made once for each version we pin.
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
| 5 The app's folder | `filesFolder()`, then the city as a package | Started elsewhere, it has its people |
| 6 Opened files | macOS' event; one player, not two | A song opened while it runs plays in the same window |

## Open questions

1. The `id`: `io.github.velt_lang.…`, or a domain of our own? It can't be changed later without losing what a system remembers.
2. The graphics library on Linux and Windows: the published one, or our own build (its script is under way)? The list of licences
   is made for one of them.
3. May the toolchain `velvet` get Velt's own linker on every machine, or do packages use a second one beside it?
4. What is the oldest Linux we promise? Proposed: Debian 12 and Ubuntu 22.04.
5. Who draws the icons? Proposed: Hearth's from a picture of itself, `hello` a plain letter.
6. Signing: pay for either, and when?
