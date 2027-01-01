# E9: Drawer, a panel that comes in from an edge (a plan)

**Folder:** `packages/kit` (`src/drawer.velt`), on `velvet/native`'s `Dialog` and `Pull`. **Status:** a plan; nothing is built.
**Stands on:** what a phone leaves free (`AppWindow.free`), `adapt` (`useWindow().narrow`, `.touch`), and `Pull`, the one class that follows a
finger (E42, `packages/native/src/pull.velt`).

**Goal:** one component by its meaning, "more of the app, beside what one is doing", that has the right form by itself: a panel at the side
of a wide window, a sheet from the bottom of a narrow one that follows the finger. **Done when:** the gallery has its page, by keyboard alone
and by a finger alone, on a desktop and on the three phones, and turning a phone while it is open loses nothing that was typed in it.

| In a wide window: a panel at the side | In a narrow one: a sheet from the bottom |
|---|---|
| ![A panel at the left of a wide window, a shade over the page](../images/drawer/wide.png) | ![A sheet from the bottom of a phone, with a bar to take it by](../images/drawer/narrow.png) |

(Sketches, made of plain boxes and the kit's controls by `apps/gallery/tools/drawer-sketch.velt`: there is no Drawer yet.)

## How it is written

```tsx
import { Drawer } from "velvet/kit";

<Drawer.Root model={() => state.filters} onClose={(why) => note(why)}>
  <Drawer.Trigger>Filters</Drawer.Trigger>
  <Drawer.Popup label="Filters">
    <Drawer.Title>Filters</Drawer.Title>
    <Filters />
    <Drawer.Footer>
      <Drawer.Close>Done</Drawer.Close>
    </Drawer.Footer>
  </Drawer.Popup>
</Drawer.Root>
```

The parts and their names are `Dialog`'s, so who knows the one knows the other: `Root`, `Trigger`, `Popup`, `Title`, `Description`, `Footer`,
`Close`. What is in `Popup` is its default slot, and **it is the same component in both forms**: when the window gets narrow, or the phone is
turned, only the popup's place and style change, nothing in it is made anew, and what was typed or scrolled stays.

| Prop of `Root` | What | When not said |
|---|---|---|
| `model`, `defaultOpen`, `onOpenChange` | open or not | closed |
| `side` | `"left"`, `"right"`, `"bottom"`: says the form firmly | `"left"` in a wide window, `"bottom"` in a narrow one |
| `stops` | for a sheet: how much of the free height it may take, each a share: `[0.5, 1.0]` is half, then all | one stop: as high as what is in it, 0.9 at most |
| `model:stop`, `defaultStop` | which stop it is at | the first |
| `modal` | nothing else can be used, and a shade lies over it | true |
| `dismissible` | a press beside it, Escape, "back" and a throw downwards close it | true |
| `onClose` | `(why)`: "escape", "outside", "back", "thrown", "closed" | |

An app whose own difference is larger than the form writes a plain `win.narrow ? <A /> : <B />`; there is no component with a slot for each
system.

## The sheet, under a finger

It is one `Pull` along the height of what is free: 0 is closed, 1 is all of it, and `stops` are its stops.

- **Where a finger takes it:** a bar at its top (44 high to touch, a short line drawn), its title, and the content itself once that is
  scrolled to its top and the finger goes on downwards: the pull begins in the middle of that touch. A finger that begins on a field or a
  button presses that.
- **Let go:** slowly, it goes to the nearer stop; thrown, to the next one that way at the least, and past it when thrown hard, so a sheet at
  its full height thrown down closes. Past its ends it gives way a little. These are `Pull`'s numbers, the same as for a page that is swiped
  back: the kit writes none of its own.
- **The shade** goes with it (`along` on its opacity), and a press on the shade closes.
- **The keyboard:** the sheet stands above it. What is free gets lower, and the pull is told its new length without a jump; the field with
  the caret is scrolled into sight inside the sheet, as in a page.
- **Covered edges:** its ground goes to the glass's lower edge, its content keeps inside of what is covered.
- **Less motion:** it follows the finger, and is at its stop at once; opened by code it is there at once.

## The panel, in a wide window

As wide as what is in it, between 280 and 400 points, 85 % of the window at most; it glides in from its side, with the shade. It doesn't
follow a finger in the first step: in a wide window a finger opens and closes it by its buttons and by the shade. (A tablet's swipe from the
edge is the router's gesture for "back", and the two would meet there.)

## Keys, focus, "back", a reader

- As `Dialog`: the focus goes into it (the first thing that takes it), Tab stays in it while it is modal, Escape
  closes, and the focus goes back to what opened it.
- The sheet's bar is a button: Enter or a space go to the next stop, and round; it says "Sheet, half open" and "Sheet, fully open". So every
  stop is reached without a finger.
- "Back" on a phone closes it before it leaves the page (`takesBack`, as a dialog).
- A reader hears a dialog with its label; the shade is not told.

## How others do it

From their documentation, not their source.

| Who | What they do | We |
|---|---|---|
| [Material](https://m3.material.io/components/bottom-sheets/overview) | bottom sheets on a phone, [side sheets](https://m3.material.io/components/side-sheets/overview) in a wide window, as two components; a drag handle; modal and standard kinds | take the two forms and the handle; **one** component that chooses, as the content is the same |
| [Apple](https://developer.apple.com/design/human-interface-guidelines/sheets) | a sheet rests at detents (medium, large, or [the app's own](https://developer.apple.com/documentation/uikit/uisheetpresentationcontroller)); scrolling inside it grows it first; a grabber | take stops as a list of shares, and scrolling that hands over to the pull at the top |
| [Flutter](https://api.flutter.dev/flutter/widgets/DraggableScrollableSheet-class.html) | `DraggableScrollableSheet` with `snapSizes`, least and most size as shares; [`showModalBottomSheet`](https://api.flutter.dev/flutter/material/showModalBottomSheet.html) is a call, not a tag | take shares; otherwise: it is a tag with a model, as our dialogs are |
| [The web's pattern](https://www.w3.org/WAI/ARIA/apg/patterns/dialog-modal/) | a modal dialog: focus inside, Escape, back to the opener | take it, by standing on `Dialog` |

## Steps

| Step | What | Shows |
|---|---|---|
| 1 | `Drawer` as a panel at a side and as a sheet at the bottom, chosen by `narrow`, opened and closed by buttons, keys, the shade and "back"; no finger follows yet | tests on a stage and with `PhoneStage`: the form, the focus, that turning keeps what was typed |
| 2 | The sheet follows a finger by `Pull`: the bar, stops, throwing, the shade with it, the keyboard's length | played touches with `PhoneStage`; nothing drawn twice |
| 3 | Scrolling that hands over to the pull, and back | a long list in a sheet |
| 4 | The gallery's page, pictures of both forms, light and dark; measured with `apps/gallery/tools/fingers.velt` | a try on a phone |

## Open

1. The name: `Drawer` for both forms, or `Sheet` too as a second name for `side="bottom"`?
2. Should a `Select`'s list and a `Menu` become a sheet in a narrow window by the same way? The plan says: later, and each by itself.
3. A panel that stays open beside the page and takes room (not modal, not over it) is a `Split`, not a drawer: agreed?
