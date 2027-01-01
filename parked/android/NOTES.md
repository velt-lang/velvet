# Android: notes for the next steps

## What in packages/gpu/native is only for a desktop

The C compiles for Android as it is, and `gpu/vulkan.c` fills in `os.h`. To do, in this order:

| What | Why | Proposal |
|---|---|---|
| **The frame's format is always BGRA8** (`src/surface.velt`, `configure` and `acquire`) | Android's windows offer RGBA8; its own Vulkan loader (`swapchain.cpp`) names that one on Android 10 already, and BGRA8 not at all | a fact of the system, known before there is a window: `vgpu_os_window_format`, here in `gpu/vulkan.c`. `windowFormat()` is then the default of pipelines and renderers. On the desktops it stays BGRA8 |
| A surface goes and comes back as another | done: `vgpu_phone` in `os.h`, `native/phone/handle.c` | the picture here stands on it |
| Turning | the driver may want the picture turned already (`preTransform`), and says "suboptimal" when it isn't: the system then turns it, which costs it a pass | see what wgpu asks for, and measure on a real phone; not now |
| `clear`, a window that shows what is behind it | Android's Vulkan offers "inherit" only | refused in words, as today on other systems |
| Compiled pipelines aren't kept between two starts | a phone compiles slowly | wgpu has a pipeline cache on Vulkan; wgpu-native's C doesn't give it. Count first at step 6 |
| `vgpu_memory` is 0 | as on Linux | the process's own figures (`Debug.MemoryInfo`) say more there; for step 6 |
| `VELVET_WGPU_LIB`, `vgpu_open(path)` | an app may open only libraries of its own | leave: nobody sets it there |

## Each package with a part of its own for a system

Most of the Linux files ask for a desktop, though all but three compile. ("Compiles" is tried with the
NDK, lowest Android 10; "right" means that it would also work there.)

| Package | The Linux part on Android |
|---|---|
| `velvet/files` | `native/posix/file.c`: right as it is, for files in the app's own folder. **Its own**: `#assets`. What an app brings along isn't in a folder but in the .apk: `AAssetManager` reads it there by name, and gives a descriptor and a place for what is stored uncompressed |
| `velvet/gpu` | **its own** in place of `linux/vulkan.c`: `gpu/vulkan.c`, with `native/phone/handle.c` in place of `desktop.c`; links `android`, `mediandk` |
| `velvet/media` | `linux/decode.c`: right as it is ("the system has no decoder", ours is taken). Later its own by `AImageDecoder` |
| `velvet/sound` | `linux/file.c`, and the lower half of `linux/device.c` (thread, clock, bell): right. **Its own** in place of `pipewire.c` and `alsa.c`: AAudio. It links `aaudio`. So `device.c` is cut in two first |
| `velvet/text` | `shape.c`, `raster.c`, `colour.c`: right. `libs.c`: **its own** (FreeType and HarfBuzz in the app). `fonts.c`: half **its own**. `marks.c`: **its own** beginning (where ICU is, and no libhyphen). `desktop.c`: left out |
| `velvet/platform` | all of `native/common` and `native/phone`: right. Of `native/linux` only `file.c` (writing settings whole, in the app's folder). **Its own**, in `native/android`: the host; the clock (`vui_now`: CLOCK_MONOTONIC); the folder for settings (`getFilesDir`); a link that goes out (`ACTION_VIEW`); the clipboard (`ClipboardManager`); the wishes (less motion: `ANIMATOR_DURATION_SCALE` is 0; dark: the configuration; colour: `system_accent1_500` from Android 12); TalkBack. **Not there at first**: dialogs for files (say "cannot", later by the system's picker), gamepads (`/dev/input` is closed to apps: they come as key and motion events of the view), dropping files. **Never**: `bar`, `wayland*`, `x11*`, `portal`, `bus`, `atspi*` |

## The Linux folders, compiled for Android

Compiled with the NDK's own compiler, lowest Android 10, without a change: all of `text`, `sound` and `media`'s C with their Linux folders, and
`platform/native/common`. So the C library is no obstacle; which libraries the system has is.

### Text (step 4)

`system.h` stays as it is. Android has FreeType, HarfBuzz and ICU inside, but lets an app use none of the first two, and of ICU only a part from
Android 12 on (`libicu.so`).

| Linux file | On Android |
|---|---|
| `shape.c`, `raster.c`, `colour.c` | as they are. FreeType and HarfBuzz come along in the app, built from their source (licences FTL and MIT); `libs.h` then names them directly in place of `dlsym` |
| `fonts.c` | its half over FreeType and HarfBuzz stays (`set_axes`, `shaper_of`); its half over fontconfig is written anew with `ASystemFontIterator` (all files, weights, axes, languages) and `AFontMatcher` (the font for a text), both there since Android 10. Neither says a family's name: that is read by FreeType from the files once, with the 276 fonts of Android 11, and only when somebody asks for a family by its name |
| `marks.c` | with ICU: the 20 or so functions it takes are C and stay as they are. `libicu.so` from Android 12; for 10 and 11 the same rules by `java.text`/`android.icu` through the host, or an ICU of our own (its data alone is some MB). Hyphens: no library of the system's for C; none at first |
| `desktop.c` | not needed: the system's font is `sans-serif`; the user's size comes from the configuration (`fontScale`, not linear since Android 14) |

Tried with `tries/fonts.c`: the list takes 0.2 s in an emulator, so it is made once and aside; the choice for a text takes 0.05 to 0.9 ms, looks at the
language (the same Chinese character from the Japanese or the Chinese font of one file), says how many units of the text it holds for, and works only in an app:
a bare process without Java's fonts ends in it.

The alternative, drawing glyphs by Java's `Canvas` and measuring by `TextRunShaper` (Android 12), leaves out 10 and 11 and crosses to Java for each run. Not
taken. FreeType here and HarfBuzz there give the same pictures as on Linux, so its golden images can be compared.

### Sound (step 4)

AAudio, in the system since Android 8.1. `device.h` fits it one for one:

| `device.h` | AAudio |
|---|---|
| `vsnd_device_open`, `_start`, `_close` | a stream with a data callback, 2 channels of floats, 48,000 a second asked for; the system converts where the device has another rate |
| `vsnd_output_take` | the data callback, on a thread of the system's with real-time priority |
| `vsnd_device_gone` | the error callback (`AAUDIO_ERROR_DISCONNECTED`: headphones were pulled out) sets it, and rings `vsnd_output_look`; closing happens on another thread, never in the callback |
| `vsnd_device_latency` | `AAudioStream_getTimestamp` |
| thread, clock, bell | the lower half of `linux/device.c` as it is |

Tried with `tries/sound.c` on Android 11 in an emulator whose device has 44,100: a stream of 48,000 opens, its callback gets 960 frames at a time, and the time
stamp is there. How late it is can be said of a real phone only.

Of Linux stay thread, clock, bell and `file.c`; `pipewire.c` and `alsa.c` go. On "paused" the stream is stopped, or it holds the processor awake.

### Pictures (`media`)

`AImageDecoder` (C, since Android 11) decodes PNG, JPEG, WebP, GIF and HEIF. On Android 10 `decode.c` says "no decoder", as on Linux, and our own are
taken. To begin with that holds for all versions: nothing to write.

### TalkBack (step 8)

`heard.h` fits: TalkBack asks for nodes by number, which is what `heard_table.c` holds.

- `View.getAccessibilityNodeProvider` gives a class of the host's that answers `createAccessibilityNodeInfo(id)`, `performAction` and `findFocus`
  from a copy on C's side, without the program: as for text, the system can't wait.
- Android's ids are 32 bits, ours 64: a table between them, in the host. Roles are class names (`android.widget.Button`), and states fields of the node.
- `performAction` becomes VUI_HEARD_ASK with its VUI_ASK_...; a change `TYPE_WINDOW_CONTENT_CHANGED`, a few a second at most.
- "Somebody listens" (VUI_HEARD) is `AccessibilityManager`'s state and its listener.
- From `linux/atspi.c` nothing can be used but the order of things; `common/heard*.c` all of it.
- A finger over the screen is a hover event while TalkBack listens (`onHoverEvent`): which node lies there is asked of the table.

## What `velt` needs to pack by itself

`pack.sh` is the order; the tools are programs of the SDK (aapt2, zipalign) and of Java (javac, d8, apksigner).

1. **The app's library** for each processor: a shared one with `JNI_OnLoad` alone to be seen, `max-page-size` 16384, a `soname`; the names of the folders are Android's
   (`arm64-v8a`, `x86_64`).
2. **The host's classes**: compiled once when Velvet is made, so that who builds an app needs neither javac nor d8: a `classes.dex` of 25 KB in the package. It holds
   nothing of the app.
3. **The manifest**: from the package's name, version, name to show, its permissions and links; then Android's binary form of it, and `resources.arsc` for the
   icon. That is aapt2's work. Its two formats are small and described in the system's source; to begin with the tool is called.
4. **The .apk**: a zip with libraries stored uncompressed and each at a multiple of 16,384 bytes. Can be written directly, then zipalign isn't needed.
5. **The signature**, scheme v2 and v3: hashes over the whole file and one signature, RSA or ECDSA, in a block before the zip's directory. Without Java if Velt's
   `std` has SHA-256 and ECDSA. The key: made for tries on the machine and kept beside the app's other state, never in a repository; for a store the owner's.
6. **To run it**: `adb install`, `am start`, and the log back. `adb` speaks a simple protocol over a socket, but the tool is there with every SDK.
7. **For the store** (step 9) another form, an `.aab`, which Google's bundletool makes of the same parts.

So a first version needs of the machine: the NDK (or its sysroot, for linking), aapt2, apksigner with a Java runtime, adb.
