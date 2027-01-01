# E24: iPhone, iPad and Android

A plan for both. Built and seen so far is step 0 on iOS alone: our own `packages/gpu/native`, unchanged, fills the screen of a simulated
iPhone, and a finger moves what it draws. What is said of the systems is from their documentation; what is said of others is from
theirs (`How others do it`, below).

**Goal:** the same app, without a line that asks where it runs, on an iPhone, an iPad and an Android phone or tablet.
**Done when:** the gallery, the example app with the router and one 3D scene run on a real device of each, by touch, with the system's
text input and screen reader.

## Where it stands in the layers

**iOS and Android are platforms, not targets.** `velvet/native` is the target whose tags are elements of a window that we draw; a phone
gives it a window like any other system. So there is no new package for an app to name and no second set of tags:

| | |
|---|---|
| `velvet`, `velvet/router`, `velvet/rpc`, `velvet/session` | unchanged, as on every target |
| `velvet/native`, `velvet/kit`, `velvet/scene3d` | unchanged names; they learn about edges, fingers and a keyboard on the screen |
| `velvet/platform` | `native/ios` and `native/android` beside `mac`, `win`, `linux`; its header changes for all systems at once |
| `velvet/gpu`, `/text`, `/sound`, `/media` | on iOS mostly the Mac's folders, on Android mostly Linux's |

A target whose tags are the system's *own* controls (UIKit, Jetpack) would be a second one, beside `native` and `web`. The core allows it;
nobody has asked for it, and it isn't planned here.

## How others do it

[Rune](https://github.com/anomalyco/rune) is the nearest to us: it draws everything itself, by the same graphics library, on the desktops,
phones and the web. From its [iOS](https://github.com/anomalyco/rune/blob/dev/IOS.md),
[Android](https://github.com/anomalyco/rune/blob/dev/ANDROID.md), [architecture](https://github.com/anomalyco/rune/blob/dev/ARCHITECTURE.md)
and [plan](https://github.com/anomalyco/rune/blob/dev/PLAN.md) pages, not from its source:

| What they do | We |
|---|---|
| **The life of the app is one pure state machine** for each system (surface there or gone, turned, in front or behind, keyboard, touch broken off): an event in, what is to be done out. Its tests run on every computer, without a phone | **take it**, one for both systems |
| **The system's view calls us, we own no loop.** The same view is a whole app or a part of somebody's SwiftUI, UIKit or Android app | **take it**: on Android from the start, on iOS once an app can be a library (below) |
| **Android without Gradle and AndroidX:** a small host of their own (an activity, a `SurfaceView`, the `Choreographer`), packed with the SDK's own tools (`aapt2`, `d8`, `zipalign`, `apksigner`) | **take it**, in place of GameActivity as this plan had it: see below |
| **Covered edges and the keyboard are two numbers.** Edges belong to the glass, the keyboard comes and goes; a page's bottom is the larger of both | **take it** |
| The running app outlives its activity: turning the phone or another language doesn't start it anew | **take it** |
| "Back" is the Escape key, and the app is asked at once whether it took it | **otherwise**: see below |
| Text input on iOS answers from a copy of the text that is always up to date, as the system asks and can't wait; on Android the paragraph around the caret | **take it** |
| Photos and files by the system's own pickers, which need no permission | **take it**, later |
| Folds and hinges can be played on a desktop | **take it further**: a whole phone in a window, step 1 |
| A phone as the screen of an app that runs on the computer, so that changes come in while it runs. In their plan, not built | **take the idea**, step 7: it is what `velt dev` needs |
| Two renderers and a choice among them on Apple's systems | no: one, `velvet/gpu` |

Also looked at: **GameActivity**, which [Google advises](https://developer.android.com/games/agdk/game-activity) for games in place of
NativeActivity. It draws into a `SurfaceView` too and brings text input, but as a library of Jetpack: with it an app of ours has Gradle and its
packages in its build. What we need of it is an activity, a view and an `InputConnection`.

**"Back" on Android.** For an app made for Android 16, [the system doesn't call `onBackPressed` any more](https://developer.android.com/about/versions/16/behavior-changes-16):
it shows where "back" leads while the finger still moves, so it has to know *before* whether the app wants it. Asking at the press is too
late. In Velvet whoever could go back says so as soon as it can: an open dialog, a menu, the router's history. That is one value of the window,
`takesBack`, and the topmost one gets the event.

**Hot reload on an iPhone.** iOS allows no code made while the program runs, and
[Flutter's trouble with iOS 26](https://github.com/flutter/flutter/issues/175490) shows that ways round it break. We don't look for one.

## What Velt has to bring

Neither target is there today. Velt's judgement of 1 January 2027, by reading, nothing tried; all of it after 0.7.0:

| What | iOS | Android |
|---|---|---|
| The target: its name, the lowest version, simulator apart from device, linking | middle; the device after the simulator small | middle to large (another C library, data of a thread) |
| `std` there: files in the app's own folder, no other processes, certificates from the system, `console` to the system's log | with the target | with the target |
| **A library with C entry points** that starts, gives the thread back and is called again | large; only for a view in somebody else's app | the same piece; **nothing starts without it** |
| `velt test` there: the test program as a bundle with its files, started by the system's tools, what it writes read back | middle | middle |

**So iOS comes first, as an ordinary program.** Its `main` calls `UIApplicationMain` in `vui_run`, where the Mac hands its thread to the system's
loop too. That call never returns: what an app does after `await run(…)`, and each `using` and `finally` around it, never happens. What must be done at the
end hangs on "paused", and our own apps are looked through for it. `platform` is written from the start so that the view calls us and owns nothing of the
app: when the library is there, the same view stands in somebody else's app, and Android's host calls the same few functions.

**What the system's view calls**, the same few on both systems, each on the first thread, and each gives it back: begin and end; a surface is there, has
another size, is gone; draw a picture; a finger, a key, a text; in front, behind, short of memory; a link. After each of them Velt's tasks that are
ready get their turn, and the view is told when the next one is due. No call starts a loop or waits in one. On iOS as an ordinary program these calls are
made inside `vui_run`; in a library they are its C entry points. This list becomes a header in step 1, where the phone in a window is its first caller.

Native libraries must be laid out for memory pages of 16 KB, [or Google Play takes no updates from 1 February 2027](https://developer.android.com/guide/practices/page-sizes):
a small thing in Velt's linking, and the same for our own build of the graphics library.

## What a phone asks of Velvet that a desktop doesn't

| What | Where |
|---|---|
| One window that fills the screen, or that the user resizes (iPad, and [Android's large screens, where an app made for Android 16 is resized unless it opts out](https://developer.android.com/about/versions/16/behavior-changes-16)). We don't opt out. Turning is a resize. Edges are covered: camera, rounded corners, the bar at the bottom | `platform`: the covered edges and the keyboard's height as numbers of the window; `native`: padding that follows them |
| The keyboard on the screen comes with the focus and covers half the page; the field must stay in sight. Text input itself (`UITextInput`, `InputConnection`: correction, dictation, composing, handles) is the largest piece of all | `platform`; `native`'s scrolling and fields |
| What one types into is not always a field: a date's parts, a code's boxes | `inputMode` and `enterKeyHint` stand on anything one types into, as on the web: a `<view>` that takes the focus and hears `onText` gets the keyboard with these keys, typed text by `onText`, and that keyboard's delete and return as Backspace and Enter by `onKey`. The system is told that there is no text (`bare`): no suggestion, no correction, no word held back. Only where one types on the screen (`vui_types_on_screen`, which a phone's host says): on a desktop text input stays off for it, its keys come as they are, and no input method composes a date's digits unseen |
| Fingers only: nothing hovers, targets of a finger's size, long press for a menu, handles to choose text, a swipe that goes on by itself as the system's do | `native` has touch as pointers, by reading alone and never on a real screen; `kit` for the sizes |
| The app is stopped when another comes to the front, and may be ended without a word | `platform`: paused, resumed, short of memory; settings are written by then; a game and its sound stop |
| The system gives the sound to one app at a time: a call takes it, another app's music does, and with headphones pulled out nothing may blare from the loudspeaker | `sound` rests at the view's word (`vsnd_rest` in `sound.h`, a weak word for a host without sound): no device, and the mixer's time stands. The view asks the system for the sound only while the app has an output (`vsnd_wanted`), so an app that plays nothing never stops the person's music |
| Behind another app nothing may be given to the graphics card, or iOS ends the app. On Android the surface itself is gone, and comes back as another | `Surface.acquire()` is null then, as for a hidden window; compute passes rest too, before "paused" returns |
| A battery, and heat | pictures only when something changes (as today); the rate the screen asks for; the graphics settings (E29) begin low and watch the heat |
| Little memory: a phone ends an app that takes too much | caches let go at "short of memory"; a limit for textures; the size of a program |
| Links that open the app, and "back" | `velvet/router`: a third history beside the browser's and the one in memory |

New in the shared header, for all systems: paused, resumed, short of memory, the covered edges, the keyboard's height, `takesBack` with its
event, and a link that opened the app. A desktop answers "never" and "none" but for the link, so the apps of today go on as they are.

**Which of our C a phone takes.** Seven packages have some; all the others are Velt alone and need nothing. iPhone and iPad take the Mac's file
only where the table says so: the rest of `native/mac` is AppKit's or the desktop's CoreAudio, and must never come along by itself. Each row was compiled and
linked for the simulator with the frameworks named; only `gpu` and the view of `platform` have drawn there.

| Package | iPhone and iPad | Frameworks there |
|---|---|---|
| `files` | the Mac's as it is (`posix/file.c`) | none |
| `media` | the Mac's as it is (`mac/decode.m`) | Foundation, CoreGraphics, ImageIO, Accelerate |
| `heapcount` | the same C everywhere; a tool for tests, in no app | none |
| `gpu` | the Mac's as it is (`mac/metal.m`), with `phone/handle.c` in place of `desktop.c`; the graphics library built for the target | Metal, QuartzCore |
| `text` | the Mac's three files, once they name their font class by a header of eight names: `NSFont` there, `UIFont` here. Which fonts the system gives is to be looked at in step 4 | UIKit, CoreText, CoreGraphics, Foundation |
| `sound` | `mac/file.c` as it is. **Its own** `ios/device.m` (the output unit and the app's audio session); the thread, the clock and the bell at the end of `mac/device.c` go to a file for both | AVFAudio, AudioToolbox, CoreFoundation, Foundation |
| `platform` | **its own** `ios/` for the view, text input, keyboard, wishes, clipboard, links and folders, on all of `common/` and `phone/host.c`. Of the Mac's only `mac/file.c`. Not there at first: dialogs for files, gamepads, a screen reader, and the seven functions by which tests play one; nothing to replace: the pointer's shapes, files dropped from outside, windows' places, the menu | UIKit, QuartzCore, Foundation |

Android takes Linux's file only where this table says so: the rest of `native/linux` asks for a desktop (X11, Wayland, PipeWire, fontconfig, D-Bus), and nearly all
of it compiles for Android without a word. Each of our C files was compiled with the NDK for Android 10, arm64; `gpu` has drawn on a real phone.

| Package | Android | Libraries of the system |
|---|---|---|
| `files` | Linux's as it is (`posix/file.c`), for files in the app's own folder. **Its own** for what an app brings along: that lies in the `.apk` and not in a folder, and `AAssetManager` reads it there | android |
| `media` | Linux's as it is (`linux/decode.c`: no decoder of the system's, ours is taken); later the system's own, from Android 11 on | none |
| `heapcount` | the same C everywhere | none |
| `gpu` | **its own** in place of `linux/vulkan.c`, small, with `phone/handle.c` in place of `desktop.c`; the graphics library built for the target. The window's format is to be asked of it: RGBA8 is sure there, BGRA8 is not | android, mediandk |
| `text` | Linux's `shape.c`, `raster.c`, `colour.c` as they are. **Its own** `libs.c`: an app may not open the system's FreeType and HarfBuzz, so they come along. Half of `fonts.c` anew: the system's list of fonts and its choice for a text take fontconfig's place. The beginning of `marks.c` anew: ICU is there from Android 12 on, hyphens aren't. No `desktop.c` | android |
| `sound` | `linux/file.c` as it is, and of `linux/device.c` the thread, the clock and the bell. **Its own** output by AAudio in place of PipeWire and ALSA | aaudio |
| `platform` | **its own** `android/`: the host in Java and its C, the clock, the keyboard, wishes, clipboard, links and folders, on all of `common/` and `phone/host.c`. Of Linux's only `linux/file.c`. Not there at first: dialogs for files, gamepads, a screen reader; nothing to replace: the pointer's shapes, files dropped from outside, windows' places | android, log |

What only a phone has (a tap that is felt, sharing, photos, notices, paying) becomes small packages of its own when somebody needs it, and the first of them
gets its row in `docs/layers.md`, as they have code of a system. An
app that doesn't use one has nothing of it, nor its permission.

## Steps

| Step | What | Needs Velt | Shows |
|---|---|---|---|
| 0 | iOS: done. Android: the graphics library built for it and a small host of ours that fills the emulator's screen and follows a finger; no Gradle | no | that the graphics and our way of packing are there |
| 1 | **A phone in a window.** The header's new calls on the three desktops, the state machine with its tests, and a mode of every app: a phone's size, covered edges, a keyboard that comes up, turning, fingers, "back", stopped and woken | no | the gallery and the example app laid out for a phone, in tests and in pictures, before any phone is there |
| 2 | Velt: iOS, the simulator first; `std` as far as `console`, time and files | it is Velt's | "hello" in the log |
| 3 | `platform/native/ios`, and an `.app` made by our own tool | yes | **`apps/hello`: one button, pressed by a finger. Here we stop and look at what the rest costs** |
| 3a | Velt: the library, then Android; `platform/native/android` on the host of step 0, and an `.apk` | yes | the same `apps/hello` on Android |
| 4 | `text`, `media`, `sound` from the Mac's and Linux's folders; their tests run in the simulators | yes | golden pictures of their own |
| 5 | Text input on both | yes | the gallery's pages with text, a form |
| 6 | Real devices: speed, battery, memory; the gallery, the router's example with "back" and links, one 3D scene | yes | figures with best and median |
| 7 | **Changes while it runs.** Values, colours and styles are data and go to a running app on the phone as on a desktop. For code: the app runs under `velt dev` on the computer and the phone is its screen; drawing goes there, fingers come back. In a simulator as on a desktop, if Velt can | yes | a change seen on the phone without a new build |
| 8 | VoiceOver and TalkBack, behind `heard.h` | yes | the gallery heard by a person |
| 9 | The stores: icon, signature, privacy manifest (iOS), the bundle that Google wants | yes | an app somebody else can install |

iOS and Android go through steps 4 to 9 each at its own pace; what is shared (the header, the state machine, fields, edges) is written once, for both, in step 1.

Steps 0 and 1 can begin at once and disturb nobody. Step 1 is worth having without a phone: a page that bends to a phone's size is
what the web target needs too. Step 7 for code is a trial first: what goes over the cable, and how late it is, decides whether it is good.

A simulator is a weak graphics card of its own kind and says nothing about speed or memory. Found in step 0: a part of a buffer must begin at a
multiple of 256 bytes there, and iOS 27 refuses our library when its names have been stripped.

## The oldest that we support (a proposal)

- **iOS and iPadOS 17.** The library is built for it already.
- **Android 10, 64-bit, Vulkan alone.** Older and weaker phones would need OpenGL ES, which has no compute passes as we use them. Before step 3 we
  look at Google's figures of what is in use, and at which Vulkan those phones really have.

## Others

- **Steam Deck** is a Linux computer with a gamepad and a touch screen. The Linux version should run there as it is; that is worth a try.
- **Consoles** need their makers' approval and tools under a contract. Nothing is planned.

## Open, for the owner

1. When steps 0 and 1 begin.
2. Which real devices there are, above all an Android one.
3. Accounts. A free Apple account puts [up to three apps on an own device, for seven days at a time](https://developer.apple.com/support/compare-memberships/),
   which is enough up to step 8. Apple's paid program and Google's are for step 9 only.
