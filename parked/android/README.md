# Android: a host of our own (step 0 of docs/epics/E24-phones.md)

Not part of the product. An activity, a view and some C that put what `packages/gpu/native` draws on an Android screen, without Gradle,
AndroidX or Kotlin; and how it becomes an `.apk`. Lowest: Android 10, 64-bit, Vulkan. It is written so that `host/` can move to
`packages/platform/native/android` as it is, and `gpu/vulkan.c` to `packages/gpu/native/android`.

| | |
|---|---|
| `library.sh <NDK> <folder>` | wgpu-native for arm64 and x86_64, from the crate in the gpu package: the same version and patch as elsewhere |
| `host/java/velvet/host` | the activity, the view, edges and keyboard, fingers, keys, a first `InputConnection`, "back" |
| `host/host.c` | from Java to `packages/platform/native/host.h`, by one table (`RegisterNatives`) |
| `host/system.c`, `Asks.java` | the system's part of `native/common`: the clock, the folder for settings, the user's wishes, links that go out, the clipboard |
| `gpu/vulkan.c` | `os.h` of the gpu package for Android |
| `picture/` | a small app in C in the place where Velt's library comes (`native/phone/velt.h`), over `vui.h` and `gpu.h`: a triangle that turns and a finger takes along |
| `pack.sh <SDK> <manifest> <libraries> <file.apk>` | the packing |
| `tries/host.sh` | what the app hears when an emulator is turned, left, entered, typed into: some 35 steps |
| `tries/keyboard` | a keyboard for the screen that a script types with, as test systems have none |
| `tries/fonts.c`, `sound.c` | what the system says of its fonts and its sound |
| `NOTES.md` | what in the gpu package is only for a desktop; text, sound and TalkBack; what `velt` needs to pack by itself |

```
./library.sh $SDK/ndk/29.0.14206865 $OUT/lib
./picture/library.sh $SDK/ndk/29.0.14206865 $OUT/lib $OUT/libs
./pack.sh $SDK picture/AndroidManifest.xml $OUT/libs $OUT/picture.apk
adb install -r $OUT/picture.apk
adb shell am start -n velvet.picture/velvet.host.VelvetActivity
adb logcat -s velvet
```

Seen on a phone (a Mali-G715, Android 17): 120 pictures a second without a fault, turning, the keyboard, "back", away and back again. An emulator that runs
without the computer's help (no KVM) ends with the first device on Vulkan; `NO_CARD=1` makes the picture without a card there, and all but the pixels is tried.

It takes a JDK (17 or later), rustup, zip, and of Google's tools, whose licence has to be accepted: `platforms;android-36`,
`build-tools;36.1.0`, `platform-tools`, `ndk;29.0.14206865`; to try it `emulator` and a system image.

## How the host is made

- **The app outlives its activity.** `Host` is the process's: the library is loaded and `vui_host_begin` called once. The manifest lists every
  change that would make the activity anew (turning, size, language, font, dark colours), so it stays; and should the system end it
  all the same, the next one goes on with the running app.
- **No loop of ours.** Each call gives back when the next turn is due and what is wanted, in one number (`Native`): a turn becomes a
  message to the first thread, a picture a call of the `Choreographer`, asked for one at a time. Who wants none gets none.
- **`wake` from any thread** writes to an eventfd that the first thread's looper listens to. So no thread of the app's needs to be known to Java.
- **The surface** goes with its size and edges in one call, so turning is one layout. What the system must have at once
  (`surfaceRedrawNeeded`) is drawn outside the `Choreographer`.
- **The keyboard's height** is told with its end and its length as it begins to move (Android 11 and later), or afterwards (Android 10).
- **"Back"** is registered only while the app wants it: with a preview from Android 14 on, without one on 13; before that `onBackPressed`.
- **Java and not Kotlin**: the host is some 850 lines over the system's own classes, and Kotlin would bring a compiler and a library for nothing
  that is used here.
