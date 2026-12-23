# E10: accessibility

**Goal:** a screen reader can read and use every app made with Velvet. Its author does no more than use the kit, or give
`role` and `label` to what they draw themselves. *Done when the showcase can be used with VoiceOver*, and Narrator, NVDA
and Orca read the same tree.

**Status:** decided 2026-12-23: the names of section 1 with `role` as a union, the contracts of section 7, our own adapter
on the Mac and one format of ours before all adapters. **AccessKit on Windows and Linux is recommended and waits for the
owner,** as it is a new library from outside; tasks 1 to 4 don't hang on it. Looked up on the same day; the sources are at
the end.

## 1. What the tree says

**There today**, in core's element table and `Says`: `role`, `label`, `checked` (also "mixed"), `selected`, `expanded`,
`busy`, `disabled`, `value`, `min`, `max`, `valueText`, and that a field is a password. The kit sets them on its buttons,
switches, sliders, tabs and layers. Nobody hears them: no system is told. Two holes to close at once: the trigger of a
`Menu` or a `Popover` never sets `expanded`, and a `List` has no role, nor its rows.

**New**, for every tag. SignalX writes the web's `aria-*` and its kit has `label`, `invalid` and `required`, so those names
are kept, without the `aria-`. Where ARIA wants an `id`, a `ref` stands: Velvet has no ids.

| Name | ARIA | Note |
|---|---|---|
| `invalid`, `required`, `readOnly` | the same | `readOnly` is on fields already; its spelling is below |
| `description` | `aria-description` | more than the name: a hint |
| `labelledBy`, `describedBy` | the same | a `ref`, or several |
| `level` | `aria-level` | headings from 1, rows of a tree |
| `count`, `index` | `aria-setsize`, `aria-posinset` | `count` on the list, `index` on the row, from 0 as in `renderItem` |
| `sorted` | `aria-sort` | "ascending", "descending" |
| `popup` | `aria-haspopup` | "menu", "listbox", "dialog" |
| `activeItem` | `aria-activedescendant` | a `ref`: the item in question while the focus stays in the field |
| `live` | `aria-live` | "polite", "assertive"; the roles `status`, `log` and `alert` bring it along |
| `silent` | `aria-hidden` | it and all in it are for the eye only |

**One spelling: `readOnly`,** in core and in the kit. SignalX has both: `readOnly` on its tags, `readonly` on its kit's
controls, beside `maxlength`. Ours are written `maxLength`, `autoFocus`, `iconOnly`, so `readOnly` is the one that fits, and
`readonly` is a word of the language in the very types that declare it. To change: core's `SlideProps` and `ToggleProps`,
the kit's `RadioGroup`, and who uses them. The old spelling is then an error of the compiler.

```tsx
// The kit does this by itself:
<Field.Root invalid={state.wrong}>
  <Field.Label>E-mail</Field.Label>
  <Input model={() => state.mail} />               {/* textbox "E-mail" invalid, described by the error */}
  <Field.Error>There is no @ in it.</Field.Error>  {/* spoken when it appears */}
</Field.Root>

// One's own drawing:
<view role="button" label="Red" onPress={() => pick(RED)} style={swatch(RED)} />
```

**Rules, so that authors need not think of it:**
- A `<text>` is text. A `<view>` without a role, a label or a press is left out, and what is in it moves up.
- What can be pressed and has no role is a `button`. Buttons, tabs, items, cells and the like take their name from the text
  in them; a combobox never does, as in SignalX.
- `role` becomes a union of the names we know. A misspelt one is an error of the compiler, not silence.
- What can be used and has no name is an author's mistake. The inspector shows it, and `stage.unnamed()` lists it for tests.

## 2. AccessKit, or our own

AccessKit is one tree in Rust with a C library and an adapter for each system. Zed's GPUI and Godot use it.

| | AccessKit | Our own |
|---|---|---|
| State | C library 0.24.0 of 2026-12-06, a release about each month. Two people wrote most of it. | nothing yet |
| Licence | MIT or Apache-2.0, parts BSD (Chromium): fits | – |
| Size | Mac 0.85 MB, Windows 0.36 MB, Linux 23.7 MB as shipped (what stripping saves is not measured) | about nothing |
| To fetch | one archive of 72 MB for all systems, pinned as wgpu-native is | – |
| While nobody listens | no tree; the adapter asks for one when needed | the same |
| Fields | one line and many: caret, selection, words, lines. A run ends at 256 characters (#886). | what `Field` knows already |
| Tables, long lists | takes `row_count` and `row_index`, but no adapter passes them on (#871) | ours to do |
| Mending it | takes no pull requests from outside: an issue with a plan first | at once |

What we need, and whether its main branch passes it on (read in its adapters):

| | Mac | Windows | Linux |
|---|---|---|---|
| open or closed | **missing** (#904) | there | **missing** (#824) |
| level | **missing** (#904) | there | **missing** (#860) |
| place among how many | **missing** | there | there |
| invalid | **missing** | **missing** | **missing** (#858) |
| rows and columns of a table | **missing** | **missing** (#29) | **missing** (#843) |

**Recommendation: our own adapter on the Mac, AccessKit on Windows and Linux, both behind one format of ours.**

- **The Mac** has the most holes, and VoiceOver is how this epic is measured. It is also the easiest to do well: all
  questions come on the first thread, in Objective-C, which `native/mac` is written in, and nothing has to be shipped.
- **Windows and Linux** are where AccessKit saves most. UI Automation asks from other threads through COM, and AT-SPI is
  some ten D-Bus interfaces. Its Windows adapter passes on nearly all we need.
- **The format is the insurance.** Core hands the platform a list of changed nodes and knows nothing of AccessKit. If its
  holes on Linux stay, that adapter is replaced and nothing else changes.

*Against it:* two ways to the same end, which can drift apart; section 6's tests per system are there for that. *The other
choices:* AccessKit everywhere is less work, but VoiceOver then can't tell an open menu from a closed one until they mend
it. A fork of it with the holes closed needs Rust in our builds and releases of our own.

## 3. What it costs

**Nobody listens: nothing.** No node, no memory for each element, no work in a picture but one `if` where an element
changes. AccessKit's library is opened at run time and only when somebody asks, as `libdbus` is today.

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

## 4. Text, what speaks by itself, focus, 3D

**Text fields.** The adapter holds a copy of the field's text with its lines and the caret and selection, so that it answers
questions by character, word, line and place without asking Velt. `Field` has the lines and `velvet-text`'s `Breaks` the
words. Typing sends the changed paragraph only. Paragraphs far from what is seen go without the places of their letters. Of
a password only the number of characters ever leaves core.

**What speaks by itself.** A node with `live` is spoken when it appears or its text changes: "polite" waits, "assertive"
interrupts. `Field.Error` and a toast bring it along. A toast's time stops while the reader is on it, as SignalX's does
for the pointer and the focus. For what isn't on the screen there is one function:

```tsx
<Button onPress={() => { copy(link); announce("Link copied"); }}>Copy</Button>
```

**Focus.** There are two. The keyboard's is core's `Focus`; the reader is told of every move. The reader's own cursor
wanders over everything, text too, and moves the keyboard's focus only when it asks to. In a combobox the focus stays in the
field, and `activeItem` says which item is meant.

**A modal dialog** hides what is below: those nodes are taken out of the tree, not just marked, as readers differ in what
they make of the mark. A popup that isn't modal stands right after its trigger, wherever it is painted. What is closing and
only fades is out at once. A tooltip describes what it belongs to.

**3D.** A `<canvas3d>` is one picture with a name. Things in it that have a `label` are in the tree too, with the box they
cover on the screen; those without are not. Their boxes are looked at again ten times a second at most, and only while
somebody listens.

```tsx
<canvas3d label="The harbour, from above">
  <mesh label="Crane 4, idle" onPress={() => select(4)} … />
</canvas3d>
```

A game's menus and displays are normal elements, and `announce("Two enemies to the left")` says what only happens in its
world. A custom element that draws many things itself, a chart for example, gives nodes of its own through a new method of
`Custom`, which gives none unless overridden.

## 5. Actions

They come as an event, are run in the turn, and go the way that keys and pointer go. So an app has nothing to add, and what
is disabled or below a modal dialog refuses.

| The reader asks | Core does |
|---|---|
| press | what Enter does: `onPress`, bubbling, without moving the focus |
| up or down a step | the arrow key, given to that element: a slider written for keys just works |
| set a value | a field: selects all and types; the kit's `Slider`: the value, then `onValueCommit` |
| open, close | presses the trigger if it isn't so already; in a tree the right or left arrow |
| show it | `scrollIntoView`; in a `List` also to a row that doesn't exist yet |
| focus, select text | `focus()`; the field's selection |
| dismiss | Escape, given to that element: closes one layer |
| the context menu | `onContextMenu`, in the middle of the element |

What only works by dragging needs another way: `actions={[{ label: "Move up", onPress: up }]}`, which the reader lists.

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
| Mac | calls the `NSAccessibility` methods of our own view, in the test's process, as AccessKit's own tests do | none; VoiceOver stays off |
| Windows | a UI Automation client on a second thread. *To find out: does it see a window that is hidden?* | none |
| Linux | a D-Bus session of the test's own with the AT-SPI registry, asked as Zed's test does | none |

What no test shows is how it sounds. That is tried by hand with the owner: the gallery page by page, then the showcase.

## 7. The order of the work

| | Task | Files | Needs | At the same time as |
|---|---|---|---|---|
| 1 | **The format:** node, roles, comparing, as bytes and as text. No other package needed. | `packages/a11y` | – | 2 |
| 2 | **The contract:** the functions and events below, a stand-in that keeps the bytes for tests | `vui.h`, `native/common` | – | 1 |
| 3 | **The tree from core:** new attributes, notes of what changed, `heard()`, actions, `announce` | core: `says`, `element`, `stage`, new `heard.velt` | 1 | 4, 5, 6 |
| 4 | **Mac:** nodes, then fields, then long lists | `native/mac` | 1, 2 | 3, 5, 6 |
| 5 | **Windows** through AccessKit | `native/win`, `native/common`, `fetch-native.sh` | 1, 2 | 3, 4 |
| 6 | **Linux** through AccessKit | `native/linux`; shares the bridge with 5, which comes first | 1, 2, 5's bridge | 3, 4 |
| 7 | **The kit:** each component's `heard()` test, and what it shows to be wrong | `packages/kit`; core's layers and `List` | 3 | 8 |
| 8 | **3D and custom elements** | core's `custom`, `packages/canvas3d` | 3 | 7 |
| 9 | **By hand** with VoiceOver, Narrator, NVDA and Orca | – | all | – |

Tasks 4 to 6 don't wait for core: a tree written by hand in the new format is enough to begin with. Tasks 5 and 6 wait for
the owner's word on AccessKit.

**To check in task 5:**
- AccessKit has two adapters for Windows. The one that subclasses the window has to be made before the window shows, which
  rules out opening the library only when somebody asks. The other is fed from our own `WM_GETOBJECT`: is it enough?
- What it answers to the first question, before there is a tree, and that the tree is noticed when it comes.
- Who asks on a normal Windows without a screen reader, and how often.
- Whether UI Automation sees a hidden window (section 6). This is tried first.
- Its licence texts go with every app that ships it: E15 has to know.

**Contracts, changed by the integrator only:**
- **`vui.h` (E1), task 2:** `vui_window_heard(w, bytes, length)` for changed nodes and `vui_window_announce(w, text, urgent)`;
  the events "somebody listens" and "an action", their numbers given by the integrator; `vui_test_reader`. AccessKit calls
  back from other threads on Linux, and may on Windows, and only `vui_wake` is safe there: actions need a queue with a lock.
- **The element table and `IntrinsicElements` (E7), task 3:** the names of section 1. They live in `Says`, so an element that
  uses none pays nothing. `role` as a union may break apps that made up their own names.
- **`Custom` (E7), task 8:** the one new method.
- **`docs/contracts/README.md`:** "Roles" moves from "agreed here" to the contracts.

**For the owner:** AccessKit on Windows and Linux, and whether we write its holes there to them as issues. Nothing is sent
until then.

## Sources

- AccessKit: [its state and licence](https://github.com/AccessKit/accesskit), [the C library's
  releases](https://github.com/AccessKit/accesskit-c/releases) (sizes read from the archive of 0.24.0), [who may
  contribute](https://github.com/AccessKit/accesskit/blob/main/CONTRIBUTING.md), and its issues
  [#29](https://github.com/AccessKit/accesskit/issues/29), [#824](https://github.com/AccessKit/accesskit/issues/824),
  [#843](https://github.com/AccessKit/accesskit/issues/843), [#858](https://github.com/AccessKit/accesskit/issues/858),
  [#860](https://github.com/AccessKit/accesskit/issues/860), [#871](https://github.com/AccessKit/accesskit/issues/871),
  [#886](https://github.com/AccessKit/accesskit/issues/886), [#904](https://github.com/AccessKit/accesskit/issues/904)
- Who uses it: [Godot 4.5](https://godotengine.org/releases/4.5/), [Zed's test over
  AT-SPI](https://github.com/zed-industries/zed/blob/main/nix/tests/a11y_atspi_test.py)
- SignalX: [its kit's page on accessibility](https://github.com/signalxjs/signalxjs.github.io/blob/main/src/pages/zero/docs/accessibility.mdx)
- Is a reader there: [Mac](https://developer.apple.com/documentation/appkit/nsworkspace/isvoiceoverenabled),
  [Windows](https://github.com/MicrosoftDocs/win32/blob/docs/desktop-src/WinAuto/uiauto-howto-expose-serverside-uiautomation-provider.md),
  [Linux](https://wiki.freedesktop.org/www/Accessibility/AT-SPI2/)
- [Rows that don't exist yet, on Windows](https://learn.microsoft.com/en-us/windows/win32/winauto/uiauto-workingwithvirtualizeditems):
  a pattern of its own, which AccessKit doesn't have; arrow keys and scrolling work without it
