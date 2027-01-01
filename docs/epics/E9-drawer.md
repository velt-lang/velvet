# E9: Drawer, a panel that comes in from an edge (a plan)

**Folder:** `packages/kit` (`src/drawer.velt`), on `velvet/native`'s `Dialog` and `Pull`. **Status:** a plan, agreed by the owner with `variant`; nothing is built.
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
| `variant` | the form: `"auto"`, `"side"`, `"sheet"` (below) | `"auto"` |
| `side` | for a panel at the side: `"left"` or `"right"` | `"left"` |
| `stops` | for a sheet: how much of the free height it may take, each a share: `[0.5, 1.0]` is half, then all | one stop: as high as what is in it, 0.9 at most |
| `model:stop`, `defaultStop` | which stop it is at | the first |
| `modal` | nothing else can be used, and a shade lies over it | true |
| `dismissible` | a press beside it, Escape, "back" and a throw downwards close it | true |
| `onClose` | `(why)`: "escape", "outside", "back", "thrown", "closed" | |

### Both forms, and the app may choose (`variant`)

Decided by the owner (1 January): one component with both forms, chosen by `variant`. On a `Button`, a `Badge` or an `Alert` that word
says the look (solid, soft, ghost); a drawer has no look of that kind, so here it says the form, with a type of its own (`DrawerVariant`).

- **`"auto"`**, which is what one gets without saying anything: a panel at the side in a wide window, a sheet from the bottom in a narrow
  one.
- **`"side"`** and **`"sheet"`** hold at every width: a sheet on a computer too, a panel at the side on a phone too. On a phone the panel is
  never wider than the window less 56 points, so that a strip of the page stays to be seen and pressed, and a swipe towards its own edge
  closes it.
- An app says it once for all its drawers in `ThemeProvider`'s `adapt`: each of its parts may carry `drawer: "side" | "sheet"`, so
  `adapt={{ narrow: { drawer: "side" } }}` reads "in a narrow window this app's drawers are panels". `"auto"` asks the part that holds,
  and goes by the room across where none says it; the prop on a `Drawer` wins. It is this one name: there is no table of defaults for
  props in general.
- Turning a phone, or making a window narrow, changes the form under `"auto"` alone. What is in the drawer and whether it is open stay, in
  all three.
- The slots and the words are the same for all three. What belongs to one form (`stops` of a sheet, the `side` of a panel) is passed over
  in the other, without an error.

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

## The panel at the side

As wide as what is in it, between 280 and 400 points, 85 % of the window at most, and on a phone the window less 56 points at most; it
glides in from its side, with the shade. Under a finger it is one `Pull` across its own width: a swipe that begins on the panel and goes
towards its edge takes it along and closes it. It is not opened by a swipe from the window's edge: that is the router's gesture for "back",
and the two would meet there.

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
| 1 | `Drawer` as a panel at a side and as a sheet at the bottom, chosen by `variant` (under `"auto"` by `narrow`), opened and closed by buttons, keys, the shade and "back"; no finger follows yet | tests on a stage and with `PhoneStage`: the form, the focus, that turning keeps what was typed |
| 2 | The sheet follows a finger by `Pull`: the bar, stops, throwing, the shade with it, the keyboard's length; the panel's swipe to its edge | played touches with `PhoneStage`; nothing drawn twice |
| 3 | Scrolling that hands over to the pull, and back | a long list in a sheet |
| 4 | The gallery's page, two pictures of each form (a wide window and a phone), light and dark; measured with `apps/gallery/tools/fingers.velt` | a try on a phone |

## Open

1. (Settled: one name, `Drawer`, and `variant` for the form.)
2. Should a `Select`'s list and a `Menu` become a sheet in a narrow window by the same way? The plan says: later, and each by itself.
3. A panel that stays open beside the page and takes room (not modal, not over it) is a `Split`, not a drawer: agreed?
