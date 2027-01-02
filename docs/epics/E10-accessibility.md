# E10: accessibility

**Goal:** a screen reader can read and use every app made with Velvet. Its author does no more than use the kit, or give
`role` and `label` to what they draw themselves. *Done when the showcase can be used with VoiceOver*, and Narrator, NVDA
and Orca read the same tree.

**Status:** decided 2026-12-23: our own on all three systems, behind one format; the names of section 1, with `role` as a
union; the contracts of section 7. The sources, looked up on the same day, are at the end.

## 1. What the tree says

**There today**, in core's element table and `Says`: `role`, `label`, `checked` (also "mixed"), `selected`, `expanded`,
`busy`, `disabled`, `value`, `min`, `max`, `valueText`, and that a field is a password. The kit sets them on its buttons,
switches, sliders, tabs and layers. Nobody hears them: no system is told (section 7 has the state of each step).

**New**, for every tag. SignalX writes the web's `aria-*` and its kit has `label`, `invalid` and `required`, so those names
are kept, without the `aria-`. Where ARIA wants an `id`, a `ref` stands: Velvet has no ids.

| Name | ARIA | Note |
|---|---|---|
| `invalid`, `required`, `readOnly` | the same | `readOnly` is on fields already; its spelling is below |
| `description` | `aria-description` | more than the name: a hint |
| `labelledBy`, `describedBy` | the same | a `ref`, or several |
| `readIn` | near to `aria-owns` | a `ref`: it is read first in that element, and Tab comes to it there, not where it is written. For a bar that lies over its page and so stands behind it in the tree. It counts while that element can be come to and both are in the same dialog |
| `level` | `aria-level` | headings from 1, rows of a tree |
| `count`, `index` | `aria-setsize`, `aria-posinset` | `count` on the list, `index` on the row, from 0 as in `renderItem`. A `List` is a `list` of `listitem`s, unless its `role` is "none". Its rows have no attributes for that, which would cost each that comes into view: `elements.roleOf` and `saysOf` ask the list |
| `sorted` | `aria-sort` | "ascending", "descending" |
| `orientation` | `aria-orientation` | "horizontal", "vertical", where it isn't what the role has by itself. The kit says it of its sliders, tabs, radio groups, dividers and the lines of a `Split` |
| `href` | `<a href>` | a link: what has it and no `role` is a "link", and a press goes there. "https:", "http:" and "mailto:" lead out of the app, one that begins with a single "/" to a place in it (`history`), and any other is none |
| `multiple` | `aria-multiselectable` | several of what is in it may be chosen |
| `popup` | `aria-haspopup` | "menu", "listbox", "dialog", "tree", "grid" |
| `activeItem` | `aria-activedescendant` | a `ref`: the item in question while the focus stays in the field. What has it is looked up when a reader is told, so a `ref` that moves from item to item will do |
| `live` | `aria-live` | "polite", "assertive"; the roles `status`, `log` and `alert` bring it along |
| `silent` | `aria-hidden` | it and all in it are for the eye only |
| `keyShortcuts` | `aria-keyshortcuts` | the keys that do the same, as `keys` takes them: "mod+c". `Menu.Shortcut` gives them to its item, and is `silent` |

**One spelling: `readOnly`,** in core and in the kit. SignalX has both: `readOnly` on its tags, `readonly` on its kit's
controls, beside `maxlength`. Ours are written `maxLength`, `autoFocus`, `iconOnly`, so `readOnly` is the one that fits, and
`readonly` is a word of the language in the very types that declare it. To change: core's `SlideProps` and `ToggleProps`,
the kit's `RadioGroup`, and who uses them. The old spelling is then an error of the compiler.

```tsx
// The kit does this by itself:
<Field.Root invalid={state.wrong}>
  <Field.Label>E-mail</Field.Label>                {/* text; it is no button, as the control is there itself */}
  <Input model={() => state.mail} />               {/* textbox "E-mail" invalid, described by the hint and the error */}
  <Field.Error>There is no @ in it.</Field.Error>  {/* spoken when it appears */}
</Field.Root>

// One's own drawing:
<view role="button" label="Red" onPress={() => pick(RED)} style={swatch(RED)} />
```

A reader can ask a list or table for row n though that doesn't exist yet: "show it" of the list, with the row, counted from 1
(`VUI_ASK_SHOW`, b; 0 is the list itself). It is there after the next picture. No adapter asks so yet.

**A table** needs no names of its own: its `count` is its rows, a row's `index` is which one, a row's `count` is its columns
and a cell's `index` is its column. So rows and columns that don't exist yet are counted too.

**Rules, so that authors need not think of it:**
- A `<text>` is text. A `<view>` without a role, a label or a press is left out, and what is in it moves up.
- One that can be scrolled is a node too, whatever it says: boxes count from there. Not a list whose `role` is "none".
- What has a label and is one thing, a button, an option, a slider, is told without the text in it: that would be said twice.
- What can be pressed and has no role is a `button`. Buttons, tabs, items, cells and the like take their name from the text
  in them; a combobox never does, as in SignalX.
- `role` becomes a union of the names we know. A misspelt one is an error of the compiler, not silence.
- What can be used and has no name is an author's mistake. The inspector shows it, and `stage.unnamed()` lists it for tests.

## 2. Our own adapter on each system

| | Interface | Written in |
|---|---|---|
| Mac | `NSAccessibility` | Objective-C |
| Windows | UI Automation | C, through COM |
| Linux | AT-SPI over `libdbus`, which we open at run time already | C |

Core hands the platform one list of changed nodes, in one format, and knows nothing of the systems. Each adapter keeps a
copy of the tree and answers from it alone. So nothing is fetched and nothing ships beside the app.

**Why not AccessKit,** the library that Zed's GPUI and Godot use: it takes much of this in, but its adapters pass on too
little of it. Read in its main branch:

| All three of ours must pass on | AccessKit: Mac | Windows | Linux |
|---|---|---|---|
| open or closed | **missing** | there | **missing** |
| level | **missing** | there | **missing** |
| place among how many | **missing** | there | there |
| invalid | **missing** | **missing** | **missing** |
| rows and columns of a table | **missing** | **missing** | **missing** |

It takes no pull requests from outside, so its holes would have been ours to wait for. What we take on instead is most work
on Windows and Linux, and three adapters that can drift apart; section 6 has one list of expectations against that.

## 3. What it costs

**Nobody listens: nothing.** No node, no memory for each element, no work in a picture but one `if` where an element
changes. On Linux `libdbus` is opened at run time, as it is today; on Windows UI Automation's library is, at the first question.

| | Somebody is there when |
|---|---|
| Mac | `NSWorkspace.voiceOverEnabled` (it can be observed), or another program asks our view for its children |
| Windows | `WM_GETOBJECT` asks for `UiaRootObjectId` |
| Linux | `IsEnabled` of `org.a11y.Status` is true on the session's bus; it tells when that changes |

The first question on the Mac is answered with an empty window: Velt can't be called in the middle of it. The tree follows
in the same turn, with a notice that the content is another. On Windows the question comes in the middle of a turn too, so
the same is needed there. When the reader goes, the tree goes too, on Linux and the Mac.

**More ask than screen readers,** on Windows above all: probably the touch keyboard and password managers as well. So more
people pay for the tree than those who hear it, and the goals below matter for all of them.

**Somebody listens: what changed.** An element that is made, changed, moved or ended is noted. After the picture core makes
those nodes anew, compares each with what it sent last, and sends the ones that differ in one call. Boxes count from the
node around them, so scrolling changes one node and not each row. Ids carry the element's generation: a freed id used again
is another node.

**Who collects the nodes asks `elements.roleOf(id)` and `elements.saysOf(id)`,** never `role[id]` or `says.of(id)`: a list's
rows carry neither, and would be silent. Nobody collects them yet.

**100,000 rows of which 30 exist** are 30 nodes. The `List` says `count`, each row its `index`, and the reader "row 412 of
100,000". `List` gets a `role` ("list" when not said; `Table` and `TreeView` give theirs) and its rows the fitting one. One
gets past the last row that exists in two ways: by the arrow keys, which in the kit's lists reach every row; or by the reader
itself, for which the `List` makes a page more on both sides while somebody listens, and scrolls along when a row
near the end is to be shown. Whether VoiceOver walks on smoothly there is the first thing to try by hand.

Goals (release, quiet Mac), to be measured in the first task:

| | Goal |
|---|---|
| Nobody listens | no allocation, no difference one can measure |
| The first tree of a page of 1,000 buttons | 5 ms |
| A slider moves, the focus moves | 0.1 ms |
| A list of 100,000 rows scrolls | 0.3 ms a picture |

Where things are is looked at only when it can be another place: after a layout those that it moved, at each picture those that are
moved, turned or stick to an edge. So a list that scrolls, rows of 12 cells, 535 nodes with the page more on both sides, takes 0.10 ms
a picture for what is told (release by Cranelift, a Linux server; it was 0.65). One picture in twenty takes 0.38 ms, over the goal:
those that bring new rows. What could help there: rows that are far from what is seen are told later.

## 4. Text, what speaks by itself, focus, 3D

**Text fields.** The adapter holds a copy of the field's text with its lines and the caret and selection, so that it answers
questions by character, word, line and place without asking Velt. `Field` has the lines and `velvet/text`'s `Breaks` the
words. Typing sends the changed paragraph only. Paragraphs far from what is seen go without the places of their letters.

**Of a password** only the number of characters ever leaves, and there are two locks on that door. Core gives the text that
the field shows, its dots, never the real one. And packages/a11y puts a "•" in place of each unit of whatever text it is
given of a secret field and of all in it, says that it is one word, and leaves out a number as its value.

**What speaks by itself.** A node with `live` is spoken when it appears or its text changes: "polite" waits, "assertive"
interrupts. What is in a window's first tree isn't spoken: it was there when the window came, as with a page that loads. `Field.Error` and a toast bring it along. A toast's time stops while the reader is on it, as SignalX's does
for the pointer and the focus. For what isn't on the screen there is one function:

```tsx
<Button onPress={() => { copy(link); announce("Link copied"); }}>Copy</Button>
```

It is said in the window that has the keyboard, or in the first one. `announce(text, true)` interrupts. In a test without a window
`stage.window.announced` has what was said.

**Focus.** There are two. The keyboard's is core's `Focus`; the reader is told of every move. The reader's own cursor
wanders over everything, text too, and moves the keyboard's focus only when it asks to. In a combobox the focus stays in the
field, and `activeItem` says which item is meant.

**A modal dialog** hides what is below: those nodes are taken out of the tree, not just marked, as readers differ in what
they make of the mark. A popup that isn't modal stands right after its trigger, wherever it is painted. What is closing and
only fades is out at once. A tooltip describes what it belongs to.

**3D.** A `<canvas3d>` with a `label` is one picture (`img`). Things in it that have a `label` are in the tree too, each in the
one it stands in, with the box they cover in the picture, as far as that shows it; those without are not, nor is what is
hidden, itself or by a group around it. What stands behind something else is told all the same. Pressed by a reader, a thing
hears its `onPress` with a `MeshEvent` about itself, whatever is in front of it. While something moves the boxes are looked at
four times a second at most, and once more when it rests; one that shifts by less than a point is no news. All of that only
while somebody listens. What can be pressed and has no `label` stands in `stage.unnamed()`, and `<ViewTools>` warns of it.

```tsx
<canvas3d label="The harbour, from above">
  <mesh label="Crane 4, idle" onPress={() => select(4)} … />
</canvas3d>
```

A game's menus and displays are normal elements, and `announce("Two enemies to the left")` says what only happens in its
world. A custom element that draws many things itself gives nodes of its own through `Custom.parts`, which gives none unless overridden.
Each is a box in the element, and what is there:

```ts
class Chart extends Custom {
  override parts(): readonly CustomPart[] {
    // Asked only while somebody listens. `key` says which it is: the same number is the same bar, wherever it stands by now.
    return this.bars.map((b, i) => ({
      key: b.id, x: this.wide * i, y: this.high - b.high, width: this.wide, height: b.high,
      role: "button", label: b.name, value: b.value, onPress: () => this.open(b.id),
    }));
  }
}
```

One that has elements without a box in it, as a canvas has meshes, gives their `place` and the box, and all else comes from the
element.

One that shows a stage of its own (`Custom.stage`, as tune's `<Preview>` does) says nothing more: what is in that stage stands in the
element that shows it, with its boxes as large as they are seen there. A modal dialog in it shuts out what is below it in that stage,
not what stands around it. What a reader asks is done in that stage; "focus" gives the element the focus here too, so that the keys
go there. Is the element disabled, nothing in it can be used. Missing: an element that is turned and shows a stage has the boxes in
there where they are, and as large, but not turned.

## 5. Actions

They come as an event, are run in the turn, and go the way that keys and pointer go. So an app has nothing to add, and what
is disabled or below a modal dialog refuses. What is disabled is refused already by the adapter (`heard_may`), so that the
reader hears "no" at once; only "show it" is done for it too, as that changes nothing in the app, and who can't see a
disabled button must be able to find it as others do. What is below a modal dialog has no node any more, and nothing can be asked of what isn't there;
an ask that was under way when the dialog opened is refused by core in the turn.

| The reader asks | Core does |
|---|---|
| press | what Enter does: `onPress`, bubbling, without moving the focus |
| up or down a step | the arrow key, given to that element: a slider written for keys just works. Of a `slider` and a `spinbutton` with `onKey` |
| set a value | a field: selects all and types; else `onSetValue`, with the number between `min` and `max` in `e.value`: the kit's `Slider` does with it what a key does that ends there, `onValueCommit` too |
| replace a part of a text | what typing over that part does: `onInput`, `maxLength`, one step of undo, the caret after it |
| open, close | `onToggle`, or where there is none a press, and only when it isn't so already: asked twice to open, it stays open |
| show it | `scrollIntoView`; in a `List` also to a row that doesn't exist yet |
| focus, select text | `focus()`; the field's selection |
| dismiss | Escape, given to that element: closes one layer |
| the context menu | `onContextMenu`, in the middle of the element |

**A part of a text** is what dictation, a braille display and VoiceOver's own typing change (`VUI_ASK_REPLACE`). With the whole
text instead, what the user types at that moment would be lost, and the undo and the caret with it. The places are those of
the text as the reader heard it, in UTF-16. The adapter refuses (`heard_may_replace`) when the field is disabled, read-only
or can't be set, and when the range is the wrong way round, reaches outside the text or cuts a letter of two units. Each
update has a number, and the ask brings that of the update the reader heard. Core refuses when the field's own text has
changed since, whether that was sent yet or not; the range could still fit and be the wrong letters. Nothing else in the
window counts, or each clock would refuse dictation. Core never moves the range. In a password the places are right too, as
there is a dot for each unit, but only core can see whether a letter is cut. The text that comes in is the real one: it goes
into the field, never into the bytes or a log.

What only works by dragging needs another way: `actions={[{ label: "Move up", onPress: () => up() }]}`, which the reader lists.

**What an app writes for this and nothing else:** `onSetValue`, `onToggle` and `actions`. No key and no pointer calls them, so each
does what the key or the press does that comes to the same: the same callbacks, in the same order. Most need none: a press, a
step, a menu, Escape and the focus go the ways that are there. In tests `stage.act("slider", "Volume", "setNumber", { x: 40.0 })` asks
as a reader does.

## 6. Tests that need no reader

**The tree as text**, through core's `Stage`. This is the test each component of the kit gets:

```ts
expect(stage.heard()).toBe(`dialog "Delete the file?" modal
  text "This can't be undone."
  button "Cancel" focused
  button "Delete"`);
stage.act("button", "Delete", "press");
```

**The bytes:** what core sends for a change is compared with a whole tree made anew, over random changes. They must agree.

**Each system's own interface**, with a hidden window and `vui_test_reader(w, on)` instead of a real reader:

| | How it asks | Permission |
|---|---|---|
| Mac | calls the `NSAccessibility` methods of our own view, in the test's process | none; VoiceOver stays off |
| Windows | a UI Automation client on a second thread. It sees a window that is hidden. And one in another process, as real readers are | none |
| Linux | a D-Bus session of the test's own with the AT-SPI registry, asked as Zed's test does | none |

**One list of expectations, so that the three can't drift apart.** `packages/a11y` has one tree written by hand, with every
role and every state in it, and what is to be heard of it as text. Each system's test sends that tree, asks for it through
the system's interface, translates the answers back and writes them in the same form. The text must be the same on all
three. Then the same again after random changes, against the text that `packages/a11y` makes of them itself. What a system has no
word for stands in one table beside the tree, by system and with the reason. A hole is thus written down, and one that
closes fails the test until its line is taken out.

**The kit** has such a test for each component (`packages/kit/tests/heard.velt`), and the gallery one that nothing on its pages is
without a name. A new component gets a line there, beside its pictures. What the kit does by itself:
- A control in a `Field` is called as its label. One with words of its own is called by them, and the label describes it.
- `Dialog` and `Popover` are called by their `Title` and described by their `Description`; a popover or menu without a name by what
  opened it.
- The list of a `Select` or `Combobox` tells which option the keys are on, and a page of `Tabs` is called as its tab.
- `Card.Title` is a heading of level 3, or as its `level` says; in a popup of 2.

What no test shows is how it sounds. That is tried by hand with the owner: the gallery page by page, then the showcase.

## 7. The order of the work

| | Task | Files | Needs | At the same time as | State, 24 December 2026 |
|---|---|---|---|---|---|
| 1 | **The format:** node, roles, comparing, as bytes and as text. No other package needed. | `packages/a11y` | – | 2 | **done** (#120) |
| 2 | **The contract:** the functions and events below, a stand-in that keeps the bytes for tests | `vui.h`, `native/common` | – | 1 | **done** (#120; version 3 with the keys: #134) |
| 3 | **The tree from core:** new attributes, notes of what changed, `heard()`, actions, `announce` | core: `says`, `element`, `stage`, new `heard.velt` | 1 | 4, 5, 6 | **done**: the attributes of section 1, `heard()`, `unnamed()`, what changed told to who listens, fields letter by letter, and all asks, `act()` for tests among them. `announce`, and lists make a page more while somebody listens. A list's row that doesn't exist yet can be shown. Not tried with a real reader (9) |
| 4 | **Mac:** nodes (4a), then fields (4b), then long lists and tables (4c) | `native/mac` | 1, 2 | 3, 5, 6 | **done**: nodes, fields and tables, asked through AppKit in the tests (31 December); not tried with VoiceOver (9) |
| 5a | **Windows: nodes.** Names, roles, states, focus, actions, notices: buttons and menus can be heard | `native/win` | 1, 2 | 3, 4, 6 | **done** (#120, the keys: #134); not tried with a real reader |
| 5b | **Windows: fields,** then **5c long lists** and tables | `native/win` | 5a | 3, 4, 6 | nothing pushed yet |
| 6a | **Linux: nodes,** as 5a | `native/linux` | 1, 2 | 3, 4, 5 | **done** (#109), tried with Orca |
| 6b | **Linux: fields,** then **6c long lists** and tables | `native/linux` | 6a | 3, 4, 5 | **done** (#113, which came in with #134), tried with Orca |
| 7 | **The kit:** each component's `heard()` test, and what it shows to be wrong | `packages/kit`; core's layers and `List` | 3 | 8 | **half**: the parts say their role, name and state, and some tests look at single ones; no `heard()` test, as 3 lacks it |
| 8 | **3D and custom elements** | core's `custom`, `packages/canvas3d` | 3 | 7 | **done**: `Custom.parts`, `<canvas3d>` and what is in it, and the stage that a custom element shows (`Custom.stage`, tune's preview). Not tried with a real reader |
| 9 | **By hand** with VoiceOver, Narrator, NVDA and Orca | – | all | – | not begun |

Tasks 4 to 6 don't wait for core or for each other: the tree written by hand is enough to begin with.

**Core has to have (task 3), beside sections 1 to 5:**
- *An ask that comes too late:* one that was under way when a modal dialog opened, or when its element was disabled or went,
  is refused in the turn, not run. "Show it" is still done for what is disabled. The test queues the asks, opens the dialog,
  and only then lets the turn run: no handler of the app may be called.
- *A part of a text:* "replace" as typing does it, one step of undo and the caret after it. Where a field's text changes, core
  notes the number of the next update (`after(sender.number)`), and refuses an ask when that `isLater` than the ask's. The
  test types one letter before the range, between the ask and the turn: nothing may be written then.
- *No refusal in silence:* the adapter has told the reader "done" by then. So core sends the field's text again as a change,
  though it is what it was, and the reader hears what stands there now. (The `Sender` leaves out what is the same: it needs a
  way to be told so.)
- *Known:* of two changes that a reader makes quickly after each other the second is refused, as the first has changed the
  text. That is the safe side. If it shows with real dictation: core moves the second one's range by what the first changed,
  as long as only the reader's own changes lie between.
- *A password:* the dots that the field shows, never the real text; core's own test looks for that in what it hands on.

**Windows has to have:**
- *Nodes:* one COM object for each node that somebody asked for, holding the id only: `IRawElementProviderSimple` and
  `IRawElementProviderFragment`, on the window's `IRawElementProviderFragmentRoot`. The root is given out at `WM_GETOBJECT`.
  Patterns by what the node is: Invoke, Toggle, ExpandCollapse, SelectionItem, RangeValue, Value, ScrollItem. An object whose
  node is gone answers `UIA_E_ELEMENTNOTAVAILABLE`.
- *The thread:* with `ProviderOptions_UseComThreading` the calls come on the thread that made the objects, if that is a
  single-threaded apartment. Then the tree needs no lock. Today only `drop.c` calls `OleInitialize`, at the first window that
  takes drops; it has to come before the first object too. The calls come while the thread takes messages, so perhaps in the
  middle of a turn: they read the copy and never call Velt.
- *Notices* only while `UiaClientsAreListening`: focus, changed properties, changed structure, and
  `UiaRaiseNotificationEvent` for `announce`. That function stays true when the last reader has gone, so a window is kept up
  to date until it closes.
- *Shortcuts,* once `heard.h` has them (version 3): `AcceleratorKey` will get the text as the web has it (`Control+C`), as
  the W3C's mappings tell browsers. `AccessKey` stays empty. How Narrator reads it a person has still to hear.
- *Fields:* `ITextProvider` and a range object of our own, `ITextRangeProvider`, the largest part of the work.
- *Rows that don't exist yet:* the list answers `IItemContainerProvider` with a stand-in for the row, which has
  `IVirtualizedItemProvider`; its `Realize` becomes our action "show it". Asked for the next one (property 0), that works at
  once. By name it can't: only the app knows the names of rows that don't exist. Grid and Table give rows and columns.

**Linux has to have:**
- *Nodes, in this order:* the bus for accessibility, whose address `org.a11y.Bus` gives, opened on another thread as
  `portal.c` does; `Socket.Embed` to say that we are there; then `Application`, `Accessible`, `Component`, `Action`, `Value`,
  one object path for each id. `portal.c` only asks today: answering, and opening a bus by its address, need more of
  `libdbus`'s functions.
- *Notices:* `StateChanged` (focus too), `PropertyChange`, `ChildrenChanged`, and `Announcement` for `announce`.
- *The cache:* `Cache.GetItems` gives a whole window in one answer, `AddAccessible` and `RemoveAccessible` what came and went. Without
  it a reader asks for each property of each node by itself. It comes with the nodes, not later.
- *Fields:* `Text` and `EditableText`, whose `InsertText` and `DeleteText` are our "replace". They count characters where we
  count UTF-16, so an emoji shifts all that follows: the adapter translates.
- *Long lists:* `Selection`, `Table`, `TableCell`. Level and place among how many go as attributes of the node. It has no
  pattern for rows that don't exist yet; the page more on both sides (section 3) has to do.

**Contracts, changed by the integrator only:**
- **`vui.h` (E1), task 2:** `vui_window_heard(w, bytes, length)` for changed nodes and `vui_window_announce(w, text, urgent)`;
  the events "somebody listens" and "an action", their numbers given by the integrator; `vui_test_reader`. Each
  adapter sees to its threads itself: it is asked on the first one, or guards its copy with a lock. Actions wait in the
  queue of events for the turn.
- **The element table and `IntrinsicElements` (E7), task 3:** the names of section 1. They live in `Says`, so an element that
  uses none pays nothing. `role` as a union may break apps that made up their own names.
- **`Custom` (E7), task 8:** the one new method.
- **`docs/contracts/README.md`:** "Roles" moves from "agreed here" to the contracts.

## Sources

- AccessKit, as read for section 2: [its adapters](https://github.com/AccessKit/accesskit/tree/main/adapters), [who may
  contribute](https://github.com/AccessKit/accesskit/blob/main/CONTRIBUTING.md)
- [Zed's test over AT-SPI](https://github.com/zed-industries/zed/blob/main/nix/tests/a11y_atspi_test.py)
- SignalX: [its kit's page on accessibility](https://github.com/signalxjs/signalxjs.github.io/blob/main/src/pages/zero/docs/accessibility.mdx)
- Is a reader there: [Mac](https://developer.apple.com/documentation/appkit/nsworkspace/isvoiceoverenabled),
  [Windows](https://github.com/MicrosoftDocs/win32/blob/docs/desktop-src/WinAuto/uiauto-howto-expose-serverside-uiautomation-provider.md),
  [Linux](https://wiki.freedesktop.org/www/Accessibility/AT-SPI2/)
- Windows: [what a provider has to have](https://learn.microsoft.com/en-us/windows/win32/winauto/uiauto-serversideprovider),
  [its thread](https://learn.microsoft.com/en-us/windows/win32/api/uiautomationcore/ne-uiautomationcore-provideroptions),
  rows that don't exist yet: [the list](https://learn.microsoft.com/en-us/windows/win32/winauto/uiauto-implementingitemcontainer)
  and [the stand-in](https://learn.microsoft.com/en-us/windows/win32/winauto/uiauto-implementingvirtualizeditem)
- Linux: [AT-SPI's interfaces](https://github.com/GNOME/at-spi2-core/tree/main/xml), with what each is for in their comments
