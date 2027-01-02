# Android: the host, and how an app is packed

An app on Android is a library that the system's own view calls. What stands between the two is ours, without Gradle, AndroidX or Kotlin. Lowest: Android 10, 64-bit,
Vulkan. An app of Velt's needs a coming Velt, which makes the library; until then an app in C stands in its place.

| | |
|---|---|
| `packages/platform/native/android/java` | the activity, the view, edges and keyboard, fingers, keys, a first `InputConnection`, "back" |
| `packages/platform/native/android/host.c` | from Java to `native/host.h`, by one table (`RegisterNatives`) |
| `packages/platform/native/android/heard.c`, `java/…/Heard.java` | TalkBack: the app's nodes as the view's own, from `native/phone/reader.c` |
| `packages/platform/native/android/system.c` | the system's part of `native/common`: the clock, the folder for settings, the user's wishes, links that go out, the clipboard |
| `packages/gpu/native/android/vulkan.c` | `os.h` of the gpu package |
| `scripts/android/graphics.sh` | the graphics library for arm64 and x86_64, from the crate in the gpu package |
| `scripts/android/app.sh`, `stage.sh`, `tree.py` | one of our apps as an `.apk`, by a coming Velt: from a copy of the repository made ready for it, with `hosting.velt`, the turns of an app on a phone |
| `scripts/android/library.sh` | our C and the app behind it as one library |
| `scripts/android/classes.sh` | the host's Java as `classes.dex`; beside the Java, with the sums of what it is made of, it is in Git |
| `scripts/android/pack.sh` | the `.apk`, by the SDK's own tools |
| `packages/platform/tests/android` | the app in C, `host.sh`, which turns, leaves, enters and types into an emulator, and a keyboard for it |

```
scripts/android/graphics.sh $SDK/ndk/29.0.14206865 $OUT/graphics
scripts/android/library.sh $SDK/ndk/29.0.14206865 $OUT/graphics $OUT/libs
scripts/android/pack.sh $SDK packages/platform/tests/android/AndroidManifest.xml $OUT/libs $OUT/picture.apk
adb install -r $OUT/picture.apk
adb shell am start -n velvet.picture/velvet.host.VelvetActivity
adb logcat -s velvet
```

The host's own lines and a fault's message have the tag `velvet`. What an app of Velt's prints (`console.error`, `console.log`)
has the package's name for its tag: `adb logcat -s velvet velvet.hello` shows both.

It takes a JDK (17 or later), rustup, zip, and of Google's tools, whose licence has to be accepted: `platforms;android-36`,
`build-tools;36.1.0`, `platform-tools`, `ndk;29.0.14206865`; to try it a phone, or `emulator` and a system image.

**Tests.** No check runs them, as none has these tools: who changes something of the table runs `host.sh` on an emulator. Its
steps are written for a phone of 393 points' width at 2.75 pixels a point (1080 pixels), upright at first. First
`tests/android/keyboard/pack.sh`, install that too, and choose it (`ime enable` and `ime set`). Without the computer's help (no KVM) an emulator starts with
`ANDROID_I_WANT_MY_TCG=yes` and `-accel off` in some five minutes, and ends with the first device on Vulkan: `NO_CARD=1` for `library.sh` makes the app without a
card there, and all but the pixels is tried.
`tests/android/reader/reader.sh` is a screen reader for tries: with `apps/hello` in the emulator it presses and focuses the nodes themselves, as TalkBack
does for its user, and no finger is in it. With the picture of `host.sh` installed it also goes to what is scrolled out of sight, which the app must then show.

`tests/android/sound.sh` is for `apps/player`; the keyboard for tries has an app beside it that takes the sound from it as a call or another app does.

Seen on a phone (a Mali-G715, Android 17): 120 pictures a second without a fault, turning, the keyboard, "back", away and back again.

## How it is made

- **The app outlives its activity.** `Host` is the process's: the library is loaded and `vui_host_begin` called once. The manifest lists every
  change that would make the activity anew (turning, size, language, font, dark colours), so it stays; and should the system end it
  all the same, the next one goes on with the running app.
- **What was packed** stands in the manifest beside the activity: `velvet.variant`, which copy this is, and `velvet.allows`, what the app said yes to
  (`appAllows`). The host tells both before the program begins.
- **No loop of ours.** Each call gives back when the next turn is due and what is wanted, in one number (`Native`): a turn becomes a
  message to the first thread, a picture a call of the `Choreographer`, asked for one at a time. Who wants none gets none.
- **`wake` from any thread** writes to an eventfd that the first thread's looper listens to. So no thread of the app's needs to be known to Java.
- **The surface** goes with its size and edges in one call, so turning is one layout. What the system must have at once
  (`surfaceRedrawNeeded`) is drawn outside the `Choreographer`.
- **The keyboard comes again by a tap.** Sent away by "back" it stays away until the person taps what they type into, also where that had the
  focus all the while (`vui_window_ask_keyboard`), or the app goes on to another field. One that was
  sent away as it began to come told no height, so nobody knows that it went: a tap asks the system anew each time (`VUI_WANTS_KEYBOARD_ANEW`).
- **The keyboard's height** is told with its end and its length as it begins to move (Android 11 and later), or afterwards (Android 10).
- **"Back"** is registered only while the app wants it: with a preview from Android 14 on, without one on 13; before that `onBackPressed`.
- **The sound rests** (`Sound.java`, `sound.c`) behind another app, while a call or another app has the sound (the system's audio
  focus), and after headphones were pulled out until a finger is on the app again or it comes to the front. The system is asked
  for the sound only while the app has an output, and gets it back when the last is closed. The words are `sound.h`'s, weak ones
  here: an app without sound links and runs. No permission is asked for.
- **An app's own files** (`assets()` of `velvet/files`) lie in the .apk under `assets/`, as they are, not packed smaller: `pack.sh` puts the
  app's folder `assets` there, in a checkout only what Git has of it (`assets.sh`). The .apk is a zip file, and each of them a part of that one file: so they are read as
  any piece of a file, by the same `read()`, on any thread, and a sound's reader gets the same part; nothing is copied out. The host
  tells `velvet/files` which file the package is (`vfiles_packed_in`, a weak word in `host.c`). What needs a file with a path of its own (a
  library that opens files by itself) is not supported: there is none. A bundle for a store packs what is under `assets/`
  smaller unless it is told not to (`uncompressedGlob` for `assets/**` in the bundle's configuration): who builds one says so there, or
  every read is refused with its line.
- **The finished `classes.dex` is in Git**, so that `velt pack android` needs no Java compiler and no `d8`. Whoever changes the Java runs
  `scripts/android/classes.sh <SDK>` and commits `classes.dex` and `classes.sums` with it; `velvet/platform`'s tests say when that was forgotten.
- **What a package brings** (`packageAssets()`) is read the same way, from `package-assets/<name>/` at the root of the .apk, where `velt pack android`
  puts it; `pack.sh` doesn't. No device has seen it yet.
- **Java and not Kotlin**: the host is some 850 lines over the system's own classes, and Kotlin would bring a compiler and a library for nothing
  that is used here.
