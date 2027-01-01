# velvet/headless

Components without a look, for every target. Each has its state and what the keys do; what is shown is the app's, by slots. Their files have no
tag (`jsxImportSource` is `velvet/core`), so the same component stands in a window, in a page and in a server's HTML.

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
