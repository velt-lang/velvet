# E7: core

**Folder:** `packages/core` (after E6 is merged). **Goal:** what every component needs and no component should
write itself. **Done when:** a list of 100,000 rows scrolls at the display's rate, everything on screen can be
reached and used by keyboard, and motion never stutters.

| Task | What | Test |
|---|---|---|
| 0 (integrator) Style | The fields E3, E4 and E5 can already do: gradients, a radius a corner, a border a side, several shadows, images; wrap, reverse, order, basis, aspect ratio, baseline, auto margins; spans inside a `<text>`, alignment, a most number of lines, decorations. | Goldens; a test that `sameStyle` knows every field |
| 1 (a) States | `style={{ hover: {…}, pressed: {…}, focus: {…}, disabled: {…} }}` without a signal or a render; themes switched at run time. | Pictures by state; no render counted |
| 2 (a) Focus, keys | Tab order, focus rings for keyboard use only, focus kept inside a dialog, key maps with names and scopes (`"cmd+k"`), text input for editors (`setTextInput`). | Events sent for tests |
| 3 (b) Pointer | Capture, drag, double and long press, wheel, cursor, hit test in painting order with clips and round corners. | The same |
| 4 (b) Scrolling | Wheel and trackpad with the OS's own momentum, overscroll, bars, `scrollIntoView`, nested scrolling. A scroll moves pictures: no layout, no render. | Counts of layouts and renders: 0 |
| 5 (c) Motion | Springs and curves on any number or colour, `style` transitions, entering and leaving elements, layout changes that glide. Off when the OS asks for less motion. | A clock of the test's own; interrupted halfway without a jump |
| 6 (c) Virtual lists | 100,000 rows of unknown heights: only what is seen exists, no jump when heights become known, scroll to a row. | Rows alive; random heights and jumps |
| 7 (d) Layers | Menus, tooltips, dialogs above everything, placed beside an element and kept on the screen. | Pictures at every edge |
| 8 (d) Transforms, effects | Move, turn, scale, opacity of a whole part, blur behind it. | Goldens; hits land where they are seen |

## Budget (release, quiet Mac)

| | Goal |
|---|---|
| A scrolled frame of 100,000 rows, CPU | 2 ms |
| 200 elements in motion, CPU a frame | 1 ms |
| A hover, from event to scene | 0.1 ms |
| Nothing moves | no frame |

## Pointer, scrolling, lists: what was decided (tasks 3, 4, 6)

- A press is none any more once the pointer has moved 4 points with something to drag there, after a long press
  (0.5 s) that somebody heard, or when what is pressed scrolls.
- **`scroll: "x" | "y" | "both"`** is a style. Unlike in CSS nothing in it shrinks along that axis: here every
  view is a flex column whose children shrink, so rows with a height would collapse to fit, and never scroll.
  How far it goes counts absolute elements and what reaches out of what is in it, up to where that is cut off.
- Speed and glide are the OS's events. Made here is only what happens beyond an end: a twentieth of the pull,
  and the swing back, with WebKit's numbers. Bars are the overlay kind, whatever the system's setting is.
- Keys, `scrollTo` and `scrollToIndex` go there at once. Motion on the way is task 5's.
- What is seen stays in place when something before it changes (CSS's scroll anchoring), except at the very start.
- **`List`** has the names of SignalX's own list for phones (`items`, `renderItem`, `keyExtractor`,
  `estimatedItemSize`, `onEndReached`, `slots.header`, `footer`, `empty`), and `stickToBottom` for chats and logs.
  A row's height is known once it was seen; until then it counts as the mean of the others. Which rows exist is
  worked out after each layout and laid out again in the same frame, so there are no blank rows. The rows a few
  beyond those seen are made ahead; after a jump they wait for the next frame.
- What a list holds in place is a row; in a header or footer with no row in sight, that. When the row is gone the
  nearest one left stands in for it, the next before the last. With none left it is at the start again.
- `items` may be another array or the same one changed: the list keeps a copy. For 100,000 items that costs
  nothing that can be measured beside the change itself.

## Layers: what was decided (task 7)

- **`<view layer={…}>`** is all core has for them: such an element stays where it is written (its styles, providers
  and `onKey` around it are those of that place), takes no room there, and is laid out alone, painted above
  everything and hit first. Pointer events stop at it; keys go on to what it is written in.
- `Popover`, `Dialog`, `Tooltip` and `Menu` are made of that, with the parts and props of SignalX's headless
  library (`Root`, `Trigger`, `Popup`, `placement`, `onOpenChange`, …). They have no looks of their own.
- **The place** is worked out after every layout and scroll, without a render. A popup that doesn't fit goes to
  the side with more room, then along its anchor into the window, and is never larger than the room there is.
  With less than 48 points on both sides it goes over its anchor.
- It isn't seen while its anchor is scrolled out of sight, and closes when that is gone or hidden.
- **Closing** goes from the inside out. One Escape closes one layer. A press outside closes all it is outside of,
  and is a press there too; beside a modal dialog it closes only what is open in the dialog, or else the dialog.
- **The focus** goes to the first element in it (a tooltip never takes it), and back to where it was if it was
  still in there. The highlight of a menu's item is the focus, for keys and pointer alike.
- Not there: arrows on popups (they want transforms, task 8), typing to find an item, choosing from a menu with
  the button held down, and a safe triangle on the way to a menu in a menu: that one closes after 0.3 s instead.
