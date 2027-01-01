# iPhone and iPad: a host of our own (towards step 3 of docs/epics/E24-phones.md)

Not part of the product. The system's side of `packages/platform/native/host.h` in Objective-C, without an Xcode project. Behind it stand
`packages/platform/native/phone/host.c` and `common/`, and a small program in C that uses `vui.h` as Velvet does, until Velt makes one for the simulator. Lowest: iOS 17.4. Tried in the simulator alone, never on a device.

| | |
|---|---|
| `library.sh`, `build.sh`, `colour/`, `own/` | step 0: our wgpu-native for the simulator, and the first pictures |
| `native/ios/app.m` | `UIApplicationMain`, the scene, its life, links, little memory, `wake`, faults |
| `native/ios/view.m` | the one view: its layer, the display link, size and edges, fingers, keys |
| `native/ios/text.m` | a first `UITextInput` over a copy of the text (`native/phone/copy.c`, which Android's view has too) |
| `native/ios/keyboard.m`, `native/ios/keys.m` | how high the keyboard on the screen stands; a real keyboard's keys |
| `native/ios/system.m` | what `packages/platform/native/common` wants of a system: the loop, the user's wishes, clipboard, links, the settings' folder |
| `host/breaks.txt` | what of the host can be broken, and which step of the tour notices it: all 21 tried in the simulator |
| `sound/try.sh <folder>`, `sound/try.m` | a silent trial of `packages/sound/native/ios` (the device and the app's audio session) behind `packages/sound`, as an app of its own. In the simulator: 48,000 frames a second; the sound rests and the session is given back for a call, behind another app and when headphones are pulled out, and a device takes it again a tenth of a second after each is over |
| `sound/breaks.txt` | what of those two files can be broken, and which step of the trial notices it |
| `reader/tour.sh <Gallery.app> <identifier> <folder>`, `reader/tour.m` | the gallery taken the way a screen reader takes it, in a booted simulator: it asks the view what UIKit's helpers ask, reads the first page, opens the page of switches by its row and presses a switch, without a finger. VoiceOver itself is not in it |
| `play/` | the program behind it, and a tour that goes through all of it by itself |
| `play.sh <library> <folder>` | makes `Play.app` with clang and codesign |
| `app.sh <program> <Name.app> <identifier>` | makes an .app of a program that is built for the simulator already. `ASSETS=<folder>` puts the app's own files beside the program (`device.sh` too) |
| `files/` | a program without a window that reads one of its own files by `assets()` and prints it: built for the simulator and packed with `ASSETS=files/assets`, it says `files: word.txt, 5 bytes, the first is 108`; packed without, `files: none` |
| `device.sh <program> <Name.app> <identifier> <icon.png> [<identity> <profile>]`, `device/` | the same for a phone itself: refuses a program that is not for arm64 and iOS from 17.4, or is bound to more than Apple's frameworks; an opaque icon and the launch colour through the asset catalogue; the device's Info.plist. Signs only with an identity and a profile given: that last part has never run |
| `phone.sh <program> <folder> <identifier> <icon.png> [go]`, `device/Stub/` | onto the one phone that is connected. Without `go`: all that needs neither account nor phone. With it, which is the user's to say: Xcode's tools make certificate and profile for a project that is a name alone, the real program is signed with them, installed and started. Prints nothing of the account or the phone. Tried without `go` only |

`native/ios/` is `packages/platform/native/ios`: the host. What breaks it and the test of its copy stay here in `host/`. Of the gpu package iOS takes `native/mac/metal.m` unchanged, with
`native/phone/handle.c` in place of `native/desktop.c`.

```
./play.sh <folder with libwgpu_native.a> <folder>
xcrun simctl install <device> <folder>/Play.app
SIMCTL_CHILD_PLAY_TOUR=1 SIMCTL_CHILD_PLAY_SAYS=/tmp/says.txt xcrun simctl launch <device> dev.velvet.parked.play
```

The copy's tests are the platform's `tests/copy.c`, on any computer.

## How the host is made

- **The system's loop is the only one.** Each call gives back when the next turn is due and what is wanted. A turn is an `NSTimer`, a
  picture the `CADisplayLink`, which is paused while none is wanted. `wake` signals a source of the first thread's run loop, from any thread.
- **The display link asks for two thirds of the display's rate to all of it**, as Apple advises: 80 to 120. An iPhone gives more than 60
  only with `CADisableMinimumFrameDurationOnPhone` in the `Info.plist`.
- **Behind another app** the link and the timer stop first, then the app hears it. `vui_host_front` comes back when the card is done and
  the surface let go of: iOS refuses what is given to the card after that. The layer stays; only its `CAMetalDrawable`s go, which also
  makes the app smaller while it waits. The system gives the view other sizes behind, for the pictures in its list of apps; the app hears nothing of them.
- **A size comes with its edges in one call**, out of `layoutSubviews`. An iPad's window that is resized is the same path.
- **An iPad's app can't turn the screen** (iPadOS 26 and later refuse it). Nothing of ours may rest on that.

### The keyboard's height: by the notices, not by `UIKeyboardLayoutGuide`

The notices say where the keyboard will stand and how long it takes, in one go, before it moves. The guide has the end as early, but no
time, and must be laid out to be read. What it can do beyond that, to follow a finger that pulls the keyboard down, needs a scroll view
of UIKit's. Two things cost care: while a phone turns, the system says "gone" and a tenth of a second later "there", so after a new size a
"gone" waits 0.25 s; and an iPad's floating or split keyboard covers nothing. The tour holds each height against the
guide's, but not in an iPad's window that the app itself made smaller: there the guide kept to the old size, and the notices' place was right (seen in a picture).

## Typing: what is there, and what the rest takes

There: letters, deleting (an emoji of several units in one go), composing (`setMarkedText`), replacing, the caret moved by the system (the
space bar as a pad), the kinds of keyboard and its return key, secret fields, copy, cut, paste and select all, a real keyboard's keys.

Nearly all of the rest waits for the same thing: **where each letter stands**. The system asks in the middle of its own work and wants the answer at
once, so the places lie beside the copy of the text: for each line its box and where its letters begin. The app gives them as it
draws (`VUI_WANTS_TEXT`), for what is in sight and a screen more on either side. Android's `CursorAnchorInfo` wants the same.

| What | Takes | Size |
|---|---|---|
| Places of letters | line boxes and letters' edges from `packages/text` to the host; then `firstRect`, `caretRect`, `selectionRects`, `closestPosition`, `characterRange` tell the truth | the largest piece by far; the rest hangs on it |
| Handles and the magnifier | the places; then `UITextInteraction` on the view gives both, with the system's own gestures. Ours for one finger must give way in a field (`gestureRecognizerShouldBegin`); our caret and selection aren't drawn while it is there, or its own hidden | middle |
| The menu (copy, look up, translate) | comes with `UITextInteraction`; `UIEditMenuInteraction` by itself works before, at the caret | small |
| Corrections and suggestions | the places: the system underlines and shows a bubble at the word. Until then `autocorrectionType` is off, as it would show them at the caret | small, after the places |
| Undo by shaking or three fingers | the app's own undo named to `NSUndoManager`, or the gestures switched off (`editingInteractionConfiguration`): off at first | small |
| Dictation | typing goes through `insertText`, as now. While it speaks it replaces what it wrote, and shows a mark (`insertDictationResultPlaceholder`): to be tried on a device, the simulator has none | small, but on a device |
| Up and down by the system | the places (a real keyboard's arrow keys are the app's already) | with the places |
| Passwords and codes | `textContentType` (user name, password, a code from a message): a few more kinds in `setTextKind` | small |
| Handwriting on an iPad (Scribble) | `UIScribbleInteraction`; works by the places, off until then | small, after the places |
| Keyboard's own pictures, stickers | not taken: `supportsAdaptiveImageGlyph` stays off | none |
| Right to left | `baseWritingDirection` and the places' order | with text's own |

How others do it: Flutter draws the text itself too, and after each layout gives the system the caret's and the letters' rectangles
([`setCaretRect`, `setSelectionRects`](https://api.flutter.dev/flutter/services/TextInputConnection-class.html)). Apple's advice for a view that draws its own text is
[`UITextInteraction`](https://developer.apple.com/documentation/uikit/uitextinteraction) over `UITextInput`. We take Apple's: handles that
feel as everywhere else are the reason to do it at all.

## What can't be tried in a simulator without a hand on it

Turning an iPad and resizing its window by the system; a link from another app (the system asks "Open in …?" first; the app's own goes through);
120 pictures a second; real fingers, the pad of the space bar, dictation; how much memory is left behind another app; the log of a device.

## The privacy manifest

Apple wants a [reason](https://developer.apple.com/documentation/bundleresources/describing-use-of-required-reason-api) for five kinds of
calls, from the app that has them in its program, ours or a library's. `play/PrivacyInfo.xcprivacy` is ready to be taken over: nothing tracked,
nothing collected, two reasons. Looked for in our C, and in the program as it is linked (`nm -u`):

| Kind | Who calls it | Reason |
|---|---|---|
| File timestamps, also a file's size (`stat`, `fstat`, `lstat`, `fstatat`) | `files/native/posix/file.c` (size), `platform/native/mac/file.c` (what is there), Rust's library in wgpu-native, Velt's `velt/fs` | `C617.1`: files in the app's own folder. An app that opens what the user chose in a dialog adds `3B52.1`; one that shows a file's time `DDA9.1` |
| Time since the start (`mach_absolute_time`, `systemUptime`) | wgpu-hal. `systemUptime` is only in the Mac's tests | `35F9.1`: time between two things in the app |
| Free space (`statfs` …) | nobody | none |
| The keyboards in use (`activeInputModes`) | nobody. Dictation and languages must not be asked that way | none |
| `UserDefaults` | nobody: settings are files of our own | none; an app that uses it adds `CA92.1` |

`CACurrentMediaTime` and `clock_gettime`, by which we and Velt measure, are not in Apple's list. Who packs the app puts the file beside
`Info.plist`; a check that `nm -u` of the program has none of Apple's names without its reason belongs into the packing.

## What of the other packages compiles as it is

Each file by itself, for the simulator, with all warnings: 46 files of ours need no change. The rest:

| | What stands in the way | Proposal |
|---|---|---|
| `text/native/mac` `fonts.m`, `marks.m`, `shape.m` | `Cocoa.h` alone. With UIKit, CoreText and eight names (`NSFont` is `UIFont`, `NSFontDescriptor` and its constants likewise) there is no fault and no changed line | one small header with the eight names, for both systems; the folder is called `apple` once both use it |
| `sound/native/mac/device.c` | `CoreAudio.h` with its `AudioObject…`: the desktop's devices and how late each is | `sound/native/ios/device.m`: `kAudioUnitSubType_RemoteIO` with an `AVAudioSession`, and `session.m`, which turns what the system says of the session into the output's rests. The thread, the clock and the bell are the same: `mac/thread.c`, for both. `file.c` stays. Open: whether an app may say that it plays music (then the phone's silent switch doesn't count) |
| `media/native/mac/decode.m`, all of `gpu`, `files`, and the C of `text`, `sound` and `platform/native/common` | nothing | taken as they are |
| `platform/native/mac/*.m` | AppKit's from end to end | new, in `native/ios`: this host, and what an app asks of the system. Of `folder.m` the body stays (`NSSearchPathForDirectoriesInDomains`), of `pads.m` all about `GameController`, once neither needs `mac.h`. `link.m` becomes `openURL:`; wishes, clipboard and the folder are there in `native/ios/system.m`; dialogs (`UIDocumentPickerViewController`), gamepads and what a screen reader hears (`UIAccessibility`) are to be written |
