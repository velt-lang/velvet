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
Usage  velt pack [system] [--variant name] [--plan]
System  windows, mac, linux, android, ios or web. Default is this computer.
Variant  store unless named.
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

## One copy of the command

Propose `packages/native/tools/pack/` in `velvet/native`, already a direct
dependency of Hello, Hearth and the valley. Include the command entry
point and its data when publishing that package. No app imports a
packer. Nothing from these tools should reach its executable. Test that
the published package actually carries the files, with no checkout beside
it. A wrapper package alone must not silently run a dependency's command.

Velt starts the chosen entry in the project root and passes the arguments
untouched, the path of the running Velt, the command package's folder and
the resolved packages. Only an explicit invocation runs it. Use those
paths even if another Velt is on the search path.

| Part | Job |
|---|---|
| `pack.velt` | Read the arguments once. Call `plan.velt` and stop after printing for `--plan`. |
| `plan.velt` | Apply E15's app settings rules. Take the resolved version, including a workspace version. Inspect files and package needs as data. Resolve the host to a target descriptor at the boundary. |
| `build.velt` | Ask the same Velt for a release build with the chosen variant. Use the current project's files, including edits. Pass each argument separately, with no shell. |
| `assets.velt`, `icons.velt` | Copy the visible tree under `assets/`, including nested files. Reject links out of it and duplicate output names. Decode the square PNG once, apply the badge, make the sizes requested by the writer. |
| `licences.velt` | Assemble the notices for what ships, including indirect dependencies. Match the graphics library version and its changes to its published notice. Include Velvet, Velt, sound's decoder when used, Wayland notices on Linux and the AppImage runtime if shipped. |
| `check.velt` | Inspect the binary and every library, then read the finished package back against the plan. |
| `windows.velt`, `mac.velt`, `linux.velt`, `android.velt`, `ios.velt`, `web.velt` | Each writer owns the target layout, external programs and target checks. Each returns a file list and one result. |

All build output, including scratch files and child outputs, belongs under
`target/<system>/<variant>/`. Accept one known system and a declared
single-component variant. Refuse a link that leads out, even in a parent
folder. Stage in a new subfolder. Replace the finished archive only after
verification. A failed build never reuses a stale binary. Do not copy
the project to a fixed folder or run `git archive`. No global install,
source edits or shared scratch directory.

The build needs an output root for intermediates as well as the final
program, and a way to map source paths to neutral names. An output file
option alone does neither. Prove these two things first with Velt.
If either is missing, report the gap before shipping. Never rewrite
arbitrary bytes in a linked program to disguise a leaked path.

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
application data outside the project. This is the one persistent write
outside the output tree. Reuse it for updates and say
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
against that same list. Search programs and libraries for the project,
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
   an inspection creates none and store refuses it. Test each signing
   failure without printing its input.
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
