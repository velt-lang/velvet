# E24: iPhone, iPad and Android

A plan. Nothing of it is built, and nothing here has been tried yet: what is said of the systems is from their documentation and
from reading our own code and Velt's.

**Goal:** the same app, without a line that asks where it runs, on an iPhone, an iPad and later an Android phone.
**Done when:** the gallery and one 3D scene run on a real device, by touch, with the system's text input and screen reader.

The same rule as for Windows and Linux (`E13-windows.md`, `E14-linux.md`): what differs lives behind the C headers in
`packages/*/native/*.h`. A header that thinks in a desktop's terms is changed for all systems at once.

## Why iOS first

- Its graphics are Metal, as on the Mac, and `gpu` goes through wgpu-native, whose makers support iOS.
- Text (CoreText), sound (CoreAudio), pictures (ImageIO) and gamepads (GameController) are the same frameworks as on the Mac. Of the
  folders `native/mac`, those of `media` and `gpu` should serve both with small differences. In `text` the part that picks fonts is
  AppKit (`fonts.m`) and becomes `UIFont` or CoreText alone. In `sound` the mixing stays, and the device is written anew: `device.c`
  finds the output by an interface that only macOS has, iOS has RemoteIO and an audio session (calls, headphones pulled out).
  `platform`'s windows, input, text input and menus are AppKit and are written anew for UIKit.
- **The loop is already the right way round.** On the Mac `vui_run` hands the first thread to the system's own loop, and Velt's tasks
  run from a source in it (`ForeignLoop`). On iOS `vui_run` calls `UIApplicationMain` in the same place. So a first program can be an
  ordinary one with a `main`; it needs no static library with C entry points.
- **But that call never returns.** `await run(…)` never ends there: what an app does after it, and each `using` and `finally` around
  it, doesn't happen. What must be done at the end hangs on "paused". Authors have to be told, and our own apps looked through.

## What Velt has to bring

Asked on 25 December 2026. Both targets are refused today, on purpose. Velt's guess at the sizes:

| What | iOS | Android |
|---|---|---|
| The target: its name, the lowest version, simulator apart from device, the SDK when linking | small | middle (NDK, API level, data of a thread) |
| `std` there: files in the app's own folder, no other processes, certificates from the system, `console` to the system's log | middle | middle |
| A library with C entry points instead of a `main` | not for the first steps | needed: Android loads an app as a library |
| `velt test` there: the test program as a bundle with its files, installed and started by the system's tools (`simctl`, `devicectl`), what it writes read back | middle | middle |
| `velt dev` with changes put into the running app | simulator perhaps; a device doesn't allow code made at run time | later |

It fits Velt's plans after 0.7.0 and after its work on build times. Programs are compiled ahead of time already, so nothing about how
apps are written is in the way.

## What a phone asks of Velvet that a desktop doesn't

| What | Where |
|---|---|
| One window. On an iPhone it fills the screen; on an iPad the user resizes it, which an app can't refuse any more. Turning the device is a resize, too. Edges are covered (camera, rounded corners, the bar at the bottom) | `platform`: our `resize`, with a turn inside the system's own as the contract promises, and the covered edges as numbers of the window; `core`: padding that follows them |
| The keyboard on the screen: it comes with the focus, covers half the page, and the field must stay in sight. Text input itself (`UITextInput`: correction, dictation, composing, handles) is the largest piece of `platform` | `platform`, `core`'s scrolling and fields |
| Fingers only: nothing hovers, targets of a finger's size, long press for a menu, handles to choose text | `core` has touch as pointers, by reading alone and never on a real screen; `kit` for the sizes |
| The app is stopped when another comes to the front, and may be ended without a word | `platform`: paused, resumed, short of memory; `core`'s settings are written by then; `game` and `sound` stop |
| Behind another app nothing may be given to the graphics card, or the system ends the app | `Surface.acquire()` is null then, as for a hidden window; compute passes and what `game` and `particles` do without a surface rest too, before "paused" returns |
| A battery, and heat | pictures only when something changes (as today), the frame rate the screen asks for (120 on an iPhone needs a key in `Info.plist` and a range asked of the display link), a lighter scene |
| Little memory: a phone ends an app that takes too much | `heapcount` on the device, a limit for textures; the size of a program |
| The system's dialogs for photos, files and sharing | `platform`, later |

Four calls are new in the shared header for all of that: paused, resumed, short of memory, and the covered edges. A desktop
answers with "never" and "none", so apps written today go on as they are.

## Steps for iOS

| Step | What | Shows |
|---|---|---|
| 0 | wgpu-native built for the simulator and the device, and a C program with it that fills the screen with a colour | that the graphics are there, without waiting for Velt |
| 1 | Velt: the target `aarch64-apple-ios-sim`, and `std` as far as `console`, time and files | "hello" from Velt in the simulator's log |
| 2 | `platform/native/ios`: `UIApplicationMain` in `vui_run`, a scene delegate that owns the window (with the SDK of iOS 27 an app without UIKit's scenes doesn't start), one view with a Metal layer, fingers as pointers, nothing drawn in the background; an `.app` with its `Info.plist`, signed for a device | **`apps/hello`: one window, one button, pressed by a finger. Here we stop and look at what the rest costs** |
| 3 | `text`, `media`, `sound` from the Mac's folders; the tests that need no screen run in the simulator | the packages' own tests, golden pictures of their own |
| 4 | The keyboard on the screen, fields, covered edges, turning, paused and resumed | the gallery's pages with text |
| 5 | A real device: speed, battery and memory measured; the gallery and one 3D scene | figures with best and median |
| 6 | VoiceOver by UIKit's own interface, behind `heard.h` | the gallery heard by a person |
| 7 | The App Store: icon, its signature, and the privacy manifest (Apple wants a reason for some system calls, such as file times; ours have to come from us) | an app somebody else can install |

Steps 0 and 1 can go side by side. The simulator costs nothing. It is a weak graphics card of its own kind (fewer buffers for a pipeline):
`hello` and the gallery should run there, for 3D and compute passes that is open, and it says nothing about speed or memory. An own iPhone can be used with a free Apple account; giving an app to
others needs Apple's paid developer program.

## Android after it

Graphics by Vulkan, which `gpu` uses on Linux. The app is a library that Java's side loads (GameActivity), text by the system's fonts
with FreeType and HarfBuzz as on Linux, sound by AAudio, a screen reader (TalkBack) only through Java. More of it is new than on iOS,
and devices differ far more: the oldest graphics that are supported have to be chosen first. Native libraries must be laid out for memory
pages of 16 KB, or Google Play refuses them: that concerns Velt's linking and its allocator.

## Others

- **Steam Deck** is a Linux computer with a gamepad and a touch screen. The Linux version should run there as it is; that is worth a try
  before any phone.
- **Consoles** need their makers' approval and tools under a contract. Xbox draws with Direct3D 12, which wgpu-native uses on Windows; for
  others `gpu.h` would get another back end, in a repository of its own that isn't public. Nothing is planned.

## Open, for the owner

1. When. Step 0 can begin at any time; step 1 waits for Velt.
2. Which devices to try on, and the oldest iOS that is supported (a proposal: the last three).
3. Whether a paid developer account is wanted, for step 7 only.
