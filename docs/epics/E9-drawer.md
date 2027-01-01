# E9: Drawer, a panel that comes in from an edge

**Folder:** `packages/kit` (`src/drawer.velt`, `src/drawer-hand.velt`), on `velvet/native`'s `Dialog` and `Pull`. **Status:** built, all four steps; not
yet tried on a real phone. The page is how it is now, and why.
**Stands on:** what a phone leaves free (`useWindow().covered`), `adapt` (`useWindow().narrow`, `.touch`; `E9-adapt.md`), and `Pull`, the one class
that follows a finger (E42, `packages/native/src/pull.velt`).

**Goal:** one component by its meaning, "more of the app, beside what one is doing", that has the right form by itself: a panel at the side
of a wide window, a sheet from the bottom of a narrow one that follows the finger. **Done when:** the gallery has its page, by keyboard alone
and by a finger alone, on a desktop and on the three phones, and turning a phone while it is open loses nothing that was typed in it.

| In a wide window: a panel at the side | In a narrow one: a sheet from the bottom |
|---|---|
| ![A panel at the left of a wide window, a shade over the page](../images/drawer/window-side.png) | ![A sheet from the bottom of a phone, with a bar to take it by](../images/drawer/phone-sheet.png) |

| A sheet with stops, at the first | and at the last | A panel on a phone, dark | The same sheet with the phone turned |
|---|---|---|---|
| ![Half of the phone](../images/drawer/phone-stop-half.png) | ![All of it](../images/drawer/phone-stop-all.png) | ![A strip of the page beside it](../images/drawer/phone-side-dark.png) | ![A panel at the side](../images/drawer/phone-turned.png) |

(The gallery's own page, drawn by `apps/gallery/tools/drawers.velt`.)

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
| `stops` | for a sheet: how much of the free height it may take, each a share: `[0.5, 1.0]` is half, then all. Read once | as high as what is in it, 0.9 at most |
| `model:stop`, `defaultStop`, `onStopChange` | which stop it is at | the first |
| `stopLabel` | what a reader says of the bar at a stop | "Sheet, 50 % open", "Sheet, fully open" |
| `modal` | nothing else can be used, and a shade lies over it | true |
| `dismissible` | a press beside it, Escape, "back" and a throw downwards close it | true |
| `onClose` | `(why)`, as a `Dialog`'s: "close" (a button), "escape" (the key, and "back"), "backdrop" (a press beside it), "swipe" (a finger) | |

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

- **Where a finger takes it:** a bar at its top (44 high to touch, a short line drawn), and anywhere else on it that nothing in it takes for
  itself, as a slider does. What is in it scrolls first: once that is at its top and the finger goes on downwards, the sheet goes with it in the
  same touch; at a lower stop a finger upwards makes the sheet higher first, and scrolls from there on. Native does that for anybody:
  `dragFrom` ("scroll", "scrollEnd") and `e.release()`. A mouse has the bar.
- **A finger that goes more across than along** takes nothing: a thumb that flicks up never goes quite straight.
- **Let go:** slowly, it goes to the nearer stop; thrown, to the next one that way at the least, and past it when thrown hard, so a sheet
  without stops thrown down closes. With stops a throw goes as far as the lowest one, and closes only from below that. Past its ends it gives way a little. These are `Pull`'s numbers, the same as for a page that is swiped
  back: the kit writes none of its own.
- **The shade** goes with it (`along`), all of it from the lowest stop on, and a press on the shade closes. Opened or closed by a press it comes
  and goes in the time the drawer takes.
- **The keyboard:** the sheet stands above it. What is free gets lower, and the pull is told its new length without a jump; the field with
  the caret is scrolled into sight inside the sheet, as in a page. A sheet with stops is as high as it may be while the keyboard is there, and has
  its stop again after it.
- **Covered edges:** its ground goes to the glass's lower edge, its content keeps inside of what is covered.
- **Less motion:** it follows the finger, and is at its stop at once; opened by code it is there at once.

## The panel at the side

As wide as what is in it, between 280 and 400 points, and in a narrow window the window less 56 points at most; it
glides in from its side, with the shade. Under a finger it is one `Pull` across its own width: a swipe that begins on the panel and goes
towards its edge takes it along and closes it. It is not opened by a swipe from the window's edge: that is the router's gesture for "back",
and the two would meet there.

## Keys, focus, "back", a reader

- As `Dialog`: the focus goes into it (the first thing that takes it), Tab stays in it while it is modal, Escape
  closes, and the focus goes back to what opened it.
- The bar of a sheet with stops is a button: Enter or a space go to the next stop, and round; it says "Sheet, 50 % open" and "Sheet, fully
  open", or what `stopLabel` gives. So every stop is reached without a finger. Without stops a reader isn't told of it.
- "Back" on a phone closes it before it leaves the page (as a dialog).
- A reader hears a dialog with its label; the shade is not told.

## How others do it

From their documentation, not their source.

| Who | What they do | We |
|---|---|---|
| [Material](https://m3.material.io/components/bottom-sheets/overview) | bottom sheets on a phone, [side sheets](https://m3.material.io/components/side-sheets/overview) in a wide window, as two components; a drag handle; modal and standard kinds | take the two forms and the handle; **one** component that chooses, as the content is the same |
| [Apple](https://developer.apple.com/design/human-interface-guidelines/sheets) | a sheet rests at detents (medium, large, or [the app's own](https://developer.apple.com/documentation/uikit/uisheetpresentationcontroller)); scrolling inside it grows it first; a grabber | take stops as a list of shares, and scrolling that hands over to the pull at the top |
| [Flutter](https://api.flutter.dev/flutter/widgets/DraggableScrollableSheet-class.html) | `DraggableScrollableSheet` with `snapSizes`, least and most size as shares; [`showModalBottomSheet`](https://api.flutter.dev/flutter/material/showModalBottomSheet.html) is a call, not a tag | take shares; otherwise: it is a tag with a model, as our dialogs are |
| [The web's pattern](https://www.w3.org/WAI/ARIA/apg/patterns/dialog-modal/) | a modal dialog: focus inside, Escape, back to the opener | take it, by standing on `Dialog` |

## Left

1. A try on a real phone and an iPad: nobody has had it in hand yet.
2. Should a `Select`'s list and a `Menu` become a sheet in a narrow window by the same way? Later, and each by itself.
3. A panel that stays open beside the page and takes room (not modal, not over it) is a `Split`, not a drawer.
4. A finger that catches it while it still comes in finds the whole shade at once.
