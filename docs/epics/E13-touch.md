# E13, touch: Windows with a touch screen

A plan, no code. A laptop or tablet with Windows and a touch screen (a Surface, a 2-in-1) is a real Windows computer that is touched, pointed at
with a mouse and drawn on with a pen, in turns, and that may lose its keyboard while an app runs. It is no phone and no second target.

**The rule stands:** an app looks at what touches it and at how much room its window has, never at the system's name, and never at whether a
keyboard is attached or the computer is folded. Windows tells of both (`ConvertibleSlateMode`, `UserInteractionMode`); we don't listen.

**Done when:** an app of ours on such a computer can be used by fingers alone: a field that is tapped gets a keyboard and stays in sight, a swipe
from the window's edge leads back, and nothing is lost when the window is snapped, the screen is turned or the mouse takes over.

**Never tried on a real touch screen.** Fingers on Windows have only been played: by messages in tests, never by a hand. That holds for all that is
there today and for every piece below until a person has gone through the list at the end; wherever touch on Windows is described, it is said.

## What is there

Read in the code, 1 January 2027; the lowest Windows we name is 11.

| What | Where |
|---|---|
| A finger has events of its own (begin, move, end, cancel, how wide it lies), by `WM_POINTER` | `platform/native/win/touch.c`, on the shared `native/touch.c` |
| A pen is a mouse: Windows makes one of what `touch.c` doesn't take. So is a finger on the title bar | the same |
| Another scaling and another screen are heard (`WM_DPICHANGED`, `WM_DISPLAYCHANGE`); a window at a half or a third is a change of size | `win/window.c` |
| `useWindow().narrow` follows the size, `.touch` the pointer that pressed last: a finger brings larger targets, the mouse takes them back | `velvet/native`, `velvet/kit` (`Adapt`, E9) |
| What is covered, the keyboard's height among it, reaches every app as one event, and a field that is typed into stays in sight; what opens over a page keeps to what is free | `native/phone.c`, `velvet/native` (`covered`), for all systems |
| "Back" as an event with begin, move, cancel, end, how far and from which edge, and `takesBack` | the same; only a phone's host tells it today |

Missing: the keyboard on the screen never comes by our doing and nobody hears where it stands; no finger leads back; the changes while an app runs
are not played as tests.

## How others do it

From their documentation alone; "not said" is what the pages leave open, and we guess nothing in its place.

| Who | What they say | We |
|---|---|---|
| Microsoft, [touch](https://learn.microsoft.com/en-us/windows/apps/develop/input/touch-interactions) | A place to touch is at least 40 x 40 effective pixels, better 44 with 4 between; "a consistent experience regardless of the input method or posture"; edge gestures and some of several fingers are the system's | **take it**: the kit's sizes under a finger (E9) are these; we keep off the screen's edge (below) |
| Microsoft, [sizes](https://learn.microsoft.com/en-us/windows/apps/design/layout/screen-sizes-and-breakpoints-for-responsive-design) | Design for the window, not the screen; three classes of width: to 640, to 1007, from 1008 | **take it**: `narrow` is below 600 points today, one number of the app's; it stays |
| Microsoft, [snap layouts](https://learn.microsoft.com/en-us/windows/apps/desktop/modernize/ui/apply-snap-layout-menu) | An app's least width is 500 effective pixels at most, better 330 or less, or it can't stand in every place of a layout | **take it as a test**: the gallery and the example app are whole at 330 points |
| Microsoft, [the keyboard's presence](https://learn.microsoft.com/en-us/windows/apps/develop/input/respond-to-the-presence-of-the-touch-keyboard) | Their own controls call the keyboard when a field is tapped; a control of one's own has to tell UI Automation what it is. For a plain desktop program: not said | **otherwise**: we ask for it ourselves (below), and don't lean on what isn't promised |
| Microsoft, [tablet mode](https://learn.microsoft.com/en-us/windows-hardware/design/device-experiences/continuum) (written for Windows 10) | An app may lay itself out for touch when told `UserInteractionMode` | **no**: it is the computer's state, not what touches the app; and the page doesn't say that Windows 11 has it |
| Flutter, [best practices](https://docs.flutter.dev/ui/adaptive-responsive/best-practices), [input](https://docs.flutter.dev/ui/adaptive-responsive/input) | Don't ask whether it is a phone or a tablet, ask for the window's size; "solve touch first"; mouse, trackpad and keys beside touch | **the same rule** |
| Flutter, [density](https://api.flutter.dev/flutter/material/VisualDensity/adaptivePlatformDensity.html) | Compact on a desktop system, roomy on the others: chosen by the system | **otherwise**: by the pointer that pressed last, so a touched Windows laptop has a finger's sizes |
| Flutter, [`viewInsets`](https://api.flutter.dev/flutter/widgets/MediaQueryData/viewInsets.html) | What the system covers, "typically the keyboard", as numbers; the page's frame [makes room](https://api.flutter.dev/flutter/material/Scaffold/resizeToAvoidBottomInset.html). Whether Windows' keyboard is told: not said | **the same shape** as `covered`; ours is told on Windows too |
| Flutter, [the swipe back](https://api.flutter.dev/flutter/cupertino/CupertinoRouteTransitionMixin/popGestureEnabled.html) | A route can be left by an "edge-swipe"; who finds the swipe and where it may begin: not said | we say both, below |
| .NET MAUI, [idiom](https://learn.microsoft.com/en-us/dotnet/maui/platform-integration/device/information) | Phone, Tablet, Desktop, TV, Watch: the kind of device. What a touched Windows laptop is: not said | **otherwise**: no such word in Velvet |
| .NET MAUI, [Entry](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/controls/entry), [Android](https://learn.microsoft.com/en-us/dotnet/maui/android/platform-specifics/soft-keyboard-input-mode) | An app can show and hide the keyboard and ask whether it is there; a covered field is scrolled to on iOS, panned or resized on Android. For Windows: not said | an app of ours never shows or hides it; the field's focus does |
| .NET MAUI, [swipe](https://learn.microsoft.com/en-us/dotnet/maui/fundamentals/gestures/swipe) | A swipe is something an app hangs on an element (100 units far). A swipe that leads back on Windows: not said | **otherwise**: Velvet finds it once, for every app |

## 1. The keyboard on the screen

**When it comes.** When text input is turned on (`vui_window_set_text_input`) and the press that did it was a finger's or a pen's, not the mouse's
and not a key's; and again when a finger taps into the field that has the caret, as the user may have put the keyboard away. It goes when text
input is turned off. An app says nothing: the field's focus is all there is, as on a phone.

**How.** `InputPane` of the window, which a desktop program gets by
[`IInputPaneInterop::GetForWindow`](https://learn.microsoft.com/en-us/windows/win32/api/inputpaneinterop/nn-inputpaneinterop-iinputpaneinterop)
(Windows 10 1607 on), and its [`TryShow`](https://learn.microsoft.com/en-us/uwp/api/windows.ui.viewmanagement.inputpane.tryshow) and `TryHide`.
`TryShow` is "best effort": Windows shows the keyboard "only if a hardware keyboard is not available", and refuses an app that isn't in front. That is what
we want: **Windows decides whether one is needed**, by the user's own setting (never, when no keyboard is attached, always), and we never find out
whether a keyboard is attached.

**Where it stands.** [`IFrameworkInputPane`](https://learn.microsoft.com/en-us/windows/win32/api/shobjidl_core/nn-shobjidl_core-iframeworkinputpane)
(Windows 8 on, for desktop programs): `AdviseWithHWND` calls us when the keyboard is about to come, with the rectangle of the screen it will take and a
word that the focused thing should be kept in sight, and when it is about to go; `Location` says it at any time. Of that rectangle the part that lies in
our window, measured from the window's bottom edge in points, is the fifth number of `covered`; the rest follows by itself, as on a phone: the field
is scrolled into sight and what is open keeps above it. Told anew when the window is moved or resized while the keyboard is up.
- A keyboard that the user has taken off the screen's bottom edge and moved about covers nothing for us: it is theirs to put elsewhere.
- How long it takes to come isn't told: `covered` says 0 seconds, and the page moves at once.

**What Windows 11 can't do, or doesn't say:**
- [`SetInputScope`](https://learn.microsoft.com/en-us/windows/win32/api/inputscope/nf-inputscope-setinputscope) would tell the keyboard the field's kind
  (a mail address, a number), but reaches it only through the Text Services Framework; our text input is IMM32. So the keyboard has its plain keys in
  every field at first. With TSF it would have the kinds, its suggestions and the text around the caret: a piece of its own, larger than this, not now.
- Whether a docked keyboard moves or resizes a window by itself, and in which units the rectangle comes on a screen that is scaled: not said; on
  the list to try.
- [`IInputPanelConfiguration`](https://learn.microsoft.com/en-us/windows/win32/api/inputpanelconfiguration/nf-inputpanelconfiguration-iinputpanelconfiguration-enablefocustracking),
  by which a desktop program once asked to be followed as a Store app is, "will not work in Windows 10". Not used.

**Where the code goes.** `platform/native/win/pane.c` alone, some 150 lines of COM in C as `uia.c` has it; should our compiler's headers lack the three
interfaces, they are written out from the documentation. No change of the header: `covered` is there. Two sentences of it that say "a phone" become
true of a desktop, and **`velvet/native` and the kit must not take "nothing is covered on a desktop" for granted** (#784 says so of its pictures: they
stay, as no keyboard is up in them).

**Tests.** The keyboard itself can't be called on our PC without changing a setting of it, which we don't. So `pane.c` has one seam: where the
rectangle comes from. A test plays it (`vui_test_pane`, Windows' own, beside the other played calls) and looks at what the window is told: the height
in points at three scalings, a window that only half reaches it, one that is moved above it, a keyboard that floats, text input turned off. That a
finger's press asks and a mouse's doesn't is counted at the same seam. All of it runs where nobody is logged on.

## 2. The swipe that leads back

Windows has no "back" for a finger in a window, and the screen's own edges are the system's: from the left come the widgets, from the right the
notices ([Microsoft's list](https://support.microsoft.com/en-us/windows/touch-gestures-for-windows-a9d28305-4818-a5df-4e2b-e5590f850741)). So Velvet
finds the swipe itself, and **what it tells is the `back` event as a phone's host tells it**: begin, move with how far (0 to 1 of the window's width),
cancel or end, and the edge. E42's movement between pages hears no difference, nor does a dialog or a menu that takes "back" first.

**One piece for every desktop, none for Windows, and in Velt.** It lives in `velvet/native`, on the fingers that every system tells alike, and not in
the shared C: only there is it known which element holds a finger, and rule 2 below needs that. It is built with E42's third piece, by the screens'
lane. Where the system leads back itself (a phone) none begins: that is a fact the host tells of itself, never a question of the system's name.

- **It begins** when the window takes "back" and a single finger goes down within 20 points of the window's left edge (of its content: a title bar
  of ours isn't part of it), then moves inwards by more than 10 points before it has moved 10 up or down. Until then the finger is an ordinary one.
- **From then on it is nobody else's:** what was pressed is told that this finger was cancelled, as when the system takes one, and lets go.
- **A second finger**, or the window losing its input, cancels it.
- **It ends** where the finger is lifted; whether that was far or fast enough to go back is E42's to say, as for a phone.

Agreed with the coordinator; the kit's part of rule 2 is settled with its lane when the piece is built:
1. The left edge alone. The right one when a language that is read from the right comes.
2. The swipe wins over a list that scrolls sideways at that edge; it loses to what is itself dragged there (a slider's knob, a handle that
   chooses text, a drawer's own edge): such an element says that it holds a finger, and then none begins on it.
3. A window that fills the screen shares its left edge with the system. Ours begins on the glass, the system's from beyond it; whether the two
   can be told apart by a hand is on the list to try. A bar's "back" (E42) is there in any case.
4. Beside it, and cheap: a mouse's fourth button and the keyboard's "back" key tell a whole `back` (an end without a beginning), which today are
   a button and a key like any other.
5. The sentence "no effect on a desktop" at `vui_window_set_takes_back` is no longer so: a change of words in the header, through the integrator.

**Tests**, by played fingers on a stage, the same on every system: each row of the list above, a window that takes no "back" (the finger stays an
ordinary one), a host that leads back itself (none begins), a swipe that begins 21 points in, one that goes up first, and that every begin has
one end or one cancel.

## 3. Changes while the app runs

Played tests, each on an app with a text field that has the caret and some text, a long list that was scrolled, and an open menu. **After each,
nothing is lost:** the text and the caret, where the list was, the menu (or it has closed by the rule that a desktop has for it, and that rule is
written down).

| The change | Played by | Looked at besides |
|---|---|---|
| Snapped to a half, to a third, and back | sizes as Windows gives them, down to 330 points | `narrow` comes and goes; no picture in between is half laid out |
| The screen turned | `WM_DISPLAYCHANGE` and the new size of a window that fills it | as above; what is covered is told anew |
| Moved to a screen of another scaling in the middle of a press | `WM_DPICHANGED` between a finger's begin and its end | the press ends on what it began on, at the right place |
| Finger, mouse, finger | presses in turns | `touch` follows each press; what is pressed doesn't move away from under the pointer during the press |
| The keyboard comes and goes | the played pane of 1. | the field stays in sight, and the page is back as it was |
| The keyboard is taken off the computer | nothing to play | nothing in the app changes, as we don't listen: said in a test that counts events |

What is Windows' own (messages) runs on the Windows PC; what isn't (sizes, `touch`, the pane's numbers) runs on every system, by `PhoneStage` and
the played calls.

## 4. A pen

As a mouse today: right for its size and its aim, and it hovers as a mouse does. **Nothing is built now.** What a pen of its own would take, for all
systems at once:

| | Windows | Android | iPad |
|---|---|---|---|
| That it is a pen, and which end | `PT_PEN`, and flags for the eraser and the button on the barrel | a tool's type: a stylus, or [an eraser](https://developer.android.com/reference/android/view/MotionEvent) | a touch's type (not read, see below) |
| How hard | [0 to 1024](https://learn.microsoft.com/en-us/windows/win32/api/winuser/ns-winuser-pointer_pen_info) | 0 to 1, "higher values can be returned" | a force (range not read) |
| How it leans | two angles, -90 to 90 degrees, right and towards the user; and its turn, 0 to 359 | one angle from upright in radians, and a direction | an angle from the glass, a direction by [a call](https://developer.apple.com/documentation/uikit/illustrating-the-force-altitude-and-azimuth-properties-of-touch-input), a roll |
| Above the glass | as a pointer that is near | a distance without a unit: "don't rely on precise values" | told (not read) |
| Later and sooner | | [guessed points that must be replaced](https://developer.android.com/develop/ui/views/touch-and-input/stylus-input/advanced-stylus-features); a palm is a cancel | values that are [estimated first and corrected later](https://developer.apple.com/documentation/uikit/handling-input-from-apple-pencil) |

So in the header it would be one event of its own beside `VUI_TOUCH`, with: how hard as 0 to 1, the lean as an angle from the glass and a direction
(each system's is turned into that), the roll where there is one, which end, the buttons, near or down, and a word that a value is a guess that a
later event of the same pen corrects. A program that asks for none goes on getting a mouse. Apple's pages could only be read in part for this plan:
before the header is proposed they are read whole.

## 5. For a person with such a computer, some minutes

With the gallery and the example app with pages, keyboard folded away or taken off:
1. Tap a field: does the keyboard come? Tap beside it: does it go? Put it away by its own button and tap the field again.
2. Is the field in sight above it, also the last one of a long form? Does the window jump or change its size by itself?
3. Type, with the keyboard's suggestions if it shows some: does the text arrive as typed?
4. Swipe in from the window's left edge on a second page: does it lead back? And with the window filling the screen: the widgets, or back?
5. Scroll a list with a finger, let it glide; press a button with a finger, then with the mouse: does the right thing answer, at a finger's size then a mouse's?
6. Snap the window to a half and a third, turn the screen, with a menu open and a field half typed.
7. A pen: does it press and aim as a mouse?

## Pieces

Each green by itself; the first two disturb no desktop picture.

| | What | Where | Runs on |
|---|---|---|---|
| 1 | The changes of 3. as played tests, without the keyboard's row; what they find is mended where it lies | tests of `platform` and `native` | all systems, Windows' messages on the PC |
| 2 | The swipe that leads back, and the button and the key: with E42's third piece, by the screens' lane | `velvet/native`, in Velt | every system |
| 3 | The keyboard: `pane.c` with its seam, `covered` told, the field in sight in a desktop's window | `platform/native/win` | the Windows PC |
| 4 | The list of 5. by a person; what it finds | | a real touch screen |
| later | The field's kind and the keyboard's suggestions (TSF); a pen of its own | | |

## Decided, and open

- The swipe lives in `velvet/native`, in Velt (above).
- A pen's tap calls the keyboard as a finger's does; Windows then shows what the user has chosen for a pen.
- Open: whether there is a computer with Windows and a touch screen to try on, for a moment. The owner is asked.
