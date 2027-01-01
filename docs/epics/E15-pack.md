# E15 · Pack an app from its own folder

A plan for `velt pack`. An app can use Velvet as a package and have none
of this repository's scripts. The result should run on a machine that
has neither Velt nor Velvet installed. Running a command from a package
needs a coming Velt.

## At the keyboard

Here is the proposed output for Hello on Windows. The last line names
what to give someone. There is no upload, install or launch.

```text
$ velt pack
Windows x64 / store    Hello 0.1.0    io.github.velt_lang.Hello
Building Hello for release
Packing program, libraries, icon, assets and licences
Checking the contents of the zip
Made target/windows/store/Hello-0.1.0-windows-x64.zip
```

With a staging variant and no supplied key, Field Notes gives this
once the Android target is available.

```text
$ velt pack android --variant staging
Android arm64 / staging    Field Notes (Preview) 1.0.0    org.example.notes.staging
Made a local Android test key in your app data. Never used for store.
Building Field Notes (Preview) for release
Packing host, libraries, manifest, icon, assets and licences
Checking alignment
Signing and verifying the APK
Made target/android/staging/notes-1.0.0-android-arm64.apk
```

```text
$ velt pack --help
Make a release package in target/<system>/<variant>/.
Usage  velt pack [system] [--variant name] [--plan] [signing options]
       velt tool velvet pack [system] [--variant name] [--plan] [signing options]
System  windows, mac, linux, android, ios or web. Default is this computer.
Variant  store unless named.
Android  --keystore file --alias name [--passwords-stdin]
Mac      --identity name
iOS      --identity name --profile file
--plan prints the packing plan without building, signing or writing files.
```

```text
$ velt pack android --variant staging --plan
Android arm64 / staging    Field Notes (Preview) 1.0.0    org.example.notes.staging
title    Field Notes (Preview)      app.title + staging.nameSuffix
id       org.example.notes.staging  app.id + staging.idSuffix
icon     assets/icon.png + TEST     app.icon + staging.iconBadge
camera   optional                   notes -> notebook -> camera
         Take a picture to put on the open page.
signing  local test key on pack only, unchecked
output   target/android/staging/notes-1.0.0-android-arm64.apk
```

The example shortens the list. Print **all** fields, origins, removals,
permissions, unsupported entries, licence sources and output names.
`--plan` may describe another system even without its SDK. It writes
nothing and never reads a signing key. An incomplete plan prints what
is known and exits with an error. Help needs no app inspection.

| Where it stops | Example message |
|---|---|
| Reading arguments | `Unknown system andriod. Try android. See velt pack --help.` |
| An extra argument or a bad flag | `Give one system and at most one --variant name. See velt pack --help.` or `Unknown option --fast. See velt pack --help.` |
| Choosing a copy | `Unknown variant stage. Choose dev, staging or store.` |
| Reading the app | `app.config.velt and app.txt both present. Keep one.` or `No app settings here. Run from the app's folder.` |
| Resolving a request | `camera needs permissions.camera. Give the app's reason or set it to false to omit optional capture.` |
| A target still to come | `Packing for ios is not available yet. No package made.` |
| A build or helper fails | `Android staging stopped at d8 (exit 1). No package made.` |
| Checking a library | `Hello needs velt_c_text.dll beside it. Rebuild the app and its libraries together.` |
| Publishing the result locally | `Cannot replace the zip. Close it and try again. The previous zip is unchanged.` |

Use exit 2 for usage, 1 for a refused plan or failed step, 0 for success.
Name the field and source line for bad data. Never print keys, passwords,
signing arguments or the environment. Report the failed stage even when
its output has to be withheld.

## Choosing a signer

These are paths and selectors only. The shell variables in the example
stand for paths outside the project and names chosen by the publisher.
The app's files contain none of them.

```sh
velt pack android --keystore "$STORE_FILE" --alias "$KEY_ALIAS"
velt pack mac --identity "$SIGNER"
velt pack ios --identity "$SIGNER" --profile "$PROFILE_FILE"
```

- Android takes the keystore and alias together. Prompt with echo off for
  the store password and the key password. For automation,
  `--passwords-stdin` takes those two lines in order from a private pipe.
  Supply the same line twice if both passwords are the same. Missing
  input fails. Only the signing step can read that pipe. Feed the two
  lines to [apksigner on standard input](https://developer.android.com/tools/apksigner).
  Never accept passwords as arguments, write them to disk or pass them
  through the build environment.
- Select an [Apple signing identity](https://developer.apple.com/library/archive/technotes/tn2206/_index.html)
  in the keychain. The key stays there. The system handles any unlock.
  Without a selector the Mac makes a local ad hoc signature. An iOS
  device also needs the profile file matching the final id and rights.
  Fail on an absent or ambiguous identity, a mismatched profile or a
  rejected password. Never substitute another signer.
- Reject signing options for the wrong system. Treat half a pair or
  `--passwords-stdin` without an external Android key as an incomplete
  selection. Never create a key to complete it.

`--plan` checks only which options are present. It never prompts, reads
standard input, opens a file for signing, queries the keychain or starts
a signer. With both Android options it prints `signing  external key,
unchecked`. With neither on a store build it still prints the rest, then
`signing  incomplete, give --keystore and --alias` and exits 1. Likewise
name missing Apple options. A complete plan cannot prove the key works.

## One copy of the command

Both `velt pack` and the explicit `velt tool velvet pack` run the same
entry. Put it at `packages/native/src/tools/pack.velt` in `velvet/native`,
already a direct dependency of Hello, Hearth and the valley. Keep its
parts and data under `src/tools/pack/` too. Only `src/` travels in the
published package. A normal app never imports the command.

Velt starts the chosen entry in the project root. It passes the arguments
untouched and gives the tool the path of the running Velt, its own package
folder and the resolved packages in `VELT_TOOL_INFO`. Use that Velt even
if another is on the search path. Refuse missing or incomplete information
with `Run this command through velt pack.` Only an explicit invocation
runs it. An install never does.

| Part | Job |
|---|---|
| `pack.velt` | Read the arguments once. Call `plan.velt` and stop after printing for `--plan`. |
| `plan.velt` | Apply E15's app settings rules. Take the resolved version, including a workspace version. Inspect files and package needs as data. Resolve the host to a target descriptor at the boundary. |
| `build.velt` | Ask the same Velt for a release build with the chosen variant. Use the current project's files, including edits. Pass each argument separately, with no shell. |
| `assets.velt`, `icons.velt` | Copy the visible tree under `assets/`, including nested files. Reject links out of it and duplicate output names. Decode the square PNG once, apply the badge, make the sizes requested by the writer. |
| `licences.velt` | Assemble the notices for what ships, including indirect dependencies. Match the graphics library version and its changes to its published notice. Include Velvet, Velt, sound's decoder when used, Wayland notices on Linux and the AppImage runtime if shipped. |
| `check.velt` | Inspect the binary and every library, then read the finished package back against the plan. |
| `windows.velt`, `mac.velt`, `linux.velt`, `android.velt`, `ios.velt`, `web.velt` | Each writer owns the target layout, external programs and target checks. Each returns a file list and one result. |

### Where a build writes

Let `out` mean `target/<system>/<variant>/`. Accept one known system and
a single-component variant. Refuse a link that leads out, even in a
parent folder. Give this invocation a fresh folder `work` inside `out`.
Use all three settings together, only for the child processes.

| What | Where |
|---|---|
| Release program and intermediate files | `velt build --release -o <work>/app` with the target's executable suffix. Intermediate files can sit right beside the program. |
| Build cache | `VELT_BUILD_CACHE=<out>/cache`. Keep it for the next packing of this target and variant. |
| Temporary files | `TMPDIR=<work>/tmp`, or both `TEMP` and `TMP` there on Windows. Create it before starting the build. |

Velt's install record `target/velt/install-<system>.json`, lock file
`velt.lock.json` and shared `~/.velt` remain outside that tree. The local
Android test key described below also lives separately. None is an input
to the archive's file list.

**Pack only named files.** Resolve resources to individual entries.
After linking, complete the plan with the actual required libraries and
the writer's generated entries. Pass that exact list to the archiver.
Where a writer needs a tree, assemble a fresh one from those entries and
check it against the list. Never archive the build folder. Verify before
replacing a finished archive. Neither an old binary nor a cache entry can
stand in for a missing result. Do not copy the project to a fixed folder
or run `git archive`.

Package-relative source names need a coming Velt. Always use `--release`,
never `-g`. A program that explicitly asks for `import.meta.url`,
`import.meta.filename` or `import.meta.dirname` can still embed a full
path. Keep the byte check even on release builds. On a match, name the
offending entry and say `A build path remains. Check import.meta.url,
filename and dirname. Use packaged assets for app files.` Do not print
the path or rewrite arbitrary bytes in a linked program.

The user needs the normal build prerequisites of the app. A source build
of the graphics library still needs Cargo. If absent, say
`Building the graphics library needs Cargo. Install Rust or use a package
with the library included.` The package publisher makes
the licence inventory once. A user's pack never runs the inventory
generator, fetches licence text or needs Bash, Perl, Python, PowerShell,
Docker or this repository.

## One small writer per system

Build a desktop app on its own system and architecture first. For example,
on Linux an attempt to pack for Windows says `Pack windows on Windows.
Use velt pack windows --plan to inspect the plan here.` Check all required
programs before compiling. Name the missing one, even if another tool in
the same kit is present.

### Windows

Keep the zip from `win.sh`. In Velt read the [PE headers](https://learn.microsoft.com/en-us/windows/win32/debug/pe-format)
as `pe.pl` does. Set the window subsystem for a window app. Add icon
resources at 16, 20, 24, 32, 40, 48, 64 and 256 pixels and the product
and version strings. Check them again after writing. Walk the imports of
the executable and each `velt_c_*.dll` once. Bring only required libraries,
reject unsupported runtimes and check the whole closure beside the exe.
Use the system's `tar.exe` to make and list the zip. No Git Bash or icon
script. A missing archiver says `Windows needs tar.exe. Restore the
Windows archive utility and try again.`

### Linux

Keep `bin/`, `share/`, the desktop entry, category, MIME types and icon
from `linux.sh`. Leave out M4A until the app can play it here. The tarball
runs unpacked. Leave desktop installation to a separate choice. No
generated installer needs to run at pack time. Read `objdump -T` and
`-p` for the glibc floor and required libraries. Keep the existing
x86-64 allow-list and glibc 2.35 ceiling. Ask GNU `tar` and `gzip` for
a sorted archive with neutral owner and group. There is no Docker step.

`Linux needs objdump from binutils to check the libraries.`
For an archive tool, `Linux needs GNU tar and gzip to make the archive.`
An optional AppImage comes later, with a pinned runtime and its notice.
`No mksquashfs. Kept the tarball and skipped AppImage.`

### Mac

Keep `mac.sh`'s application bundle, property list, icon set and disk
image. Use `otool` to check the minimum system and system library paths,
`strip` on the staged executable, `iconutil` on the shared icon sizes
and `plutil` to check the plist. Start from the current arm64 floor of
macOS 11. No shell substitution, image resizing script or inherited
extended attributes. Use `codesign` for an ad hoc local signature or a
separately supplied identity. Verify before `hdiutil` makes the DMG.
Local signing does not make a notarised download. Leave notarisation
and uploads outside this command.

`Mac needs otool. Install the Apple command line tools.` Substitute the
missing tool's name. If the identity was requested but is unavailable,
stop instead of silently signing for local use.

### Android

As in the Android host's pack script, use the SDK and JDK directly.
Start on any of the three desktops with matching target libraries and
SDK tools, once E24 can supply them. Use JDK 17's `javac`, the SDK's
[DEX compiler](https://developer.android.com/tools/d8) and
[resource compiler](https://developer.android.com/tools/aapt2).
Use the Java entry points through `java` where the SDK launchers require
a shell. Verify those entry points for the selected Build Tools release.
Compile against the host's Android platform jar and keep its minimum
API 29. Read the host sources in the resolved platform package.
Optionally strip staged libraries with the NDK's `llvm-strip`.

Write the ZIP entries in Velt. Include `classes.dex` and uncompressed
libraries by ABI. Check both the libraries' load alignment and archive
offsets. [Align and verify](https://developer.android.com/tools/zipalign)
with `zipalign -P 16`, then [sign and verify](https://developer.android.com/tools/apksigner).
Nothing writes to the APK after signing. The signer takes an external
keystore and reads the password through a protected input.

Only for a variant other than `store`, if no key was supplied, use
`keytool` once to create a private test keystore in the user's own
application data outside the project. Keep its credentials in the
system's credential store. Reuse it for updates and say
`Using your local Android test key. Never used for store.`
Keep it out of archives and build logs. Fail if a supplied key cannot
be read. Never fall back to a test key on that error. For `store`
require a supplied key and reject the local test identity even if
explicitly selected. `--plan` neither creates nor opens a keystore.

An APK to try and a store bundle
are different deliverables. The latter comes later.

- `Android needs javac and java. Install JDK 17 or later.`
- `Android needs android.jar. Install SDK Platform 36 for this host.`
- `Android needs d8. Install the matching Android SDK Build Tools.`
  Name the missing program for AAPT2, zipalign or apksigner too.
- `Creating a local Android test key needs keytool from the JDK.`
- `Android store needs your signing key. Supply one outside the project.`

### iPhone, iPad and web

Apple's mobile SDK runs on a Mac. Keep the simulator build separate from
the device bundle. Use `xcrun` for the selected SDK and asset catalogue,
`plutil` for the manifest and `codesign` for the device with its supplied
profile. `iOS needs Xcode on a Mac. Select an installation with the iOS
SDK.` Without a profile say `A device build needs a matching provisioning
profile.` These steps depend on [E24](E24-phones.md).

Any supported desktop can make the static site in [E33](E33-web.md).
For a Velvet window on the web use `velt build --release --host velvet/wasm`.
Bring the page, modules, Wasm, visible assets, sizes in `assets.json`
and notices into one folder. Do in Velt what the web folder script does.
There is no server or browser to start. `Web needs velvet/wasm. Check the
app's resolved packages and install its dependencies.` Server deployment
is a separate concern.

## Proof before delivery

**Every pack.** Check the staged files, then check the extracted contents
against that same list. Search every entry and its name for the project,
package cache, build and home folders, including Windows spellings, case
and UTF-16LE as well as UTF-8. An unreadable file fails. Report the file
and the kind of path found, without repeating the private path. Verify
the icon, identity, variant, manifests, required notices and versions,
file sizes and executable bits. Refuse an unexpected entry. A missing
notice says `The graphics library and its licence list differ. Install
matching packages.` An unsigned staging folder must not pass for an
installable signed result.

**Before a release.** Carry over the negative cases of
`scripts/package-test.sh`. Feed the readers a newer glibc, an unexpected
library, a home path in each encoding and stale licence text. Include
a nested asset and a hidden file. Remove each check in turn. Its own case
must go red. Keep these tests runnable without installing foreign SDKs.

**Away from the build.** Take only the archive to a clean system without
the compiler, source or developer settings. Unpack and start from a
different working folder. On Linux launch through the desktop entry too.
On Windows check for a first picture, the absence of a console, both icon
extremes and version. On a Mac mount the image and copy out the app.
A window alone proves no picture. Check its contents separately. Repeat
with one required file missing at a time and see a refusal or a failed
content check. The existing Windows test on a development machine alone
cannot prove this. For phones install on a test device, for web load the
site from a clean origin. These are release tests outside `velt pack`.

## Small steps

1. **One unsigned local app.** Begin in an empty folder outside the
   checkout. Install Hello's dependencies by version, including the
   command from the published package. No local package map or scripts.
   Try help, inspection and packaging on the current desktop, Linux
   first. Use a release program, one nested asset, an icon and licences.
   Run both command spellings. Inspect an ordinary build without the
   command and check that neither the packer nor its private data is
   linked or shipped. Pack again with the same cache and a stray file
   beside the executable. The stray file must stay behind. Add a path
   from `import.meta.filename` to the program and require a refusal.
   Run the unpacked folder elsewhere. Break the asset copy and check that
   the test fails. Prove the output boundary and absence of machine paths
   here. No signing.
2. If `app.config.velt` is still open, step 1 reads E15's `app.txt` at
   the **project root** for title, id, category, icon and file types,
   plus the ordinary package metadata. Default to `icon.png` and accept
   only `store`. On agreement replace this reader with the shared resolver
   from the app settings plan. Check staging and an indirect permission.
   Never fall back to old data after an error in the new file.
3. Finish the Linux archive and its refusal tests, then the Windows zip,
   then the Mac bundle and disk image. One writer and its clean launch
   test at a time. Compare Hello and Hearth with [E15](E15-packaging.md)
   before retiring any script.
4. Add the web folder, then the Android APK and Apple mobile bundle with
   their hosts. Check that two staging runs use the same test identity,
   an inspection creates none and store refuses it. Give the plan an
   unreadable path and a pipe that must remain unread. It should report
   an unchecked choice. Packing must then refuse the path. Check every
   failure with dummy inputs and look for them in output and logs.
   A store submission is never a side effect of packing.

## How others do it

- [.NET local tools](https://learn.microsoft.com/en-us/dotnet/core/tools/dotnet-tool-run)
  find a command in the project's scope. Here Velt owns lookup and the
  project supplies a direct dependency. No second installer.
- [Electron Forge](https://www.electronforge.io/cli) separates a runnable
  folder, making an archive and publishing. That gives us a small first
  step and a clear point to stop before publishing.
- [Flutter on Android](https://docs.flutter.dev/deployment/android)
  distinguishes an APK to install from an app bundle for distribution.
  Start with the one a person can try. Give the other its own tests.
