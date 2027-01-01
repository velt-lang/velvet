# velvet/headless

Components without a look, for every target. Each has its state and what the keys do; what is shown is the app's, by slots. Their files have no
tag (`jsxImportSource` is `velvet/core`), so the same component stands in a window, in a page and in a server's HTML.

**`velvet/kit` doesn't stand on these classes, on purpose.** Its Tabs and seven more controls stand on `velvet/native`'s own `Choice`, which goes
by the order of the elements in the window, asks the window which of them can be used, moves the focus, and renders only the two options that
change. `TabsList` would take over some thirty of its lines and be fed all that at every key. What keeps the two the same is one table of keys,
`tests/keys-table.velt`, run against these classes and against the kit's controls (`packages/kit/tests/same-keys.velt`).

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
      tabIndex={0}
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
