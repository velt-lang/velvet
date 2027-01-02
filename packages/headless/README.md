# velvet/headless

Components without a look, for every target. Each has its state and what the keys do; what is shown is the app's, by slots. Their files have no
tag (`jsxImportSource` is `velvet/core`), so the same component stands in a window, in a page and in a server's HTML.

**Runs on:** wherever Velt does: it has no code of a system. Tested on macOS (Apple chips), Windows 11 (x64) and Linux (x64); in a page's script only from a checkout of Velvet's repository so far, tested in Chromium.

```sh
velt add velvet/web
velt add velvet/headless
```

In `package.velt`: `jsx: { importSource: "velvet/web" }`. A button that shows and hides a part of a page. In a window the tags are others and the rest is the same:

```tsx
// src/said.velt
import { Disclosure } from "velvet/headless";
import { component } from "velvet/web";

export const Said = component<{}>(({ signal }) => {
  const open = signal(false);
  return () => (
    <Disclosure model={open} slots={{
      button: (d) => <button aria-expanded={d.open} onClick={() => d.toggle()}>What readers said</button>,
      panel: (d) => <div hidden={!d.open}>A fine book.</div>,
    }} />
  );
});
```


A component lets go of its tag when it ends. So an app may keep what its slots are given, a dialog's state for a window's layer say, and sets
nothing to null: late events then do nothing. Who makes one of the classes without its component calls `end()` when what shows it goes.

Each is used in a real page with its keys, a mouse and a finger by `scripts/web/headless.mjs` (`scripts/quick.sh headless`), and its page,
`scripts/web/headless/page.tsx`, has them all, written as below.

**`velvet/kit` doesn't stand on these classes, on purpose.** Its Tabs and seven more controls stand on `velvet/native`'s own `Choice`, which goes
by the order of the elements in the window, asks the window which of them can be used, moves the focus, and renders only the two options that
change. `TabsList` would take over some thirty of its lines and be fed all that at every key. What keeps the two the same is one table of keys,
`tests/keys-table.velt`, run against these classes and against the kit's controls (`packages/kit/tests/same-keys.velt`): the tabs step by
step, and a list as walks that end with Enter, which is as far as the kit's Select can be walked, since it closes as it chooses. (A
space chooses here and is a letter to a Select, which finds an item by what is typed: that difference is meant.)

**The keys don't know a writing direction yet.** Right is the next and left the one before in every language, here and in the kit; in a page
written from right to left the tabs stand the other way round and the arrows then go against the eye. Proposed, not built: a prop
`dir?: "ltr" | "rtl"` on `Tabs` (and on whatever comes with arrows across), which turns `ArrowLeft` and `ArrowRight` round in `press` and
nothing else: `next()` and `previous()` keep meaning the order of `ids`, so a window's own keys and a vertical list are untouched. It is given,
not found out: the part has no element to ask, as
[HTML's `dir`](https://developer.mozilla.org/en-US/docs/Web/HTML/Global_attributes/dir) is the page's and a window has its own. So does
[Radix's Tabs](https://www.radix-ui.com/primitives/docs/components/tabs), with a `dir` prop that the app or a provider around it gives. The
table of keys gets a `dir` beside `vertical` the same day, so that the kit turns with it.

## Choice

A list one chooses from with the keys.

```tsx
// In a page and in a server's HTML (velvet/web). The list keeps the focus; `aria-activedescendant` tells a reader which row the keys are on.
<Choice ids={books.map((b) => b.id)} model={chosen} slots={{
  frame: (f) => (
    <ul
      role="listbox"
      aria-label="Books"
      aria-activedescendant={f.list.active === null ? undefined : `book-${f.list.active}`}
      tabindex={0}
      onKeyDown={(e) => { if (f.list.press(e.key)) e.preventDefault(); }}
    >
      {f.rows}
    </ul>
  ),
  row: (r) => (
    <li
      id={`book-${r.id}`}
      role="option"
      aria-selected={r.chosen ? "true" : "false"}
      class={r.active ? "active" : undefined}
      onClick={() => r.choose()}
    >
      {title(r.id)}
    </li>
  ),
}} />
```

```tsx
// In a window (velvet/native). The chosen row has the app's colour, the row the keys are on is raised: two looks, as they are two things.
// A row is no stop for Tab (`focusable={false}`): the list has the focus, and what can be pressed would be a stop by itself.
<Choice ids={books.map((b) => b.id)} model={chosen} slots={{
  frame: (f) => (
    <view role="listbox" label="Books" focusable onKey={keys({
      down: () => f.list.next(), up: () => f.list.previous(), home: () => f.list.first(), end: () => f.list.last(),
      enter: () => f.list.choose(), space: () => f.list.choose(),
    })}>{f.rows}</view>
  ),
  row: (r) => (
    <view
      role="option"
      label={title(r.id)}
      selected={r.chosen}
      focusable={false}
      style={{ background: r.chosen ? theme.primary : r.active ? theme.raised : undefined }}
      onPress={() => r.choose()}
    >
      <text>{title(r.id)}</text>
    </view>
  ),
}} />
```

| | |
|---|---|
| `ids` | the rows, by a name each that stays its own when the list changes |
| `model` | the chosen id, or null: a signal, or a function that reads one field |
| slot `row` | one row: `id`, `index`, `active` (the keys are on it), `chosen`, `choose()` for a press |
| slot `frame` | `rows`, to stand in the element that takes the keys, and `list`: `next`, `previous`, `first`, `last`, `choose`, `press(name)`, `active` |

- Moving chooses nothing; Enter or a space chooses the row the keys are on. The ends stop: nothing goes round.
- The keys are on a row that is there. When theirs goes they are on the chosen one, and on the first when that has gone too. A press that
  comes late, on a row that has gone, does nothing.
- No effect keeps any of it right, so a server's HTML has the chosen row and where the keys begin.
- **What it leaves to the target:** the element that takes the focus, its roles and names for assistive technology, scrolling the row into view,
  and the keys' names. A page hands `e.key` to `press`, which says whether the key was one of the list's; a window names its keys itself.

## How others do it

- The [listbox pattern of the ARIA Authoring Practices](https://www.w3.org/WAI/ARIA/apg/patterns/listbox/) says which keys a list has: the arrows,
  Home and End move, a space chooses. **Taken:** those keys, and that moving and choosing are two things (its "selection doesn't follow focus",
  which it recommends where choosing does something at once, as putting a book into a basket would).
- [Headless UI's Listbox](https://headlessui.com/react/listbox) gives each option a function with `focus` and `selected` to draw it by.
  **Taken:** exactly that, as the slot `row`.
- [React Aria's `useListBox`](https://react-spectrum.adobe.com/react-aria/useListBox.html) and [Downshift](https://www.downshift-js.com/) hand out
  attributes and handlers to be spread over the app's own elements. **Otherwise here:** no set of tags or attributes is common to a window and
  a page, so there is nothing to spread. The slot `frame` gets the list instead, and the target's element hands its keys on in its own words.
- [Zag](https://zagjs.com/components/react/listbox) keeps such a component as a state machine apart from any framework. **Taken:** the state is a
  class of its own (`ChoiceList`) that can be tested without showing anything. No machine: four moves need none.
- **Not here yet:** typing a letter to go to a row, choosing several, rows that can't be chosen. Each needs something of the rows that an id
  doesn't say.

## Tabs

One of several panels, opened by its tab. One tab is always open: the model's, or the first where the model names none that is there.

```tsx
// In a page and in a server's HTML (velvet/web). The tab the keys are on is the one stop for Tab; the arrows reach the others.
<Tabs ids={["said", "about"]} model={open} slots={{
  list: (f) => (
    <div role="tablist" aria-label="The book" onKeyDown={(e) => { if (f.list.press(e.key)) e.preventDefault(); }}>{f.tabs}</div>
  ),
  tab: (t) => (
    <button role="tab" id={`tab-${t.id}`} aria-selected={t.selected} aria-controls={`panel-${t.id}`} tabindex={t.tabStop} onClick={() => t.choose()}>
      {names[t.id]}
    </button>
  ),
  panel: (p) => <div role="tabpanel" id={`panel-${p.id}`} aria-labelledby={`tab-${p.id}`} tabindex={0}>{pages[p.id]}</div>,
}} />
```

After a key the page puts the focus on the tab the keys are on (`document.getElementById(`tab-${f.list.active}`)?.focus()`): the part says
where the focus belongs, the target puts it there.

```tsx
// In a window (velvet/native). The row of tabs has the focus, and the tabs are no stops of their own.
<Tabs ids={["said", "about"]} model={open} slots={{
  list: (f) => (
    <view role="tablist" label="The book" focusable style={{ direction: "row" }} onKey={keys({
      right: () => f.list.next(), left: () => f.list.previous(), home: () => f.list.first(), end: () => f.list.last(),
      enter: () => f.list.choose(), space: () => f.list.choose(),
    })}>{f.tabs}</view>
  ),
  tab: (t) => (
    <view role="tab" label={names[t.id]} selected={t.selected} focusable={false} style={t.selected ? on : t.active ? near : off} onPress={() => t.choose()}>
      <text>{names[t.id]}</text>
    </view>
  ),
  panel: (p) => <view role="tabpanel" label={names[p.id]}>{pages[p.id]}</view>,
}} />
```

| | |
|---|---|
| `ids` | the tabs, by a name each that stays its own when they change, in the order they are shown in: the arrows go by it |
| `off` | `(id) => boolean`: a tab that can't be used now. The arrows, Home and End pass it by and a press on it does nothing; it is still there, and open if the model names it |
| `model` | the open tab's id: a signal, or a function that reads one field. Never null: one is always open, the first that can be used where the model names none |
| `vertical` | the tabs stand one under the other: up and down move, not left and right |
| `manual` | the arrows only move, Enter or a space opens: for panels that take a while. Else the tab the keys come to is opened at once |
| `wrap` | the arrows go round at the ends; true when not said |
| `keepPanels` | every panel is shown and told whether it is the open one (`selected`), so that what was typed or scrolled in it stays: hide the others |
| slot `tab` | one tab: `id`, `index`, `selected` (it is open), `active` (the keys are on it), `tabStop` (0 or -1), `off`, `choose()` for a press |
| slot `list` | `tabs`, to stand in the element that is the row of them, and `list`: `next`, `previous`, `first`, `last`, `choose`, `press(name)`, `open`, `active`, `tabStop(id)` |
| slot `panel` | a panel: `id`, `selected` |

- `press` takes the two arrows of the tabs' direction alone; the other two it leaves to the page, to scroll with.
- A press that comes late, on a tab that has gone, does nothing. When the open tab goes, the first is open; the model is left as it is.
- No effect keeps any of it right, so a server's HTML has the open panel and the right stop for Tab.
- **What it leaves to the target:** the elements and their roles, the ids that tie a tab to its panel, putting the focus on a tab, and hiding
  a kept panel.

### How others do it

- The [tabs pattern of the ARIA Authoring Practices](https://www.w3.org/WAI/ARIA/apg/patterns/tabs/): the arrows of the tabs' direction move and
  go round, Home and End, one stop for Tab; tabs open as the focus comes ('automatic') unless a panel is slow to show. **Taken:** all of it,
  with `manual` for the slow ones.
- [Radix's Tabs](https://www.radix-ui.com/primitives/docs/components/tabs) has Root, List, Trigger and Content as components, and
  `activationMode`. **Taken:** the three parts, as slots; its `forceMount` is our `keepPanels`.
- [React Aria's `useTabList`](https://react-spectrum.adobe.com/react-aria/useTabList.html) keeps the state apart from what is shown
  (`useTabListState`). **Taken:** `TabsList` is that state, and can be used without the component.
- [Headless UI's Tabs](https://headlessui.com/react/tabs) gives each tab `selected` to draw by, and has `manual` and `vertical`. **Taken:** those
  two words, and the values of the slot `tab`.

## Dialog

Something that is asked above all else. It has whether it is open, why it closed, and whether Escape and a press outside may close it.
Showing it above the rest and keeping the focus in it is the target's own, and each target has it: a page the browser's modal `<dialog>`, a
window a layer that is modal.

```tsx
// In a page and in a server's HTML (velvet/web). The browser's modal dialog keeps the focus in and gives it back; it is told here what
// happened, and kept from closing where it is to stay open.
<Dialog model={asks} onClose={(why) => { if (why !== "button") said.value = "not now"; }} slots={{
  trigger: (d) => <button onClick={() => d.show()}>Empty the basket</button>,
  content: (d) => (
    <dialog modal open={d.open} aria-labelledby="ask"
      onCancel={(e) => { if (!d.escape()) e.preventDefault(); }}
      onClose={() => d.close("escape")}
      onClick={() => { d.outside(); }}>
      <div onClick={(e) => e.stopPropagation()}>
        <h2 id="ask">Empty the basket?</h2>
        <button onClick={() => { mine.empty(); d.close(); }}>Empty it</button>
        <button onClick={() => d.close()}>Keep it</button>
      </div>
    </dialog>
  ),
}} />
```

```tsx
// In a window (velvet/native): a `Layer` that is modal. Nothing below it can be used, the focus goes to its first element, and it says when
// Escape or a press outside want it closed. Made once, in the setup; it asks the dialog of the newest render (apps/shop-window/src/emptying.velt).
let asked: DialogState | null = null;
const over = new Layer();
over.modal = true;
over.leave = (why) => (why === "escape" ? asked?.escape() ?? false : why === "outside" ? asked?.outside() ?? false : false);

<Dialog model={asks} slots={{
  trigger: (d) => <view role="button" label="Empty the basket" focusable onPress={() => d.show()} />,
  content: (d) => {
    asked = d;
    return d.open && (
      <view role="dialog" label="Empty the basket?" layer={over}>
        <text>Empty the basket?</text>
        <view role="button" label="Keep it" focusable onPress={() => d.close()} />
        <view role="button" label="Empty it" focusable onPress={() => { mine.empty(); d.close(); }} />
      </view>
    );
  },
}} />
```

| | |
|---|---|
| `model` | whether it is open: a signal, or a function that reads one field |
| `keepOpen` | Escape and a press outside don't close it: only something in it does. For a question that must be answered |
| `onClose` | it closed by one of its own ways: `"escape"`, `"outside"` or `"button"`. Not called when the model is closed from outside |
| slots `trigger`, `content` | both are given the dialog: `open`, `show()`, `close(why?)`, `escape()`, `outside()`, `press(name)` |

- Both slots are shown whether it is open or not, and told which: a page's `<dialog>` stays in the page and gets `open`; a window writes
  `d.open && …`. What is heavy in a page's dialog is written the same way, inside the `<dialog>`: `{d.open && <Form />}`.
- Why it closed is told to `onClose` alone, once, as it closes: the part keeps no reason, since a model that is opened and closed from outside
  would leave an old one standing. An app that shows the reason later keeps it itself.
- `escape()` and `outside()` say whether it closed: false when it isn't open or is to be kept open. `press(name)` is true for Escape while it is
  open, also when it stays open: the key is the dialog's then, and the page does nothing else with it.
- Closing one that is closed says nothing; `onClose` hears each closing once.
- `show()`, `close()`, `escape()`, `outside()` and `press()` read the model without following it: an effect that calls one of them is not
  run again because the dialog opened or closed.
- **What it leaves to the target:** being above all else, the focus going in, staying in and coming back, and what a reader is told (a name by
  `aria-labelledby` or `label`). The part never moves the focus.

### How others do it

- The [modal dialog pattern of the ARIA Authoring Practices](https://www.w3.org/WAI/ARIA/apg/patterns/dialog-modal/): Tab stays inside, Escape
  closes, the focus goes in when it opens and back to what opened it when it closes, and it has a name. **Taken:** Escape and the name as the
  part's and the app's; the focus as the target's, which does it itself.
- [The browser's `<dialog>`](https://developer.mozilla.org/en-US/docs/Web/HTML/Element/dialog) with `showModal()` does all of that for a page,
  and says `cancel` before it closes at Escape. **Taken:** it is what a page's `content` writes; `escape()` answers its `cancel`.
- [Radix's Dialog](https://www.radix-ui.com/primitives/docs/components/dialog) has Root, Trigger and Content, and `onEscapeKeyDown` and
  `onPointerDownOutside` to keep it open. **Taken:** trigger and content as slots; one word, `keepOpen`, for both ways of leaving.
- [Headless UI's Dialog](https://headlessui.com/react/dialog) is closed by its parent's state alone (`open`, `onClose`). **Taken:** the model is
  the only state; `onClose` also says why.
- [React Aria's `useOverlayTriggerState`](https://react-spectrum.adobe.com/react-stately/useOverlayTriggerState.html) keeps open, `open()` and
  `close()` apart from what is shown. **Taken:** `DialogState` is that, and can be used without the component.

## Disclosure

A button that shows and hides what belongs to it.

```tsx
// In a page and in a server's HTML (velvet/web). A button presses itself at Enter and a space.
<Disclosure model={more} slots={{
  button: (d) => <button aria-expanded={d.open} aria-controls="said" onClick={() => d.toggle()}>What readers said</button>,
  panel: (d) => <div id="said" hidden={!d.open}>…</div>,
}} />
```

```tsx
// In a window (velvet/native). A view with a role of button is pressed by Enter and a space too.
<Disclosure model={more} slots={{
  button: (d) => (
    <view role="button" label="What readers said" expanded={d.open} focusable onPress={() => d.toggle()}>
      <text>What readers said</text>
    </view>
  ),
  panel: (d) => d.open && <view>…</view>,
}} />
```

| | |
|---|---|
| `model` | whether it is open: a signal, or a function that reads one field |
| `off` | it can't be opened or closed by its own ways now (`toggle`, `show`, `hide`, the keys). A model that is set from outside still opens and closes it |
| slots `button`, `panel` | both are given the disclosure: `open`, `off`, `toggle()`, `show()`, `hide()`, `press(name)` |

- Both slots are shown whether it is open or not, and told which: a panel that is to keep what is in it is hidden, one that isn't is left out.
- `press(name)` is for an element that is no button: Enter or a space toggle, and it is true for those two also while the disclosure is off.
- `toggle()`, `show()` and `hide()` read the model without following it: an effect that calls one of them is not run again because the
  disclosure opened or closed.
- **What it leaves to the target:** the button's element, `aria-expanded` and `aria-controls` (or `expanded`), hiding the panel, and saying
  that it is off: `disabled={d.off}` on a page's button, `disabled` on a window's.

### How others do it

- The [disclosure pattern of the ARIA Authoring Practices](https://www.w3.org/WAI/ARIA/apg/patterns/disclosure/): a button with
  `aria-expanded`, Enter and a space toggle, the focus stays on the button. **Taken:** all of it.
- [The browser's `<details>`](https://developer.mozilla.org/en-US/docs/Web/HTML/Element/details) does it without a script for a page alone.
  **Otherwise here:** one state for a page and a window, that the app can read and set; a page may still write `<details open={d.open}>`.
- [Headless UI's Disclosure](https://headlessui.com/react/disclosure) gives its button and panel `open` to draw by, and a `close()`.
  **Taken:** the two slots and their value.
- [Radix's Collapsible](https://www.radix-ui.com/primitives/docs/components/collapsible) has Root, Trigger and Content, with `disabled`.
  **Taken:** `off`.

## Menu

A button that opens a list of things to do. It has whether it is open, the item the keys are on, and what was typed to find one. Showing the
list beside its button, closing it at a press elsewhere and putting the focus where the part says it belongs are the target's own.

```tsx
// In a page and in a server's HTML (velvet/web). The list and its items are there only while it is open. `more` is a `ref<UiElement>()` of the setup.
<Menu ids={["rename", "copy", "delete"]} model={open} label={(id) => NAMES[id]}
  onChoose={(id) => act(id)} onClose={(why) => { if (why === "chosen" || why === "escape") more.current?.focus(); }} slots={{
  button: (m) => (
    <button ref={more} id="more" aria-haspopup="menu" aria-expanded={m.open} aria-controls="more-menu"
      onClick={() => m.toggle()} onKeyDown={(e) => { if (m.pressButton(e.key)) e.preventDefault(); }}>More</button>
  ),
  list: (f) => (
    <ul id="more-menu" role="menu" aria-labelledby="more" tabindex={-1}
      onKeyDown={(e) => { if (f.menu.press(e.key, performance.now() / 1000)) { e.preventDefault(); e.stopPropagation(); } }}>{f.items}</ul>
  ),
  item: (i) => (
    <li role="menuitem" tabindex={i.active ? 0 : -1} aria-disabled={i.off}
      onClick={() => i.choose()} onPointerEnter={() => i.point()}>{NAMES[i.id]}</li>
  ),
}} />
```

```tsx
// In a window (velvet/native), whose keys have other names: it hands them to the moves themselves.
<Menu ids={ids} model={open} label={(id) => NAMES[id]} onChoose={(id) => act(id)} slots={{
  button: (m) => (
    <view role="button" label="More" expanded={m.open} focusable onPress={() => m.toggle()}>
      <text>More</text>
    </view>
  ),
  list: (f) => <view role="menu" label="More">{f.items}</view>,
  item: (i) => (
    <view role="menuitem" label={NAMES[i.id]} disabled={i.off} onPress={() => i.choose()}
      onHover={(e) => e.inside && i.point()}>
      <text>{NAMES[i.id]}</text>
    </view>
  ),
}} />
```

(In a window the list may be a layer that has the focus and the keys: whole, with a menu in it and a tick, in `apps/shop-window/tests/menu.test.velt`.
`velvet/native` has a Menu of its own, which the kit shows. The two do the same at every key: the menus' rows of `tests/keys-table.velt`.)

| | |
|---|---|
| `ids` | the items, in the order they are shown in |
| `model` | whether it is open: a signal, or a function that reads one field |
| `off` | `(id) => boolean`: an item that can't be used now. The keys pass it by, a press on it does nothing |
| `label` | `(id) => string`: what an item says, for whoever types to find it; its id when not given |
| `wrap` | the arrows go round at the ends; true when not said |
| `onChoose` | `(id) => void`: an item was chosen. The menu has closed already |
| `stays` | `(id) => boolean`: the menu stays open when that item is chosen, with the keys on it |
| `of` | for a menu in a menu: the item that opens it, as the other's slot `item` was given it |
| `onClose` | `(why) => void`: it closed by one of its own ways: `"chosen"`, `"escape"`, `"tab"`, `"outside"`, and `"back"` for a menu in a menu that closed alone |
| slot `button` | is given the menu: `open`, `active`, `toggle()`, `show()`, `showFirst()`, `showLast()`, `close(why)`, `pressButton(name)` |
| slot `list` | `items`, to put into the element that is the menu, and `menu`, to hand its keys to: `press(name, seconds)` or the moves `next()`, `previous()`, `first()`, `last()`, `choose()`, `type(text, seconds)` |
| slot `item` | `id`, `index`, `active`, `off`, `choose()`, `point()` |

- **On the button:** Enter, a space and the arrow down open it with the keys on its first item that can be used, the arrow up on its last; a
  press opens it with the keys on none, and closes it when it is open.
- **In the menu:** the arrows up and down move, past what is off, and go round; from no item down comes to the first and up to the last. Home
  and End. Enter or a space choose: it closes, then `onChoose` is told. Escape closes it. Tab closes it and `press` is false for it, so the
  target goes on to what comes next.
- **Letters** find the next item whose label begins with them. With `seconds` (any clock of the target's), letters within a second are one
  word, a space is one of them, and the item the keys are on stays while the word still fits it; the same letter again and again goes from
  one item that begins with it to the next. Without `seconds` every letter begins anew.
- **Where the focus belongs:** on the item that is `active`; on the list while it is open and none is; on the button again after it closed
  as `"chosen"` or `"escape"`; on the list too when the item the keys were on has gone. The part moves no focus.
- `close("outside")` is for the target to call at a press beside the menu. The button counts as inside: where the target closes on the
  press going down and the button toggles on its release, a press on the button that is not left out closes the menu and opens it again.
- After `"outside"` and `"tab"` the focus stays where that press or Tab put it; it does not go back to the button.
- **A target whose menu is written in parts** (a root, a button and items as children, with lines and names between them) makes a
  `MenuState` itself, from a `MenuGiven`, and leaves the component: its items name themselves to `ids` as they are made, and what stands
  between two items never comes into `ids`.
- **An item that stays** (`stays`) is for what is ticked and for one of several. What is ticked is the app's: it writes `aria-checked` (or
  `checked`) itself, and changes it in `onChoose`.

### A menu in a menu

It stands in the slot `item`, where its button is the item:

```tsx
<Menu ids={["rename", "share"]} model={open} onChoose={(id) => act(id)} slots={{
  button: (m) => <button onClick={() => m.toggle()}>More</button>,
  list: (f) => <ul role="menu">{f.items}</ul>,
  item: (i) => i.id === "share" ? (
    <Menu of={i} ids={["mail", "post"]} model={shares} onChoose={(id) => act(id)} onClose={(why) => { if (why === "back") share.current?.focus(); }} slots={{
      button: (m) => <div ref={share} role="menuitem" aria-haspopup="menu" aria-expanded={m.open} tabindex={i.active ? 0 : -1} onClick={() => i.choose()}>Share</div>,
      list: (f) => <ul role="menu">{f.items}</ul>,
      item: (j) => <Line item={j} id={j.id} />,
    }} />
  ) : <Line item={i} id={i.id} />,
}} />
```

(`share` is a `ref<UiElement>()`, and `Line` is below. The keys are left out: each `<ul>` hands them on as above.)

- **The keys:** the arrow right, Enter and a space on its item open it with the keys on its first item; the arrow left and Escape close it
  alone, and the keys are on its item again. `press` does all of this; a window calls `inward()` for the arrow right.
- **A press** on its item is `i.choose()`, as on any other: it opens it. `m.show()` opens it with the keys on none: for a pointer that has
  rested on the item, after as long as the target likes.
- Only one is open in a menu at a time, and it closes when the keys or the pointer come to another item. So the way of a pointer across the
  items to the open menu closes it, unless the target calls `point()` a little later; the window's own Menu waits there by itself. A pointer
  that comes back to its item leaves it open and has the keys there again: after `point()` the target gives that item the focus.
- Escape closes the innermost that is open, also one that no key has come to yet.
- What is chosen in it closes all of them, from within, each told `"chosen"`; then the `onChoose` of the menu it was in is told, no other's. Tab
  closes them all too, and so does `close("outside")` of the outermost.
- **In a page** its list lies in the other's: a key that `press` took goes no further (`stopPropagation`), or the other would hear it too.
- **Where the focus belongs** is said in each as in one alone, and after `"back"` it is the item. An item takes it as soon as it is there and
  when it becomes `active` later:

```tsx
const Line = component<{ item: MenuItem; id: string }>(({ props, onMounted, watch }) => {
  const line = ref<UiElement>();
  const take = (active: boolean): void => { if (active) line.current?.focus(); };
  onMounted(() => take(props.item.active));
  watch(() => props.item.active, (active) => take(active));
  return () => <div ref={line} role="menuitem" tabindex={props.item.active ? 0 : -1} onClick={() => props.item.choose()}>{props.id}</div>;
});
```

- **Whoever makes a `MenuState` without the component** gives it that item as its third argument, and calls `end()` when what shows it goes.

### How others do it

- The [menu button pattern of the ARIA Authoring Practices](https://www.w3.org/WAI/ARIA/apg/patterns/menu-button/) and its
  [menu pattern](https://www.w3.org/WAI/ARIA/apg/patterns/menubar/): the button has `aria-haspopup` and `aria-expanded`; Enter, a space and
  the arrow down open it on the first item, the arrow up on the last; in it the arrows go round, Home and End, a letter finds an item, Enter
  does what the item is for and closes, Escape closes and the focus is on the button again. **Taken:** all of it as the rule for the keys.
- [Radix's Dropdown Menu](https://www.radix-ui.com/primitives/docs/components/dropdown-menu) has Root, Trigger, Content and Item, with `loop`,
  `disabled` items, `onSelect`, and typing to find an item by its `textValue`. **Taken:** `wrap`, `off`, `onChoose`, `label`; the parts as
  slots.
- [Headless UI's Menu](https://headlessui.com/react/menu) gives its items `focus` and `disabled` to draw by, and the button `open`.
  **Taken:** that is what the slots are given.
- [React Aria's `useMenu`](https://react-spectrum.adobe.com/react-aria/useMenu.html) keeps the state of what is open apart from the state
  of the items, and hands props to spread. **Otherwise here:** one state for the button and the list, and nothing to spread: the app
  writes its target's own attributes.

## Tooltip

A few words on a thing, shown while the pointer rests on it or the keys are at it. It has whether it is open and the waiting before it opens
and closes. Placing the words beside the thing is the target's own, and so is saying them to a screen reader.

```tsx
// In a page (velvet/web/page). Escape is heard on the document while the words are there: the pointer may rest on a thing that hasn't the focus.
const Words = component<{ tip: TooltipState; id: string; says: string }>(({ props, onMounted, onUnmounted }) => {
  const hear = (e: KeyboardEvent): void => { props.tip.press(e.key); };
  onMounted(() => document.addEventListener("keydown", hear));
  onUnmounted(() => document.removeEventListener("keydown", hear));
  return () => (
    <div id={props.id} role="tooltip" onPointerEnter={() => props.tip.stay()} onPointerLeave={() => props.tip.leave()}>{props.says}</div>
  );
});

const Save = component(() => () => (
  <Tooltip slots={{
    trigger: (t) => (
      <button aria-describedby={t.open ? "save-tip" : undefined}
        onPointerEnter={(e) => t.enter(e.pointerType)} onPointerLeave={() => t.leave()} onPointerDown={() => t.pressed()}
        onFocus={(e) => t.focus((e.currentTarget as HTMLElement).matches(":focus-visible"))} onBlur={() => t.blur()}>Save</button>
    ),
    content: (t) => t.open && <Words tip={t} id="save-tip" says="Keeps the file" />,
  }} />
));
```

A server sends the button alone (`apps/shop/tests/tooltip.test.velt`): nothing is open before there is a pointer or a key.

```tsx
// In a window (velvet/native), in a component's setup: the window's clock, and a layer beside the thing. Whole: apps/shop-window/tests/tooltip.test.velt.
const later = useLater();
const clock = {
  now: () => later.now * 1000.0,
  after: (ms: f64, run: () => void) => { const id = later.after(ms / 1000.0, run); return () => later.cancel(id); },
};
const thing = ref<UiElement>();
let told: TooltipState | null = null;
const beside = new Layer();
beside.anchor = thing;
beside.focus = "none";
beside.leave = (why) => { if (why === "outside") { return false; } told?.hide(); return true; }; // Escape, or the thing has gone

<Tooltip clock={clock} slots={{
  trigger: (t) => (
    <view ref={thing} role="button" label="Save" focusable onPress={save}
      onPointerEnter={(e) => t.enter(e.pointerType)} onPointerLeave={() => t.leave()} onPointerDown={() => t.pressed()}
      onFocusIn={(e) => t.focus(e.focusVisible)} onFocusOut={() => t.blur()} />
  ),
  content: (t) => {
    told = t;
    return t.open && (
      <view role="tooltip" layer={beside} onPointerEnter={() => t.stay()} onPointerLeave={() => t.leave()}><text>Keeps the file</text></view>
    );
  },
}} />
```

| | |
|---|---|
| `openDelay` | milliseconds the pointer rests on the thing before it opens; 600 when not said |
| `closeDelay` | milliseconds from the pointer's leaving until it closes, for the way onto the words; 120 when not said |
| `clock` | who waits: `now()` and `after(ms, run)`, which gives what calls it off. The language's timers when not said; a window gives its own |
| slots `trigger`, `content` | both are given the tooltip: `open`, `enter(pointerType)`, `leave()`, `stay()`, `focus(visible)`, `blur()`, `pressed()`, `press(name)`, `show()`, `hide()` |

- **One at a time.** All tooltips of an app know of each other: one that opens closes the one before, and within 300 ms after one the next
  opens without waiting, so that a row of buttons can be read along.
- **The pointer** may go from the thing onto the words: they stay while it is on either.
- **The keys:** a focus that shows opens it at once and keeps it open, also when a pointer comes and goes; its leaving closes it. Escape closes it; `press` is true for Escape only while it is
  open, so that a dialog around it still closes at the next one.
- **A finger opens none.** It rests on nothing, and a long press belongs to the thing. So nothing may be in a tooltip alone that somebody
  must know: the thing has a name of its own, and the words say more.
- **A press** closes it and calls off one that waits: what the press leads to isn't covered.
- It has no model: nothing in an app needs to know. Who wants to open one from elsewhere makes a `TooltipState` with a model of their own.
- Nothing that can be used belongs in the words (a link, a button): they never have the focus. That is a small dialog, or a `Disclosure`.
- **What it leaves to the target:** the place, the role `tooltip`, and tying the words to the thing (`aria-describedby` in a page; a window
  does it by the layer's anchor).
- **The kit's Tooltip stays on the window's own**, which does the same: one table of what happens, `tests/tips-table.velt`, is run
  against both (`packages/kit/tests/same-tips.velt`).

### How others do it

- The [tooltip pattern of the ARIA Authoring Practices](https://www.w3.org/WAI/ARIA/apg/patterns/tooltip/) (a draft, as it says itself): opened by
  the focus and by the pointer after a while, closed by Escape, by the focus' leaving and by the pointer's, open while the pointer is on
  the thing or the words, never focused itself. **Taken:** all of it, and with
  [WCAG 1.4.13](https://www.w3.org/WAI/WCAG22/Understanding/content-on-hover-or-focus.html) that what the focus opened stays until the focus goes,
  another one opens or it is sent away.
- [MDN on the role `tooltip`](https://developer.mozilla.org/en-US/docs/Web/Accessibility/ARIA/Reference/Roles/tooltip_role): the words describe the
  thing by `aria-describedby`, they don't name it, and nothing in them can be used. **Taken:** as the rule for what stands in the slots.
- [Radix's Tooltip](https://www.radix-ui.com/primitives/docs/components/tooltip) waits 700 ms, and not at all within 300 ms after another, by a
  `Provider` around the app. **Taken:** the 300 ms. **Otherwise here:** no provider is needed, an app's tooltips find each other; the wait is the
  window's 600 ms, so that the two targets feel alike.
- [React Aria's `useTooltipTrigger`](https://react-aria.adobe.com/Tooltip/useTooltipTrigger) has a `delay`, closes on a press unless told
  otherwise, and keeps the state apart (`useTooltipTriggerState`). **Taken:** the state apart, and the press; its choice not to close is left out
  until somebody needs it.

## Screens

What stands around an app's pages: a bar with the title, the way back and the page's own buttons. It stands on `velvet/router`, and so in a module of its
own, `velvet/headless/screens`: who has no router takes none in.

```tsx
const Shell = component<LayoutProps>(({ slots }) => () => (
  <Screens slots={{
    bar: (b) => <header>{b.canGoBack && <button onClick={() => b.back()}>Back</button>}<h1>{b.title}</h1>{b.actions}</header>,
    default: () => slots.default?.(),
  }} />
));
const all = pages([layout(Shell, [page(books, BooksPage, { title: "Books" }), page(book, BookPage, { title: "A book" })])]);
```

| | |
|---|---|
| slot `bar` | is given `title`, `canGoBack`, `back()`, `actions` (the page's buttons, or null) and `scrolled` (null where the page doesn't say) |
| slot `frame` | is given `bar` and `pages` as they are made, and `state`; puts them together. Without it the bar stands before the pages |
| `<ScreenActions>` | in a page: what is in it is shown in the bar over that page, for as long as it is the one that is seen |
| `screenPage(c)` | in a page's setup, `c` its context: what the page says to its bar; for a target, which tells it `scrolls(top)` |
| `state.covers(edges)`, `state.covered` | how much of each page lies under what floats over it: who shows the bar says it, the pages read it; null until then. What the system covers isn't in it |

- **`scrolled.down`** changes when the page is scrolled more than 8 points the other way, so a hand that rests makes no bar jump. `scrolled.top` changes
  in each picture: for an effect or a style, and no render.
- **A bar that is small while one scrolls down covers as much as when it is large.** Else the page would move with it, which is a scroll up again.
- `velvet/kit/screens` is one design on this, for a window; the gallery's page "Screens" has another over the same table of pages.
