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
