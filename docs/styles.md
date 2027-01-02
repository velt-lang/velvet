<!-- Made by scripts/lists.pl out of the code's own comments. Change those, and run it. -->

# A window's tags, styles and events

What `<view>`, `<text>`, `<input>` and `<textarea>` of [`velvet/native`](../packages/native/README.md) can have, each with what its type says and what the code says of it. The kit's components
are in [a list of their own](kit.md). To see most of this at work: [the gallery](../apps/gallery), `velt run` in its folder in a checkout.

- **A number of points** is written with a point in it, `12.0`; `i32` and `i64` are whole numbers, `2`.
- **A colour** is `rgb(0x3355aa)`, or one of the theme's.
- **What isn't said of a field here** is said of the one above it, or is what CSS means by that name.

What the types' words stand for:

- `AutoComplete`: `"current-password" | "new-password" | "one-time-code"`
- `Cursor`: `"default" | "pointer" | "text" | "crosshair" | "grab" | "grabbing" | "ew-resize" | "ns-resize" | "nwse-resize" | "nesw-resize" | "not-allowed" | "copy" | "context-menu"`
- `EnterKeyHint`: `"go" | "search" | "send" | "next" | "done"`
- `Fit`: `"fill" | "contain" | "cover" | "none" | "scale-down"`
- `InputMode`: `"text" | "decimal" | "numeric" | "tel" | "search" | "email" | "url"`
- `InputType`: `"text" | "password" | "email" | "url" | "tel" | "search" | "number"`
- `Length`: `f64 | string`
- `Margin`: `f64 | "auto"`
- `Movable`: `"translate" | "scale" | "rotate" | "opacity" | "blur" | "brightness" | "saturate" | "backdropBlur" | "backdropBrightness" | "backdropSaturate" | "background" | "borderColor" | "color" | "tint" | "radius" | "borderWidth" | "shadow" | "width" | "height" | "minWidth" | "minHeight" | "maxWidth" | "maxHeight" | "basis" | "left" | "top" | "right" | "bottom" | "padding" | "margin" | "gap" | "grow"`
- `PointerType`: `"mouse" | "touch" | "pen"`
- `Sticks`: `"top" | "left" | "both"`

## Styles

`style={{ padding: 12.0, hover: { background: rgb(0xeeeeee) } }}`.

| | Takes | |
|---|---|---|
| `direction` | `"row" \| "column" \| "row-reverse" \| "column-reverse"` |  |
| `wrap` | `bool \| "reverse"` | Children that don't fit go on in another line; "reverse": lines from the other end. |
| `justify` | `"start" \| "center" \| "end" \| "between" \| "around" \| "evenly"` |  |
| `align` | `"stretch" \| "start" \| "center" \| "end" \| "baseline"` |  |
| `alignSelf` | `"stretch" \| "start" \| "center" \| "end" \| "baseline"` |  |
| `alignContent` | `"stretch" \| "start" \| "center" \| "end" \| "between" \| "around" \| "evenly"` | Where the lines of a wrapping element go. |
| `gap` | `f64` |  |
| `rowGap` | `f64` | These two win over `gap`. |
| `columnGap` | `f64` |  |
| `columns` | `Tracks` | These three make it a grid: its children go to cells of columns and rows, one after the other, and `direction` and `wrap` count for nothing. A side bar and the rest: `[220.0, minmax(0.0, fr(1.0))]`; cards that fill the width: `autoFill(240.0, fr(1.0))`. `align` is up and down in the cells; `justify` and `alignContent` say where the columns and rows go when they leave room, and "auto" ones take that when they say nothing. |
| `rows` | `Tracks` |  |
| `flow` | `"row" \| "column" \| "stack"` | "column": they fill a column, then the next one. "stack": they lie over each other in the first cell. |
| `autoColumns` | `Track` | The columns and rows that no list has: as many as the children need, "auto" when not said. |
| `autoRows` | `Track` |  |
| `justifyItems` | `"stretch" \| "start" \| "center" \| "end"` | Where the children go across in their cells; one of them by itself with `justifySelf`. |
| `column` | `i32` | The column and the row of its parent's grid it begins in, from 1; where there is room when not said. -1 is the last one of the grid's list and -2 the one before it (CSS counts the lines between them, where -1 is the end of the last one). Several in one cell lie over each other. An absolute one goes by its insets and is in no cell. |
| `row` | `i32` |  |
| `columnSpan` | `i32 \| "all"` | How many it goes over; "all": to the last one of the grid's list. |
| `rowSpan` | `i32 \| "all"` |  |
| `justifySelf` | `"stretch" \| "start" \| "center" \| "end"` |  |
| `order` | `i32` | Its place among its siblings: lower first, then as written. |
| `grow` | `f64` |  |
| `shrink` | `f64` | How much of what is missing it gives up; 1 when not set, as in CSS. |
| `basis` | `Length` | Its size along its parent's direction before it grows or shrinks; "content": as its content. |
| `width` | `Length` |  |
| `height` | `Length` |  |
| `minWidth` | `Length` |  |
| `minHeight` | `Length` |  |
| `maxWidth` | `Length` |  |
| `maxHeight` | `Length` |  |
| `aspect` | `f64` | Width over height, for the one that nothing else decides. |
| `padding` | `f64` | All sides; `paddingX` and `paddingY` win over it, and a single side over those. |
| `paddingX` | `f64` |  |
| `paddingY` | `f64` |  |
| `paddingTop` | `f64` |  |
| `paddingRight` | `f64` |  |
| `paddingBottom` | `f64` |  |
| `paddingLeft` | `f64` |  |
| `margin` | `Margin` | As the paddings; "auto" takes the room that is left. |
| `marginX` | `Margin` |  |
| `marginY` | `Margin` |  |
| `marginTop` | `Margin` |  |
| `marginRight` | `Margin` |  |
| `marginBottom` | `Margin` |  |
| `marginLeft` | `Margin` |  |
| `position` | `"absolute"` |  |
| `left` | `Length` |  |
| `top` | `Length` |  |
| `right` | `Length` |  |
| `bottom` | `Length` |  |
| `clip` | `bool` | What doesn't fit is cut off. |
| `scroll` | `"x" \| "y" \| "both"` | What doesn't fit is cut off, and can be scrolled to: right and left, up and down, or both. It needs a size of its own or a parent that gives it one, else it is as large as what is in it. Along this axis nothing in it shrinks. |
| `sticks` | `Sticks` | It stays in sight at that edge, or at both, of the nearest box around it that scrolls that way, for as long as what it is in is there: the head of a page, the first column of a table. It is over its neighbours, and one at both edges is over those at one. What is scrolled into view doesn't end up under it. |
| `background` | `Color` |  |
| `gradient` | `Gradient` | Over the background, inside the border. |
| `image` | `Image` | Over both, in the box's round corners. One with a side over 256 pixels says by `again` how to have it back after the graphics card was lost. |
| `fit` | `Fit` | How the image fills the box: "cover" when not set. |
| `tint` | `Color` | The colour of all the image, whose alpha alone is used: for icons. |
| `radius` | `f64 \| Corners` |  |
| `borderWidth` | `f64 \| Sides` | Inside the box, around its padding, as in CSS. |
| `borderColor` | `Color \| SideColors` |  |
| `borderStyle` | `"solid" \| "dashed"` |  |
| `shadow` | `Shadow \| Shadow[]` | Of several, the first is on top. |
| `opacity` | `f64 \| Spring` | Of all of it at once: what lies over each other in it doesn't shine through. 1 when not set. |
| `translate` | `Offset` | From here to `origin`: where it is shown, though it is laid out as if it stood still. What is pressed there is pressed. As CSS has them: first made larger, then turned (clockwise, in degrees), both around `origin`, then moved. Shares are of its own size. |
| `scale` | `f64 \| Spring \| { x?: f64 \| Spring; y?: f64 \| Spring }` |  |
| `rotate` | `f64 \| Spring` |  |
| `origin` | `Offset` | Its middle when not set: `{ x: "50%", y: "50%" }`. |
| `blur` | `f64 \| Spring` | All of it, as CSS's filters: the blur in points, the others 1 when not set. |
| `brightness` | `f64 \| Spring` |  |
| `saturate` | `f64 \| Spring` |  |
| `backdropBlur` | `f64 \| Spring` | What is behind it, seen through its box: frosted glass. It takes a background that lets it through. |
| `backdropBrightness` | `f64 \| Spring` |  |
| `backdropSaturate` | `f64 \| Spring` |  |
| `transition` | `Transition \| Transition[]` | What changes takes its time: how, for all that can, or a list for this and that. `{}` is a spring that suits most. No render follows from it, and a change halfway goes on from where it is, as fast as it is. |
| `enter` | `Style` | What else it is at first when it appears, and at last (`leave`) when it is taken away: it stays until it is that. Those beside it make room bit by bit, and take it back so. Not so when it is absolute, when they have `glide` (they go to their places by that), or when what it is in is new too: then it has its room at once. The rows of a `List` neither enter nor leave, as they come and go with scrolling. |
| `leave` | `Style` |  |
| `glide` | `bool \| Motion` | When its place among the others changes it goes there, instead of being there. |
| `color` | `Color` | From here to `textWrap`: inherited by the text inside. |
| `fontSize` | `f64` |  |
| `fontWeight` | `i32` |  |
| `fontFamily` | `string` |  |
| `language` | `string` | Of the text, as "en" or "zh-Hant": how its signs look and where its lines may end; the user's when not set. |
| `italic` | `bool` |  |
| `letterSpacing` | `f64` | Points more after each letter. |
| `lineHeight` | `f64` | Times the font's size; the font's own when not set. |
| `textAlign` | `"start" \| "center" \| "end" \| "left" \| "right" \| "justify"` | "start" is where the text's direction begins. |
| `textWrap` | `"wrap" \| "nowrap"` | "nowrap": only a newline ends a line. |
| `underline` | `bool` |  |
| `strikethrough` | `bool` |  |
| `textSizeMost` | `f64` | The most that the person's text size makes of the text in it, as a factor: 1.5 lets it grow by half and no further. Of its own least height too. Without it text follows the person's setting in full, which is what they asked for. |
| `leastAsWritten` | `bool` | Its `minHeight` is as written where the person wants larger text; the text in it grows all the same. For what is made from sizes that grew already, as a kit's controls are from their theme. |
| `maxLines` | `i32` | Of a text: the last line allowed ends in "…" when there is more. |
| `cursor` | `Cursor` | The pointer's shape over it and what is in it, by CSS's names. |
| `pointerEvents` | `"auto" \| "none"` | "none": the pointer goes through it to what is behind, also in a finger's and a wheel's hands, and through all in it that isn't "auto" again. The keyboard still reaches it. A layer begins anew, wherever it is written. |
| `caretColor` | `Color` | Of `<input>` and `<textarea>`: the caret (as the text when not said), what is behind selected text. |
| `selectionColor` | `Color` |  |
| `placeholderColor` | `Color` | And its `placeholder`: a paler text's when not said. |
| `hover` | `Style` | What else it is while the pointer is over it or something in it: no signal and no render needed. |
| `drop` | `Style` | While files of another program are over it that it, or what it is in, takes (`onDrop`): wins over `hover`. |
| `pressed` | `Style` | While the button is down on it and the pointer still there: wins over `hover`. |
| `focus` | `Style` | While it has the focus and the keyboard brought it there, or it is a text field: wins over both. |
| `disabled` | `Style` | While it is `disabled`: then the others don't count. States in a state count for nothing. |

### What moves from one value to the next

`transition: {}` in a style is a spring that suits most; or it says how:

| | Takes | |
|---|---|---|
| `response` | `f64` |  |
| `damping` | `f64` |  |
| `duration` | `f64` |  |
| `curve` | `Curve` |  |
| `delay` | `f64` |  |
| `properties` | `Movable[]` | All that can move when not said. |

## What every tag can have

| | Takes | |
|---|---|---|
| `style` | `Style` |  |
| `hidden` | `bool` | Not painted; it keeps its room. |
| `use:show` | `bool` | False: neither painted nor given room, but still there with all its state. For what often comes and goes; else `{open && <Panel />}`. |
| `ref` | `Ref<UiElement>` | Names the element while it is there. A function can't be told from a handler: `ref()` only. |
| `role` | `string` | For assistive technology: what it is ("button"). |
| `label` | `string` | For assistive technology: its name when its text doesn't say. In what is one thing, as a button or whatever can be pressed, it stands in place of all the text there, which isn't told then: a card that is pressed needs none, or all. |
| `labelledBy` | `Ref<UiElement> \| Ref<UiElement>[]` | For assistive technology: what is its name, or says more of it, stands there: the `ref` of that, or of several. |
| `describedBy` | `Ref<UiElement> \| Ref<UiElement>[]` |  |
| `readIn` | `Ref<UiElement> \| null` | For assistive technology and for Tab: it is read first in the element with that `ref`, and not where it is written. For a bar that lies over its page and so stands behind it in the tree. Of several in one the order is that of the tree. While that element isn't there or can't be come to, or is in another dialog or trap of Tab, it is read where it is written. What is painted stays as it is. |
| `description` | `string` | For assistive technology: more than the name, a hint, where it isn't written anywhere. |
| `live` | `"off" \| "polite" \| "assertive"` | For assistive technology: what appears or changes in it is spoken by itself, after what is being said ("polite") or at once. The roles "status", "log" and "alert" are so without it. |
| `keyShortcuts` | `string` | For assistive technology: the keys that do the same as it, as `keys` takes them: "mod+c". They aren't shown, nor bound. |
| `silent` | `bool` | For the eye only: assistive technology is told neither of it nor of what is in it. |
| `popup` | `"menu" \| "listbox" \| "dialog" \| "tree" \| "grid"` | For assistive technology: what it opens. Whether that is open says `expanded`. |
| `activeItem` | `Ref<UiElement> \| null` | For assistive technology, while the focus stays here: the item in question, in the list of a combobox say. When another one is, give that one's `ref`, or move this `ref` there. Without one there, or for null, it is none. |
| `inputMode` | `InputMode` | HTML's `inputmode` and `enterkeyhint` on anything one types into: an element that takes the focus and hears `onText`, as the box around a date's parts, gets the keyboard on the screen with these keys. What is typed comes by `onText`, that keyboard's delete and return as the keys Backspace and Enter by `onKey`. (A field has them on `<input>`.) Made for digits and plain letters: a keyboard that is told of no text has no row of its own for a mail address or a link. |
| `enterKeyHint` | `EnterKeyHint` |  |
| `level` | `i64` | For assistive technology: how deep it is, from 1: a heading, a row of a tree. |
| `count` | `i64` | For assistive technology: how many are in it, also those that don't exist as they aren't seen. A list's items, a table's rows, a row's columns. |
| `index` | `i64` | For assistive technology: which of them it is, from 0. |
| `sorted` | `"ascending" \| "descending" \| null` | For assistive technology, on a column's head: the table is sorted by it. |
| `orientation` | `"horizontal" \| "vertical" \| null` | For assistive technology: the way it lies, where that isn't what its role has by itself. A slider, a row of tabs and a separator lie, a list and a menu stand. |
| `multiple` | `bool` | For assistive technology: several of what is in it may be chosen at once. |

## `<view>`, `<input>` and `<textarea>`

| | Takes | |
|---|---|---|
| `onPress` | `Handler` | The main button went down and up on it, or Enter or Space did with the focus on it. |
| `href` | `string` | It is a link, and a press goes there: "https://…", "http://…" and "mailto:…" in the user's browser or mail program, and what begins with one "/" in the app itself: to that page of the router around it, or else of `useWindow().history`, where going back is the app's to say (no key and no finger does it by itself). Any other address is none (`linkKind`), so it may come from outside. Readers hear "link", and the focus comes to it, as to all that can be pressed. An `onPress` beside it is called first, and `e.stop()` in it keeps the user here. |
| `onHover` | `Handler` | The pointer came in or left (`e.inside`). |
| `onPointerDown` | `Handler` | Any button; `e.capture()` keeps the pointer until it is up again. |
| `onPointerMove` | `Handler` |  |
| `onPointerUp` | `Handler` |  |
| `onPointerEnter` | `Handler` |  |
| `onPointerLeave` | `Handler` |  |
| `onDragStart` | `Handler` | The main button is down and the pointer has moved a few points: then it is no press. `onDrag` comes with each move, the first too, and it and the end get `e.deltaX`, `e.deltaY` from where the button went down. |
| `onDrag` | `Handler` |  |
| `onDragEnd` | `Handler` |  |
| `dragFrom` | `"scroll" \| "scrollEnd"` | For a finger on something that scrolls and is in what is dragged, as in a sheet: which of the two has it. When not said, what scrolls has it for the whole touch, if it can go that way at all. "scrollEnd": once it is at its end, and the finger goes on, the same touch drags from there (`e.deltaX`, `e.deltaY` count from that place). "scroll": the drag comes first. `e.release()` gives the finger back to what scrolls: it may come from any side, also from a row that scrolled across, and who wants one of them lets the others go with the first move. |
| `dragsWindow` | `bool` | Dragged by it the window moves, as by a title bar: for one that has none. Not where something in it takes the press: what has `onPress`, `onDrag` or the focus by a click, a text field, or an `onPointerDown` that stops or captures it. |
| `onDrop` | `Handler` | Files of another program were let go on it (`e.paths`): the innermost that has it, then those around it until `e.stop()`. The window takes files only while something in it has this and isn't disabled. |
| `onDragEnter` | `Handler` | Such files came over it or something in it, and are gone again or let go; the style's `drop` shows the same. |
| `onDragLeave` | `Handler` |  |
| `onLongPress` | `Handler` | The main button is held for half a second: then it is no press. |
| `onContextMenu` | `Handler` | The right button went down (or the main one with Control, on a Mac). |
| `onWheel` | `Handler` | A wheel or trackpad over it or something in it, before anything scrolls: `e.stop()` keeps it from that. |
| `onScroll` | `Handler` | It scrolled (`e.scrollTop`): once a frame at most, and what this changes is in that frame. |
| `onKey` | `Handler` |  |
| `onText` | `Handler` | Text was typed (`e.text`) with the focus on it or in it, and not in an `<input>`: that has it for itself. |
| `onFocus` | `Handler` |  |
| `onBlur` | `Handler` |  |
| `onSetValue` | `Handler` | For assistive technology, called by nothing else. `onSetValue`: the user wants the number `e.value`, which is between `min` and `max`: do what a key does that ends there. `onToggle`: what is `expanded` is to be closed, or opened; without it that is `onPress`. It is called only when it isn't so yet. |
| `onToggle` | `Handler` |  |
| `actions` | `Named[]` | For assistive technology: what else can be done with it, by name. For what otherwise only dragging does: `actions={[{ label: "Move up", onPress: () => up() }]}`. (As it stands: a function that has a name can't be given there, docs/velt-gaps.md.) |
| `onFocusIn` | `Handler` | The focus came to it or something in it, or left that; from one to another in it: both. |
| `onFocusOut` | `Handler` |  |
| `focusable` | `bool` | Tab and a click give it the focus; what has `onPress` does so anyway, unless this is false. |
| `autoFocus` | `bool` | Takes the focus when it appears. |
| `focusTrap` | `bool` | Tab goes round in it, and starts in it: for a dialog. |
| `layer` | `Layer` | It shows above everything, and takes no room here: see `Layer`. |
| `disabled` | `bool` | It and what is in it can't be used: none of their handlers is called, but for the end of what they heard the beginning of (`onPointerLeave`, `onHover`, `onBlur`, `onFocusOut`). |
| `checked` | `bool \| "mixed" \| null` | For assistive technology, beside `role` and `label` (`Says`): none of it changes how it looks. |
| `expanded` | `bool \| null` |  |
| `selected` | `bool \| null` |  |
| `busy` | `bool \| null` |  |
| `invalid` | `bool \| null` |  |
| `required` | `bool \| null` |  |
| `stateText` | `string` | The app's own words, in the user's language, for those of its states that a phone's reader has no sign of its own for: "required", "not valid", "working". Where a system says such a state itself, it says that and not this. |
| `readOnly` | `bool` | It can be looked at and has the focus, but nobody changes it: that is up to what it is made of. |

## `<view>` as a slider or a progress bar

| | Takes | |
|---|---|---|
| `value` | `f64` |  |
| `min` | `f64` |  |
| `max` | `f64` |  |
| `valueText` | `string` |  |

## `<input>` and `<textarea>`

| | Takes | |
|---|---|---|
| `model` | `() => string` | `model={() => form.name}`: shows it, and writes there what is typed. A component passes its own on as `model={() => props.model.value}`: `props.model` as it is can't stand here (docs/velt-gaps.md). |
| `value` | `string` | Without a `model`: the text, at first and whenever this is another one. |
| `onInput` | `Handler` | It changed, and `e.text` is all of it. |
| `valueNow` | `f64` | For assistive technology, where the text is a number (`role="spinbutton"`): which one, and between which. `value` is the text already. |
| `min` | `f64` |  |
| `max` | `f64` |  |
| `placeholder` | `string` | Shown while there is no text. |
| `readOnly` | `bool` | It can be selected and copied, not changed. |
| `maxLength` | `i64` | So many letters may be typed, as a person counts them: an emoji is one, a newline too. What is pasted is cut there. What the program writes isn't, and may be longer. |

And `<input>` alone. One line. "password": a dot is seen for each letter, nothing of it goes to the clipboard or to another field, and all of it is one word. The system's input method is told nothing of what is there, but it sees what is composed with it, as it makes that itself: it may show it in its list, and learn it.

| | Takes | |
|---|---|---|
| `type` | `InputType` |  |
| `inputMode` | `InputMode` |  |
| `autoComplete` | `AutoComplete` |  |
| `enterKeyHint` | `EnterKeyHint` |  |

## What a handler is given

`onPress={(e) => …}`: which of these mean something depends on the handler.

| | Takes | |
|---|---|---|
| `x` | `f64` | Where, in points from the window's top left corner. |
| `y` | `f64` |  |
| `offsetX` | `f64` | The same from the top left corner of the element whose handler is called. |
| `offsetY` | `f64` |  |
| `mods` | `i32` | `Mods` held. |
| `pointerType` | `PointerType` | Of the pointer's events, `onPress` and `onLongPress`: a finger is "touch". It hovers over nothing, and what it does is the main button's. |
| `button` | `i32` | `onPointerDown`, `onPointerUp`: a `PointerButton`. |
| `clicks` | `i32` | `onPointerDown`, `onPointerUp`, `onPress`: 2 for a double click. A press by a key has 0, and so has a finger that is lifted after it went too far for a tap, or was held. |
| `deltaX` | `f64` | `onDragStart`, `onDrag`, `onDragEnd`: how far the pointer is from where the button went down. `onWheel`: how far to scroll, more than 0 to the right and down. |
| `deltaY` | `f64` |  |
| `precise` | `bool` | `onWheel`: a trackpad's, by the point; a wheel goes in steps. |
| `scrollLeft` | `f64` | `onScroll`: how much of the content is before the box. |
| `scrollTop` | `f64` |  |
| `cancelled` | `bool` | `onDragEnd`, `onPointerUp`: Escape ended it, or a finger that scrolls from now on, or that the system took: what was dragged goes back. Or it was disabled meanwhile: then it stays as it is. |
| `key` | `i32` | `onKey`: the `Key`, which is its place on the keyboard, and whether it is held down. For games: W, A, S and D. |
| `repeat` | `bool` |  |
| `letter` | `string` | `onKey`: what the user's keyboard has printed on the key, letters small: "y" in Germany for the key left of X. For shortcuts, though `keys` is simpler. Where a letter isn't Latin it is that of the place, "c" in Russia too; a character by AltGr is that; "" for keys that type nothing, as F1. |
| `text` | `string` | `onInput`: the whole text, as it is now. `onText`: what was typed. |
| `paths` | `readonly string[]` | `onDrop`: where the files are, in full, as the system writes it. macOS has an accent apart from its letter: "ü" is two characters there, and not equal to one that was typed. |
| `value` | `f64` | `onSetValue`: the number, no less than the element's `min` and no more than its `max`. |
| `inside` | `bool` | `onHover`: the pointer came in (true) or left. |
| `focusVisible` | `bool` | `onFocusIn`, `onFocusOut`: a key moved the focus there, so it shows. |
| `heard` | `bool` | Something further in was called with it already, and didn't stop it: a press on a button in a row that can be pressed is the button's, if the row says so. |
| `about` | `Place \| null` | `onFocusIn`, `onFocusOut`: what got the focus or lost it. `onPress` of something in a custom element, asked for by a screen reader: that thing, as nothing points at it. |
| `next` | `Place \| null` | `onBlur`, `onFocusOut`: what has the focus now; null: nothing in the window. |
| `stop()` | `void` | The elements around this one don't get the event, and what it would do by itself isn't done. |
| `release()` | `void` | In `onDrag`: the twin of `capture`. The drag ends here, and `onDragEnd` hears of it; a finger goes on with what scrolls under it, in the same touch. (For a mouse the drag is over.) |
| `capture()` | `void` | In `onPointerDown`: this element alone gets the pointer until that button is up again, wherever it goes, out of the window too. (A drag does so by itself.) A finger that is captured never scrolls. In `onLongPress` it is the same from there on. |
