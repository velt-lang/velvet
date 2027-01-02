# E7: core

**Folder:** `packages/native` (after E6 is merged). **Goal:** what every component needs and no component should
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
- **What is in a box that scrolls or cuts off is seen inside its border**, and its round corners there: painted, pressed,
  scrolled to, and where the bars are. The border itself is the box's. It takes room as in CSS: the box is as
  large as its style says, and its padding, its content and what is absolute in it are inside of the border.
- **`sticks: "top" | "left" | "both"`** is a style: the head of a page or a part of one, the first column of a table. It stays at
  that edge of the nearest box around it that scrolls that way, and goes along where the box it stands in ends, so that the
  next part's head takes its place. It is over its neighbours, painted and pressed, and one at both edges is over those at one.
  What is scrolled into view, and a page by a key, count what it covers. Its place is moved after the layout: scrolling lays
  nothing out for it and renders nothing, and `box()` and a screen reader are told where it is seen.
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
- `items` may be another array or the same one changed: the list keeps a copy. A row put in before a million others
  costs a few milliseconds, nearly all of it the comparing: the copy (`items.velt`), the sizes (`sums.velt`) and the
  names of rows without keys (`names.velt`) stand in pieces, of which only those around the change are touched. The
  comparing is done whenever the list's parent renders: around a very long list render nothing that changes often.
- Its handle also has `scrollBy`, for what moves by itself, and `view`: which rows are seen, how many exist, and how many
  of those seen are missing. That is counted by the places, not by what was planned, so it would show a blank row.

## Fingers: what was decided

- **A finger does what the mouse does**, by the same handlers: apps need nothing new. `e.pointerType` is `"mouse"`, `"touch"`
  or `"pen"`, as in the DOM; a pen counts as a mouse for now.
- **Lifted within 8 points** it is a press; two within 0.3 s and 40 points are a double one. **Held for 0.5 s** it is
  `onLongPress`, or `onContextMenu` where nobody hears that; lifting it then presses nothing. These numbers are in
  `touch-limits.velt`, as desktops have settings for some.
- **Beyond 8 points** the first from the inside out that takes it has it to the end: what has `onDrag…`, or what scrolls that
  way. So a row that is dragged keeps the finger, and a list of such rows needs a handle in them. What it was on hears
  `onPointerUp` with `cancelled`. What calls `e.capture()`, also in `onLongPress`, has the finger alone.
- The focus moves with a press, not when a finger comes down: scrolling a page doesn't take it from a field. Where something
  may scroll, what is under the finger looks pressed only after 0.1 s; a shorter press is seen for a moment after it.
- **When what has the focus goes**, is hidden or disabled, nobody is given it, but its place is kept: Tab goes to the first
  after that place, Shift+Tab to the last before it, in the trap or the modal layer it was in. One that is only disabled or
  hidden has the focus again when it can be used. A click elsewhere, or a focus somebody is given, ends the place. What a
  layer does as it closes comes first; a part whose next place is plain (the next row, the field) gives the focus itself.
- **The glide** is made here, as no system makes one of a finger: the speed of the last 0.1 s, of which 0.998 is left after
  each thousandth. A finger that stops it presses nothing. `onWheel` isn't told of a finger.
- Two fingers scroll by their mean. A finger hovers over nothing. It and the mouse don't mix: the first has the stage.
- **In a text field** a tap puts the caret, a second one selects the word, and one on what is selected keeps that. Moving
  scrolls the field, then what is around it. Held, it selects the word, and more words as it moves on.
- For later: `onPinch` for two fingers and trackpads; an element that says which way it is dragged, so that a slider in a list
  lets the other way scroll; a magnifier.

## Layers: what was decided (task 7)

- **`<view layer={…}>`** is all core has for them: such an element stays where it is written (its styles, providers
  and `onKey` around it are those of that place), takes no room there, and is laid out alone, painted above
  everything and hit first. Pointer events stop at it; keys go on to what it is written in.
- `Popover`, `Dialog`, `Tooltip` and `Menu` are made of that, with the parts and props of SignalX's headless
  library (`Root`, `Trigger`, `Popup`, `placement`, `onOpenChange`, …). They have no looks of their own.
- `anchorWidth="exact"` makes a popup as wide as what it is beside, as a select's list is; `"least"` lets it be wider
  when what is in it asks for that. Both stop at the window's edges. A `minWidth` or `maxWidth` of its style still holds
  with "exact", as in CSS; with "least" a `minWidth` in points is the least when it is more, and one in percent is dropped.
- `Layer.follow` gives a place that moves: `() => field.current?.caret() ?? null` is where the caret is, and null hides
  the layer. It is asked after each layout and scroll and when something moved, never while the window is at rest.
- **The place** is worked out after every layout and scroll, without a render. A popup that doesn't fit goes to
  the side with more room, then along its anchor into the window, and is never larger than the room there is.
  With less than 48 points on both sides it goes over its anchor.
- It isn't seen while its anchor is scrolled out of sight, and closes when that is gone or hidden.
- **Closing** goes from the inside out. One Escape closes one layer. A press outside closes all it is outside of,
  and is a press there too; beside a modal dialog it closes only what is open in the dialog, or else the dialog.
- When the window loses the keyboard, menus close (`Layer.fleeting`); popovers and dialogs stay.
- **The focus** goes to the first element in it (a tooltip never takes it), and back to where it was if it was
  still in there. When what has it is disabled or goes away, the popup itself has it. A popup that is scrolled out
  of sight with its anchor gets no key but Escape. The highlight of a menu's item is the focus, for keys and pointer
  alike.
- Not there: arrows on popups (they want transforms, task 8), typing to find an item, choosing from a menu with
  the button held down, and a safe triangle on the way to a menu in a menu: that one closes 0.3 s after the pointer
  came to another item.

## Text input: what was decided (task 2)

- **`<input>`** (one line) and **`<textarea>`** (any number) are core's own and have no look: `model`, or `value` and
  `onInput` (`e.text`), `placeholder`, `readOnly`, all of a `<view>`'s handlers, and in the style `caretColor`,
  `selectionColor`, `placeholderColor`. E9 builds its fields on them.
- **Its size is its box's.** A field is 160 points wide when nothing says, whatever is typed; a `<textarea>` without
  a height is as high as its lines, and scrolls when the style stops it. One line shows no bar.
- **What a key means is the system's** (`edit` events: AppKit's own bindings, the user's too). The key itself goes to
  the app's `onKey` first, from the field outwards; `e.stop()` there takes its edits and its text away too. Enter and
  Space press nothing in a field, Tab goes on (all of one line is selected then), and a key that means nothing to the
  field scrolls it, or what it is in.
- **On a Mac** copy, cut, paste, undo, redo and select all are the items of the menu Edit, which every app has: they
  come as `edit` without a key, and only while a field has the focus. Without one, Command-C is a key as any other.
- **A field shows that it has the focus** (`focus` in its style) however it got it: the keys go there from now on.
- **Each paragraph is a layout of its own**, made when it is seen. A key costs one of them, plus one copy of the
  text for the model. Heights not seen yet are guessed, as a list's rows are; up to 64 paragraphs are all known.
- **The caret comes into view** with each key and edit. After a change by the program only when it was in view before:
  who scrolled up in a log stays there while lines come.
- **Undo** goes back by runs of typing or of deleting, which end where the caret is moved. What the program makes of
  the typing (a model that turns it into capitals) is part of that step. Any other change by the program can't be
  undone, and nothing before it: it isn't what the user knew.
- **An input method** is told the caret's place and up to 1,000 characters to each side. What is being composed isn't
  in the model until it is done; when the focus goes, or a click or an edit comes, it stays as it is.
- **Pasting asks and gets an answer later**; that is dropped when anything was typed or moved in between.
- **`type="password"`** shows a dot for each letter. It can be selected and pasted into, not copied or cut, and what Control-K
  took there no other field can bring back. It is all one word, so that no jump tells where a space is. Input methods are
  told where the caret is, and none of the text. The program shows it by `type="text"`. Its
  `Says.secret` is for what reads the screen aloud: how many letters there are may be told, never which.
- **For later: a secure flag in `setTextInput`**, for such a field while it has the focus and no longer. Without it an
  input method sees what is composed with it, may show that in its list and may learn it, and on a Mac other programs
  can read the keys. On macOS `EnableSecureEventInput`, and its end when the focus goes; on Windows an input scope for
  passwords; on Wayland the content purpose "password"; on X11 no input method for such a field.
- **`maxLength`** counts letters as a person does. Too much is cut at the end of a letter, of a paste and of a word that
  was composed: that one is whole until it is done. A program's text may be longer; then one can only delete.
- Not there: dragging a selection elsewhere, a context menu, checking the spelling,
  text of several looks (E9 or later).

## Fingers in a text field: the menu and the handles

A tap puts the caret, a second one or a held finger selects the word, moving scrolls. With the handles a finger changes
the selection's ends, with the menu it cuts, copies and pastes. The mouse's right button opens the same menu.

**The menu** (`editmenu.velt`, and `editing.velt` for what the fields tell it). Core has no words and no looks, so it is
a component whose parts an app (or E9) fills. One for a window, as one field has the focus; fields need nothing:

```tsx
<EditMenu.Popup style={bar}>
  <EditMenu.Item command="cut" style={item}>Cut</EditMenu.Item>
  <EditMenu.Item command="copy" style={item}>Copy</EditMenu.Item>
  <EditMenu.Item command="paste" style={item}>Paste</EditMenu.Item>
  <EditMenu.Item command="selectAll" style={item}>Select all</EditMenu.Item>
</EditMenu.Popup>
```

- It opens when a finger is lifted that was held or moved a handle, with the second tap on a word, with a tap on what is
  selected or on a handle, and with one where the caret was already; another such tap closes it. The tap that gives the
  field its focus doesn't open it. It is away while a finger scrolls or drags or what it scrolled glides on. It closes with typing, with
  each edit but "select all", with a press elsewhere, with Escape, and when the focus or the window's keyboard goes.
- An item is there when it can do something: cut and copy with a selection, cut and paste where one may write, "select
  all" while not all is. Paste is always there: whether the clipboard holds text can't be known without reading it,
  and reading may make the system ask the user. An empty one pastes nothing.
- In a password only pasting and "select all" are there, as its keys do no more.
- An item does what its key does (`Field.edit`), so undo and pasting's late answer are the same. There is no key, so an
  app's `onKey` isn't asked.
- A press in it counts as one in the field (`Layer.belongs`), so a popover that the field is in stays open.
- It never takes the focus (`Layer.focus` "none", as a tooltip), or the field would lose its selection's colour, and on
  systems that have one the keyboard on the screen would go.
- It goes above the lines that are selected and seen, else below them, the handles left free.

**The handles** (`handles.velt`) are at both ends of a selection that a finger made; the
mouse, a key and typing take them away. Each is a `<view layer>` that the field's own component writes, so they lie over
the field's border, are hit first, and belong to the popover or dialog that the field is in. They are round, 20 points wide, in `caretColor`, below their line, and
44 points around them take the finger; between two that are close the nearer one does. Where the window ends they are above
their line. A tap on what the mouse or a key selected brings them too.

- The finger keeps its distance from the end it took hold of, so that nothing jumps and the finger doesn't cover it.
- They stop one letter before each other. Beyond the field's edge it scrolls, as with the mouse.
- One whose end is scrolled away isn't seen (`inView`, with that part of the field).

**In core for it**

1. `Layer.follow: (() => Box | null) | null`: the place it goes beside, asked for after each layout and scroll; null
   hides it. `at` is a place that stays. A list of suggestions at the caret needs the same.
2. `Field.seatAt(last)`: an end of the selection in the window, or null when that isn't seen; `Field.grab(last, x, y)`,
   then `drag` as for the mouse, and `drop`; `Field.handles`, a signal: there are handles.
3. `Editing.state`, a signal of the stage for the menu: whether it shows, and what can be done in the field.

**To come:** their looks, from E9. Tests send fingers to a `Stage` and compare with the same selection made by the mouse; at random too: whatever
is dragged where, the selection is never empty and the other end stays.

**Decided**

- The right button of the mouse opens the same menu at the pointer, on every system. A press on what is selected keeps
  the selection, one elsewhere puts the caret there first, and the field has the focus. An `onContextMenu` of the field's
  own goes first, and `e.stop()` in it keeps ours away; one of what the field is in isn't asked. Without an `EditMenu` a
  field does nothing with that button.
- No handle at the caret alone: a tap puts it anywhere already.
- Not in it: a magnifier (the page painted twice), selecting in a `<text>` (core has no such selection yet), and what a
  pen does, which counts as a mouse for now. On a Mac nothing of it is seen: it has no touch screen.

## A window of its own shape, and files dropped on it

A small player that stands freely on the desktop: no frame, what is behind it seen around it, moved by its body, songs
dropped on it. All an app writes:

```tsx
import { component, rgb, run, signal, useWindow } from "velvet/native";

const Player = component(() => {
  const win = useWindow();
  const [song, plays] = [signal("Drop a song here"), signal(false)];
  return () => (
    <view
      dragsWindow
      onDrop={(e) => (song.value = e.paths[0])}
      style={{ width: 240.0, height: 240.0, radius: 120.0, background: INK, drop: { background: BLUE } }}
    >
      <view style={{ ...glow, pointerEvents: "none" }} />
      <text>{song.value}</text>
      <view onPress={() => (plays.value = !plays.value)}>
        <text>{plays.value ? "Pause" : "Play"}</text>
      </view>
      <view label="Close" onPress={() => win.close()} style={cross} />
    </view>
  );
});

await run({ width: 300.0, height: 300.0, transparent: true, alwaysOnTop: true }, () => <Player />);
```

**The names, and where they are from.** SignalX has the browser's here (`onDrop`, `onDragEnter`, `onDragLeave` in its DOM
types) and nothing for windows. Electron has a style, `app-region: drag`, Tauri an attribute, `data-tauri-drag-region`.

| | Name | From |
|---|---|---|
| Options of `run` | `transparent`, `titleBar`, `alwaysOnTop`, also `minWidth`, `minHeight`, `x`, `y` | platform's `WindowOptions` |
| The window, in a setup | `useWindow()` | as `useLater()` |
| Lets the pointer through | `style={{ pointerEvents: "none" }}` | CSS |
| Moves the window | `dragsWindow` | Tauri's idea, a word that says it |
| Files let go on it | `onDrop`, `e.paths` | the browser; Tauri's `paths` |
| Files over it | `drop: { … }` in the style, `onDragEnter`, `onDragLeave` | as `hover`; the browser |

**The window**

- `transparent: true` alone is enough: it takes `titleBar: "none"` with it. Nothing is painted behind the elements then,
  unless `background` says so. Where the system can't show what is behind (Linux without a compositor; it may change while
  the app runs), `background` is painted, or white: else it would be black.
- `useWindow().beforeClose(() => bool)` is asked when the user closes the window or quits the app; false, and it stays open, for an app
  that asks first whether something is to be saved. `close()` asks nobody.
- `useWindow()` gives a small object of core's, not platform's `Window`: `close()`, `minimize()`, `title`, `alwaysOnTop`,
  `transparent`. A window without a frame has no button of the system's, so an app must be able to close it. A stage
  without a window has one too, which only notes what it was told: so a component that uses it can be tested and
  photographed. What it gives back is what holds: Wayland lets no program stay on top, so `alwaysOnTop` stays false there.
  Nor does it take `x` and `y`.
- `titleBar: "overlay"` is for an app that draws its title bar itself. `useWindow().titleButtons` says how much of the top the
  system's buttons take: `left`, `right` and `height`, in points. Only a Mac has any there, and not in full screen. Windows and
  Linux keep their ordinary bar above the content, and all three are 0. So the bar's height is `Math.max(height, …)` with one of
  its own. Buttons that the program draws are not in it: a bar that keeps clear of them would push them inwards.

**What takes the pointer.** An app never lists it. The rule: *what one sees or can press.* An element counts if

- it paints something: a background or a gradient that isn't wholly clear, a border, an image, a text, a field, frosted
  glass, an element of the app's own (`customElement`); or
- it can be pressed: `onPress`, `onPointerDown`, `onLongPress`, `onContextMenu`, `onDrag…`, `dragsWindow`.

Other handlers don't count, as decided with the integrator: `onKey`, `onDrop`, `onHover`, `onPointerMove` and `onWheel`
often stand on the outermost element, and one of them would make the whole window solid without a word. Shadows don't
count, nor what is hidden or has no opacity.

- It counts by its box, cut off by what it is in, in steps of 4 points along round corners: a disc is a disc, and the desktop
  beside it can be clicked. One that is turned counts by the box around it, but a disc stays one, so a turning record is
  no news. The open layers count too, and all of the window under a modal one's `backdrop`. A `background` given to
  `run` is seen everywhere, so all of the window counts then.
- `pointerEvents: "none"` takes an element and all in it out, as in CSS, and `"auto"` in there takes one back in. It is a
  rule of `hit`, so it also works in an ordinary window: a glow over a button no longer keeps presses from it.
- What lies in one that counts adds nothing, so a player is a handful of parts. They are gathered after a painting, only
  in a transparent window, into an array that is kept; the window is told when they differ. A frame that changes none of
  them allocates nothing: a fire over the player is an element with `pointerEvents: "none"`.
- *A finger on a hole* goes to what is behind on X11 and Wayland, where the hole is cut out of the window's input. On
  Windows the first touch goes by where the mouse was. No Mac has a touch screen. Read from the code; nobody has tried it.

**What moves the window.** `dragsWindow` on an element: pressed on it or on something in it that doesn't take the press,
the window follows the pointer once that has gone 4 points (a finger: 8). So the element may have an `onPress` of its own.
What takes the press, from the inside out: `onPress`, `onPointerDown` with `capture()` or `stop()`, `onDrag…`, a field, what
has the focus by a click. From then on the press is the system's: core forgets it, and nobody hears a press.

**Files.** The innermost element with an `onDrop` under the pointer gets them, then what it is in, until `e.stop()`. While
they are over it, its style has `drop` (it wins over `hover`), and it hears `onDragEnter` and `onDragLeave` once each.
What the files are isn't known before they are let go. Any drop there is also a leave. The window takes files while there is an
element with `onDrop` that isn't disabled, and no longer: the system shows the pointer's sign for that. In a transparent
window they can be dropped only where it is solid.

Tests: the parts against a look at every element, for random trees, turned, cut off and scrolled; the rest by events as
the window gives them, on ghosts. No window is shown.

**Open**

- *On the Mac the solid parts don't decide about presses.* `vui_solid_at` is asked for dropped files and by the tests, not
  for the mouse, though `vui.h` says that a press beside them goes to what is behind. What the system does by itself, at
  clear places and at a glow painted there, is being tried on a real window. If it isn't enough, the window ignores the
  mouse while the pointer is over a hole (`ignoresMouseEvents`), as on Windows; then something must say when it is back.
- A double click on `dragsWindow` does nothing. On an ordinary window's own bar it would have to zoom or minimise, as the
  user set it; that is for a title bar, later.
- A box that scrolls and paints nothing isn't solid between its rows: give it a background. The same holds for a menu.
- Of two round boxes that cut off, one in the other, only the inner one's corners count.
- macOS gives a dropped file's path with an accent apart from its letter, which isn't equal to one that was typed.

**Later: a component that is given the same thing written anew**

An element compares a `style` by its content; a component's props are compared by identity, as in SignalX, so
`style={{ … }}` and `onPress={() => …}` render it again. For an element SignalX only swaps the listener's function. Measure
first, four pages of 200: plain elements, tooltips given nothing new, with an inline style, with an `onPress`. Then two
experiments, which go beyond SignalX in cost and not in how one writes:

1. A `style` prop is compared by its content where its identity differs. Against it: large styles that do differ cost more.
2. A new handler alone is put in place without a render. To solve: the component passes `props.onPress` on as a value, so
   its element holds the old function; and a prop that is a function called while rendering must still render.

## Transforms and effects: what was decided (task 8)

- Fields of a style: `translate`, `scale`, `rotate`, `origin` (as in CSS: scaled, then turned, then moved, around the
  middle), `opacity`, `blur`, `brightness`, `saturate`, and `backdropBlur`, `backdropBrightness`, `backdropSaturate`
  for what is behind the box. None of them takes a layout, and none changes how far something scrolls.
- **Where a layer begins.** A layer is a texture of its own. A part that is faded gets one only when things in it
  overlap (or while its opacity is in motion); else the fade is in the colours. `blur` always takes one, `brightness`
  and `saturate` only above 1 and only when things overlap: else they too are in the colours. Layers of one height share one texture and one pass. Glass ends the pass, copies what is behind,
  and goes on. Textures are reused, and let go when no frame has asked for them for a while.
- **At rest and in motion.** What rests and isn't turned is painted where it is shown, on whole pixels, so its text
  is as sharp as any. What changes twice within 0.1 s is in motion: it is painted once into a space of its own, and
  from then on a frame only says where that is (a "patch": no layout, no painting, no upload of what is in it).
  0.1 s after the last change it is painted once more, at rest.
- Hits, the pointer's place in an element, focus rings, `box()`, bars and `scrollIntoView` go by where a thing is
  shown. `clip` with a `radius` cuts round corners, in the picture and for the pointer.
- **Glass for who wants less transparency, or more contrast** (the system's settings): a plain surface, in every app and by itself. Nothing behind it is
  blurred or seen; its own colour is laid on the nearest full background around it, a gradient's middle colour too. Where there is none, as over a game's
  picture, it is black under light letters and white under dark ones. So it is too where the letters in it couldn't be read on that ground: glass
  over a photograph in a white page has white ones. An app that draws glass of its own asks `useWindow().lessTransparency`. It costs
  nothing while neither is wanted. Others leave it to each app or page (SwiftUI's
  [`accessibilityReduceTransparency`](https://developer.apple.com/documentation/swiftui/environmentvalues/accessibilityreducetransparency), a page's
  [`prefers-reduced-transparency`](https://developer.mozilla.org/en-US/docs/Web/CSS/@media/prefers-reduced-transparency)), while a system's own glass goes
  plain by itself: as ours is the system's here, so does it.

![The motion demo on a phone, three times as it is and as it is without transparency: the sheet and the strips below are dark and plain then](../images/contrast/plain-glass.png)
- For later: where two turned edges touch, a thin light seam can be seen, as each is smoothed by itself.

## Motion: what was decided (task 5)

```tsx
<view style={{ background: GREY, transition: {}, hover: { background: BLUE, scale: 1.05 } }} />
<view style={{ transition: [{ properties: ["opacity"], duration: 0.2 }, { response: 0.4, damping: 0.7 }] }} />
{rows.map((r) => <Row key={r.id} style={{ glide: true, enter: { opacity: 0.0 }, leave: { opacity: 0.0 } }} />)}

const x = spring(0);                       // in a component's setup
<view style={{ translate: { x } }}         // the spring itself: no render at all
  onDrag={(e) => { x.value = e.deltaX; }}  // follows the finger
  onDragEnd={() => x.to(0)} />             // goes on with its speed
```

- SignalX has nothing for motion; the names are CSS's where it has one. A motion is a spring (`response`: about how
  long it takes, `damping`: 1 doesn't go too far) unless it has a `duration` or a `curve`. A place follows from the
  time alone, not from how many frames there were. Turned round halfway, a spring goes on with its speed, and a
  curve does too (its speed fades out over the new one).
- `enter` is for what comes after the first frame. What leaves has ended for the program at once (its component, its
  handlers, its `ref`), and can't be pressed or focused; only its picture stays. Its room closes by a margin that
  grows below zero, or, when those beside it have `glide`, at once, and they glide.
- `glide` is a transform: the layout runs once, and each goes from where it was. Not when the window's size changed
  it, and not for what a motion itself moves.
- The first frame of a motion finds it at most 34 ms on its way, however long that frame took to make.
- Less motion (the OS's setting, `app.lessMotion`, event `lessMotion`): things are where they go at once; only
  opacity and colours fade, in 0.15 s. No app has to ask.
- Frames are for the time the display says it will show them. Nothing in motion: no frame.
- What enters makes room bit by bit, by a margin that begins below zero. Not when it is absolute, beside `glide`, or
  in something that is new itself: a panel would slide in its dialog. The rows of a `List` neither enter nor leave.
- A frame costs what changes in it: a place or a fade a number in the scene; a box's one colour (`background`,
  `borderColor`) that colour in what was painted; lengths, a border's width too, take a layout, and all else a painting.
- Not there: a `Spring` in a field that takes a layout, gradients and font sizes on their way, `enter` and `leave`
  for `use:show`.
