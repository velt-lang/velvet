# E1: Platform macOS

**Folder:** `packages/platform`. **Goal:** everything a Mac user expects of a window, behind the same
`App`, `Window`, `Event`. **Done when:** Japanese IME, live resize and several windows work.

| Task | What | Test |
|---|---|---|
| 1 (a) Text input | `NSTextInputClient` in full: marked text, candidate window at the caret. New events `compose` (text, selection) and `Window.setTextInput(rect \| null)`. | The protocol's methods called as the IME calls them; by hand with Japanese input |
| 2 (b) Windows | Several windows at once, minimum size, full screen, position, title bar styles, `visible`, focus order. One window's close leaves the others. | Two windows, events to the right one |
| 3 (b) Live resize | Frames drawn inside the resize, in step with it (`presentsWithTransaction`). Measure dropped and late frames. | Frame count and sizes during a scripted resize |
| 4 (c) Clipboard, drag and drop, cursors | Text, images and files both ways; cursor by name. | Round trip through the pasteboard |
| 5 (c) Menus and dialogs | Menu bar and context menus from data, shortcuts, open and save panels, alerts, as promises. | Menu item chosen through its action |
| 6 (d) Displays | Scale and refresh changes, moving between displays, sleep and wake, dark mode as an event. | Notifications sent by hand |

**Choosing a folder or files** (of 5): `window.choose({ folder: true })`, in a component `useWindow().choose(…)`, is a promise of `paths`,
`none` or `cannot`; in C `vui_window_choose` and one VUI_CHOSEN for each. macOS has an `NSOpenPanel`, Windows
`IFileOpenDialog` on a thread of its own for each dialog, Linux the desktop's portal: without one, or with one before version 3, it says
`cannot`, and on Wayland the dialog stands by itself, not over the window (that needs xdg-foreign). Files *or* a folder, as two of
the three systems have no dialog for both. A dialog to save, and kinds of files to show, can be added beside it.

**Watch out:** AppKit runs nested loops (`performClose:`, menus, resizing). A wake during a turn must
never be lost: see `missed` in `native/mac/app.m` and its test. No fixed waits in tests.
