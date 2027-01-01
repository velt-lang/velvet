# E1: A window comes back where it was

**Status:** written. Run on Linux (X11 and Wayland); Windows' and macOS' parts wait for their first run. **Folder:** `packages/platform`, and `run` and `useWindow` in `packages/native`. **First user:** the
player, with `persist` (E7-settings).

## How an app writes it

```tsx
import { persist, run, useWindow, WindowPlace } from "velvet/native";

const kept = persist("hearth", { window: null as WindowPlace | null });

const Player = component(() => {
  const win = useWindow();
  effect(() => {
    kept.window = win.place;
  });
  return () => …;
});

await run({ title: "Hearth", width: 900.0, height: 600.0, place: kept.window }, () => <Player />);
```

- `win.place` is a signal: where the window is when it is neither maximised nor in full screen nor in the task bar, how large, and
  whether it is maximised. An app keeps it as it is, and need not know what is in it.
- `place: null` is a first start: `width`, `height`, `x` and `y` hold, as today. A place that is given wins over them.
- An app of a fixed size keeps the corner and says the size itself, or a new version with another size would open in the old one's:
  `place: kept.window && { ...kept.window, width: WIDTH, height: HEIGHT }`.
- The app never asks which system it is on. Under Wayland no program is told where its window is: `win.place` has its size and whether
  it is maximised, and no `x` and `y`; at the next start the desktop puts it where it likes, in that size.

## What is kept

```ts
export type WindowPlace = {
  /** Of the window when it isn't maximised, in points. */
  width: f64;
  height: f64;
  maximized: bool;
  /** Where on its screen, from 0 (left, top) to 1 (right, bottom) of the room it had there; null: the system doesn't say. */
  at: { x: f64; y: f64; screen: Rect } | null;
};
```

`at` is a share of the room beside the window and not a number of points. So a window in the lower right corner of a screen at 100 %
is there again at 200 %, or with another resolution, where the same points would be somewhere else or on no screen at all.

`screen` is the part of its screen that windows may have, as the system counted then. It only serves to find the screen again.

## Finding its place again

One function in Velt, the same for all systems, that opens no window and asks nothing:

```ts
/** Where a window with that place goes among `screens`; no `at`: nobody knows, or there are none. */
export function placed(place: WindowPlace, sizes: Sizes, frame: Frame, screens: readonly Screen[]): Opening
```

1. **The screen:** the one whose top left corner is nearest to where the old one had it; with one as large, before others. If the
   second screen is gone, that is the main one.
2. **The size:** as kept, but no larger than the room on that screen, and no smaller than `minWidth` and `minHeight`.
3. **The corner:** the share of the room that is left. As a share is between 0 and 1 the whole window is on the screen, and its title
   bar with it. A window that the user had pushed half out comes back whole: that is meant, it can always be taken hold of.
4. **Maximised** it is afterwards, on that screen, so that it goes back to this place when the user makes it smaller.

## The header: three functions more in `vui.h`

```c
// The parts of the screens that windows may have (without task bars, docks and menus), the main one first. Each is x, y, width and
// height as positions are counted (`vui_window_x`), and how long a point of a window's size is there in that count: 1, but on
// Windows where screens have several scales. Gives how many there are, of which at most `most` are written; 0: the system doesn't
// say where windows are (Wayland, or no display). On the first thread, also before a window is open.
typedef struct {
  double x, y, width, height, point;
} vui_screen;
int32_t vui_screens(vui_screen *all, int32_t most);

// Makes it as large as its screen, or as it was. Before it is shown it opens so. VUI_MAXIMISED tells. No effect where the system
// has no such thing.
void vui_window_set_maximised(vui_window *w, int32_t on);

// What the system puts around the content of a window with that title bar (as for vui_window_open): left, top, right, bottom, in
// points. All 0 where it isn't known before the window is there (X11).
void vui_frame_around(int32_t title_bar, double sides[4]);
```

Positions are of the frame, and sizes of the content: without the last one a window low on the screen would hang out below by its title
bar. X11 tells the frame only once a window is there, so there it is 0, when a place is kept and when it is used, and the C side puts it
right: it asks the desktop for the frame before the window is shown (`_NET_REQUEST_FRAME_EXTENTS`), and moves a window that was given a
place onto its screen once, when it knows. A desktop that doesn't answer that tells it with the window, and it is moved right after.

`VUI_MAXIMISED` comes for every window then. (Before, it came where the program drew the title bar, and never on macOS.) A window that is
in full screen keeps what it was: asked to be maximised there, it is so when it comes out.

| | Screens | Maximise |
|---|---|---|
| Windows | `EnumDisplayMonitors`, `rcWork`, in pixels by the main screen's scale, as positions are; `point` = its scale by the main one's | `ShowWindow(SW_MAXIMIZE)` |
| macOS | `NSScreen.visibleFrame`, turned over as `place.m` does | `zoom:` |
| X11 | RandR's rectangles, which `x11_screens.c` has already, cut by `_NET_WORKAREA` | `_NET_WM_STATE` |
| Wayland | none | `xdg_toplevel.set_maximized` |

What a window is when it isn't maximised is followed in Velt from the events there are. `VUI_MOVE` and `VUI_RESIZE` say in `a` whether
this is the window's own place: 0 while it is maximised or in full screen, or on its way there or back. (macOS moves it there over many
turns.)

## Tests

- `placed`: a table without any window. The same screen; one that is gone; 100 % then 200 %; another resolution; a screen left of and
  above the main one; a window larger than the screen; one half out; two scales on Windows; no screens.
- With ghosts: `win.place` follows moving and resizing, and keeps what was before while maximised or in full screen.
- For each system a test in C of `vui_screens` against what the system says, and that a maximised window goes back to its place: on
  Windows a window that is never shown, on Linux Xvfb with two screens by RandR, and Weston.
- `placed` with whatever a file may hold: sizes and shares that are 0, below 0, huge or no numbers.

## Decided

A share of the room beside the window, and no points; a screen is known by its corner, as names and numbers of screens are others on each
system and Wayland has none; the app writes `kept.window = win.place` itself, so that it is seen what is kept.
