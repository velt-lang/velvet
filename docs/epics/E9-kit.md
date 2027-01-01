# E9: component kit

**Folder:** `packages/kit` (velvet/kit), `apps/gallery`. **Goal:** what an app's author sees first: components that look
finished, are pleasant to write, and can be made one's own. **Done when:** every component below works by keyboard
alone, has its gallery page and its pictures in light and dark, and an app can change its look without copying it.

```tsx
import { Button, Checkbox, Switch, ThemeProvider } from "velvet/kit";

<Button color="error" variant="soft" size="sm" onPress={remove}>Delete</Button>
<Button loading={saving.value} onPress={save}>Save</Button>
<Checkbox model={() => state.agreed}>Accept the terms</Checkbox>
<Switch model={() => state.wifi} onCheckedChange={(on) => connect(on)}>Wi-Fi</Switch>
```

**An app that is shipped and uses a few components takes them by name:** `import { Button } from "velvet/kit/button"`, the
file's name in `packages/kit/src`. It is the same component, and both ways can stand in one app. From the index an app gets the
whole kit today, used or not: 74 MB with two components, 31 MB by name (release, Cranelift, Linux; LLVM 42 and 19 MB), a release
build of twice the time and 13 MB more memory; it starts as fast. The code
editor, which uses three, went from 116 to 95 MB so. A page for a browser can only be built by name. While
developing, and for an app that uses much of the kit, the index is the shorter way. (velt #7647.)

The names are those of SignalX's `zero`, which splits things as we do: behaviour in one library, looks in another on top.

## Rules

- **Behaviour without looks is core's**, as the layers are. The kit gives it looks, and nothing else.
- **Theme roles only.** No colour, size of text or length of its own in a component; what isn't a role is worked out
  from one, in one place (`skin.velt`).
- **By keyboard alone.** Each has a role and a name for assistive technology (as text in `tests/heard.velt`), a focus ring that only the keyboard shows,
  and looks for disabled and for less motion. Text has a contrast of 4.5 to what is behind it, the edge or mark of a
  control 3: a test works that out for both themes.
- **A change of theme is seen at once**, in everything, also halfway through a motion.
- **Nothing changes, nothing is spent.** The style of a kind of button is one object, shared by all of them. No timers;
  hover and press are states of a style where they can be, and render one small component where they can't.
- **An app changes a look in three steps, each only if the one before isn't enough:** a theme of its own
  (`{ ...LIGHT, primary, radius: 2.0 }`), then `looks` on `ThemeProvider` for all of a kind, then `style` on one.
  Looks may be made of others by a spread (`{ ...LOOKS, card }`), best as constants: they are known by the object they are. For
  something else altogether it takes core's behaviour and draws it itself.
- **A `Look` can't be changed in place:** it is a struct. Another one is `{ ...look, size: "sm" }`.

## Names, and where we differ from `zero`

| `zero` | Here | Why |
|---|---|---|
| `color`, `variant` (`solid`, `outline`, `soft`, `ghost`), `size` (`xs` … `xl`), `loading`, `disabled` | the same | |
| `model`, `defaultChecked`, `onCheckedChange`; `defaultValue`, `onValueChange`, `onValueCommit` | the same | |
| `<Button.Root>`, `<Checkbox.Root>`, `<Slider.Root>` with its track and thumb, `<Progress.Root>` | `<Button>`, `<Slider>`, `<Progress>`; `RadioGroup.Root` and `.Item`, `Tabs.Root`, `.List`, `.Tab`, `.Panel`, `Card.Root` … where there are parts to place | One part needs no name |
| `<Slider>` with several values | `RangeSlider`, with `{ low, high }` | Another type of model, and in JSX Velt passes by the overloads that would tell them apart (velt #6455). Two is what is asked for. A struct, not a pair: a model that is one makes all controls take more memory |
| `Slider.Thumb label` | `labels={["Lowest price", "Highest price"]}` | The thumbs are no parts to place |
| `marks`, `Slider.ThumbValue` | later | |
| `Tabs.Indicator` | each `Tabs.Tab` brings it | It goes from tab to tab by itself |
| `Menu.CheckboxItem`, `Menu.RadioGroup`, `Menu.RadioItem` | the same; a `CheckboxItem` needs no `value`, and the slot `mark` draws another mark | As with our `Menu.Item`: `value` is for the root's `onSelect` |
| `Dialog.Cancel`, `role="alertdialog"` of `Dialog.Root` | the same | |
| Arrows of a popup | not there yet | |
| `Badge.Dot`, `Divider.Label` | what stands between the tags | |
| `Divider` | the same, not `Separator` | |
| `onClick` | `onPress` | Core's name: a key does it too |
| `asChild`, `class`, `name`, `form` | not there | They are about HTML |
| `mods={{ "icon-only": true }}` | `iconOnly` | A design system there names its own; ours is one |
| Colours `primary`, `neutral`, `info`, `success`, `warning`, `error` | the same | |
| Colours `secondary`, `accent` | not there | Two more brand colours that say nothing by themselves |
| `*-content`, `*-soft-content` | `onPrimary`, `primaryText` | `on…` is what our theme says already |
| `ThemeProvider theme={name \| null}` | `theme={DARK}`, `null`: as the OS says | A theme is a value here, not a style sheet with a name |

## The theme (a contract: proposed here)

A struct, so that it is compared by value and can't be changed by accident. Two names change (`accent`, `danger`), one
example uses them.

| | Roles | |
|---|---|---|
| Ground | `background`, `surface`, `raised`, new `sunken` | `sunken`: the track of a switch or slider, the list of tabs |
| Lines | `line`, new `edge` | `line` parts things and may be faint; `edge` is all one sees of an empty checkbox: contrast 3 |
| Text | `text`, `muted` | |
| Six colours, each of three roles | `primary`, `onPrimary`, `primaryText`, and so for `neutral`, `info`, `success`, `warning`, `error` | A fill, what is written on it, and that colour as text on any ground. Were `accent`, `onAccent`, `danger`, `onDanger` |
| | `focus`, `shadow`, new `scrim` | `scrim`: over the window behind a dialog |
| Corners | new `radiusSmall`, `radius`, new `radiusLarge` | A checkbox, a button, a card |
| Sizes | new `unit` (4) | A control is 6, 7, 8, 10 or 12 of them high: 24 to 48 points, 32 for `md` |
| | `space` | All room inside and between is a share of it: one number makes an app denser |
| Text sizes | new `textXs`, `textSm`, `fontSize`, new `textLg`, `textXl`, `text2xl` | 11, 12, 14, 16, 20, 28 |
| Time | new `quick` (0.12 s) | Colours under the pointer. What moves is a spring |

Not roles, but worked out: `soft` fills are 10 % of the colour (16 % on a dark ground); under the pointer a fill goes 8 % away from what is
written on it, pressed 16 %, so its text never gets harder to read; disabled is 45 % of all of it (60 % on a dark ground).

Today's dark theme has white on `accent` with a contrast of 3.7 and on `danger` with 3.9: both get darker fills.

## Components, in order

Each as an app writes it. "From core" is what isn't there yet. What stands in `looks` after a part is its name there.

Where it stands: of 1a the tests and pictures have run, the breaks of its tests not yet, nor its last changes (a check mark
that draws itself). 1b and 1c are written and pass `velt check`; no test of theirs has run, nor has the gallery been
built with them. Nothing of step 2 is begun.

### 1a: `Button`, `Checkbox`, `Switch`

```tsx
<Button color="error" variant="soft" onPress={remove}>Delete</Button>
<Checkbox model={() => state.agreed} indeterminate={some}>Accept the terms</Checkbox>
<Switch model={() => state.wifi} onCheckedChange={(on) => connect(on)}>Wi-Fi</Switch>
```

From core: nothing. Looks: `button`; `checkbox`, `checkboxControl`; `switch`, `switchControl`, `switchThumb`.

### 1b: `RadioGroup`, `Tabs`, `Slider`, `Progress`, `Spinner`, `Card`, `Badge`, `Divider`

```tsx
<RadioGroup.Root model={() => state.plan} label="Plan">
  <RadioGroup.Item value="free">Free</RadioGroup.Item>
  <RadioGroup.Item value="pro">Pro</RadioGroup.Item>
</RadioGroup.Root>

<Tabs.Root model={() => state.page}>
  <Tabs.List label="Settings">
    <Tabs.Tab value="general">General</Tabs.Tab>
    <Tabs.Tab value="sound">Sound</Tabs.Tab>
  </Tabs.List>
  <Tabs.Panel value="general">…</Tabs.Panel>
  <Tabs.Panel value="sound">…</Tabs.Panel>
</Tabs.Root>

<Slider label="Volume" max={11.0} step={0.5} model={() => state.volume} onValueCommit={(v) => save(v)} />
<RangeSlider label="Price" labels={["Lowest price", "Highest price"]} model={() => state.price} />
<Progress label="Files" value={done.value} max={all.value} />
<Spinner label="Loads" />

<Card.Root>
  <Card.Title>Backup</Card.Title>
  <Card.Description>Every night at three.</Card.Description>
  <Card.Footer><Button size="sm">Change</Button></Card.Footer>
</Card.Root>
<Badge color="success" variant="soft">New</Badge>
<Divider>or</Divider>
```

The two thumbs of a `RangeSlider` never pass each other, and keep `minStepsBetweenThumbs` steps between them. Each is a
slider of its own for Tab and for a reader, whose least and most are how far the other one lets it go; Home and End go there.
A press takes the nearer one, and where both stand on one spot, the one that can go the way the pointer goes. Two in the
wrong order, or beyond `min` and `max`, is shown within them, and nothing is written until the user moves a thumb.

From core: nothing; `Choice` (one of several), `Slide` (a number by pointer and keys) and `SlidePair` (two of them) came with this step. Looks: `radio`,
`radioControl`; `tab`, `tabIndicator`; `slider`, `sliderTrack`, `sliderThumb`; `progress`, `progressRange`; `card`; `badge`.

### 1c: the looks of `Menu`, `Dialog`, `Popover`, `Tooltip`

```tsx
<Menu.Root onSelect={(what) => act(what)}>
  <Menu.Trigger>Actions</Menu.Trigger>
  <Menu.Popup>
    <Menu.Item value="copy">Copy<Menu.Shortcut keys="mod+c" /></Menu.Item>
    <Menu.Separator />
    <Menu.Item value="delete" color="error">Delete</Menu.Item>
  </Menu.Popup>
</Menu.Root>

<Dialog.Root role="alertdialog" model={() => state.asks} onClose={(why, value) => { if (value === "yes") remove(); }}>
  <Dialog.Popup label="Delete the file?">
    <Dialog.Title>Delete the file?</Dialog.Title>
    <Dialog.Footer>
      <Dialog.Cancel>Keep it</Dialog.Cancel>
      <Dialog.Close value="yes" color="error" variant="solid">Delete</Dialog.Close>
    </Dialog.Footer>
  </Dialog.Popup>
</Dialog.Root>

<Popover.Root placement="bottom-start">
  <Popover.Trigger>Filters</Popover.Trigger>
  <Popover.Popup>…</Popover.Popup>
</Popover.Root>

<Tooltip.Root>
  <Tooltip.Trigger><Button iconOnly label="Save"><SaveIcon /></Button></Tooltip.Trigger>
  <Tooltip.Popup>Save the file</Tooltip.Popup>
</Tooltip.Root>
```

A menu can hold choices too, which leave it open, so that one can set several; `closeOnSelect` on the item closes it, and the
root's says nothing about them. The arrows only move, also from one `RadioItem` to the next. A `RadioItem` that is chosen
already and is pressed tells the root's `onSelect`, and no `onValueChange`.

```tsx
<Menu.CheckboxItem model={() => state.grid}>Show the grid</Menu.CheckboxItem>
<Menu.RadioGroup model={() => state.sort} label="Sort by">
  <Menu.RadioItem value="name">Name</Menu.RadioItem>
  <Menu.RadioItem value="date">Date</Menu.RadioItem>
</Menu.RadioGroup>
```

The mark, a tick or a dot, keeps its room when there is none, so these texts are in line; plain items beside them aren't
moved in, as in `zero`.

A dialog with `role="alertdialog"` interrupts, to ask before something is lost: a press beside it doesn't close it, and
`Dialog.Cancel`, the answer that changes nothing, has the focus first, so that Enter does no harm. `onClose` is told "cancel".

From core: typing finds an item, and a safe way across the corner to a menu in a menu. Looks: `menu`, `menuItem`,
`dialog`, `popover`, `tooltip`; what opens or closes is a `button`.

### 1d: `Row`, `Column`, `Stack`, `Spacer`, `Center`

```tsx
<Row gap={12.0} align="center">
  <text>Report.pdf</text>
  <Spacer />
  <Button>Open</Button>
</Row>
<Column gap={8.0} style={{ padding: 16.0 }}>…</Column>
<Stack align="end" justify="end"><Photo /><Badge>New</Badge></Stack>
<Center><Spinner label="Loads" /></Center>
```

| | Its own props | Is the same as |
|---|---|---|
| `Row`, `Column` | `gap`, `align`, `justify`, `wrap`, with a style's words and defaults | `<view style={{ direction: "row", gap: 12.0, align: "center" }}>` |
| `Stack` | `align` up and down, `justify` across: "stretch" when not said | `<view style={{ flow: "stack", align: "end", justifyItems: "end" }}>` |
| `Spacer` | none: all the room that is left | `<view style={{ grow: 1.0, basis: 0.0 }} />` |
| | `size`: so many points, along whatever it is in, and none given up | `<view style={{ basis: 24.0, shrink: 0.0 }} />` |
| `Center` | none | `<view style={{ align: "center", justify: "center", grow: 1.0 }}>` |

- **`Row` centres nothing by itself.** As in a `<view>` what is in it is as high as the row; `align="center"` centres it.
- **`Center` takes the room that is left** in what it is in, or it would be as high as its child, with no middle to go to. Beside
  others in a `Row` it moves them aside; `style={{ grow: 0.0 }}` undoes that.
- **`Stack` lays its children over each other**, later ones on top, and is as large as the largest each way. One of them goes
  elsewhere by its own `alignSelf` and `justifySelf`; an absolute one counts for nothing in the size.
- A `Spacer` in a row with a `gap` has that on both sides of it.
- Each takes all that a `<view>` takes, `ref`, `role` and the handlers too. Its `style` wins over the short props.
- They need no `ThemeProvider`, and there is no word for them in `looks`: they have no look.
- A row begins at the left: a style has no direction of writing yet.

They are plain functions that give a `<view>`: no component, no element of their own. `viewOf` (`view.velt`) hands on what was
set, and rows that say the same share one style. What one costs beside the `<view>`, both with two children, in instructions
(release with Cranelift, Linux) and in blocks of memory (`packages/heapcount/tests/rows.test.velt` has the limits):

| | Made | Rendered again | Blocks more |
|---|---|---|---|
| `Row` | 61,800, the `<view>` 50,000 | 30,600, the `<view>` 29,100 | 2 |
| `Row` with a `style` | 72,100, the `<view>` 50,100 | 52,100, the `<view>` 30,300 | 4 |
| `Spacer` | 36,700, the `<view>` 26,200 | 20,000, the `<view>` 19,700 | none |

A `style` that never changes belongs outside the render, a constant beside the component: `const WIDE: Style = { … }` and
`<Row style={WIDE}>`. The kit keeps what comes of its own style and such a one (`over.velt`). One written in the render is
another object each time, and the two are put into one anew. 1,000 of each rendered again (release, Linux): `Row` 4.1 ms with
a constant and 8.0 with a written one, `Button` 11.9 and 21.8.

### 2a: `Input`, `Textarea`, `NumberInput`, `Field`

```tsx
<Field.Root required validate={() => state.email.includes("@") ? null : "This is no address."}>
  <Field.Label>Email</Field.Label>
  <Input model={() => state.email} placeholder="you@example.com" slots={{ start: () => <MailIcon /> }} />
  <Field.Description>We write once a month.</Field.Description>
  <Field.Error />
</Field.Root>
<Textarea label="About you" model={() => state.about} minRows={2} maxRows={8} />
<NumberInput label="Quantity" min={0.0} max={99.0} model={() => state.quantity} />
```

Any control of the kit takes over what its field says (`disabled`, `readOnly`, `required`, `invalid`, `size`), and a press on
the label is one on the control: a checkbox changes, a text gets the focus.

`validate` says what is wrong, or null. It is asked when the focus leaves the field, and from then on at each change
until it is right; `validateOn="change"` asks always, `"submit"` when the app calls `validate()` of the field's `ref`:

```tsx
const email = ref<FieldHandle>();
const send = () => {
  if (email.current?.validate() === true) { … } else { email.current?.focus(); }
};
```

What is disabled, by the field or by itself, is right as it is: `validate()` is true and nothing is shown, until it isn't
disabled any more. `reset()` of the `ref` forgets that anybody was there: for a form that is emptied after it was sent.

An empty number is `null`, not 0, so its state is an `f64 | null`. What is typed gets to the model when the focus leaves, by
Enter, or when the field is asked to `validate()`, not while `-` or `1e` stands there; the arrows and the two buttons step it,
which can be held. A shortcut (Command-S) finds in the model what was typed, if it is a number that is taken as it stands.
A button that saves and leaves the focus where it is: call `validate()` first, or move the focus.

| `zero` | Here | Why |
|---|---|---|
| `Input.Root`, `.Control`, `.Input`, `.Adornment`, `.Affix` | `Input` with the slots `start` and `end` | One part needs no name |
| `Input.ClearTrigger`, `.VisibilityTrigger`, `model:visible` | a `Button` in the slot `end`; `type` changes | It leaves the focus in the text by itself |
| `Input.Label` … | `label`, or a `Field.Label` | |
| `Field.Error match="tooShort"` … | `Field.Error` shows what `validate` said, or what stands in it | `match` is about what a browser checks |
| `validateOn` is `submit` | `blur` | There is no `<form>` to be sent |
| `maxlength`, `autofocus` | `maxLength`, `autoFocus` | As core's fields have them |
| `pattern`, `minlength`, `inputmode`, `spellcheck`, `autocomplete` … | not there | The browser's |
| `NumberInput.IncrementTrigger` … | the two buttons are part of it | |
| `NumberInput allowWheel`, `locale`, `formatOptions` | `format` and `parse` | Until Velt has `Intl` |

From core: `Amount` (a number that is typed or stepped) and `Repeat` (what goes on while a button is held); in `Says`: `invalid`
and `required`. The field keeps refs of its label, and of each hint and each error in it, for E10's `labelledBy` and `describedBy`.
Looks: `input` (the box, for all three), `inputText`, `numberStep`, `fieldLabel`, `fieldDescription`, `fieldError`.

### 2b: `Select`, `Combobox`

```tsx
<Select items={countries} itemKey={(c) => c.code} itemLabel={(c) => c.name}
  model={() => state.country} placeholder="Pick a country" />
<Combobox items={countries} itemKey={(c) => c.code} itemLabel={(c) => c.name}
  model={() => state.country} emptyText="No match" slots={{ item: (c) => <Flag of={c} /> }} />
```

The model holds the item, as in `zero`; `itemValue` says otherwise, and null is none. `itemGroup` gives headings, the slot
`item` draws one's own rows. The popup is a `List`, so 10,000 items are no matter.

The focus stays in the field while the keys move on in the list. What each key does is one table for each of the two, in
`packages/kit/tests/select.velt`, with what SignalX and the web's pattern have there and why ours is as it is. In short:
one chooses only by Enter, Space or a press; Escape and Tab leave everything as it was; who empties a `Combobox` and leaves it
wants none.

| `zero` | Here | Why |
|---|---|---|
| `Select.Root`, `.Trigger`, `.Value`, `.Popup`, `.Item` … | `Select` | It takes data; parts by hand when an app needs them |
| `filter` gets the item and the text, or is `false` | the same | |
| `autoHighlight` | always: Enter takes the first that fits | |
| `virtual` | always | A `List` |
| `multiple` | `MultiSelect`, `MultiCombobox` | The model is another type, and in JSX Velt passes by the overloads that `zero` tells them apart with |
| `clearable`, with `Select.ClearTrigger`, `Combobox.ClearTrigger` and their `label` | `clearable`, `clearLabel` | One part needs no name |
| Tab comes by the cross of a `Select` | Delete and Backspace on the closed one do the same | One stop for one control, as with the tags |
| `allowCustom`, `inlineComplete`, `loading`, `trigger` | later | |
| `model:open`, `model:inputValue` | `defaultOpen`, `onOpenChange`, `onInputValueChange` | later, if an app has to open it |

**Several**: the model is an array, in the order they were chosen, and each change gives it a new one.

```tsx
<MultiSelect items={countries} itemValue={(c) => c.code} itemLabel={(c) => c.name}
  model={() => state.codes} slots={{ value: (codes) => <text>{codes.length} countries</text> }} />
<MultiCombobox items={countries} itemKey={(c) => c.code} itemLabel={(c) => c.name} model={() => state.countries} />
```

A choice adds an item or takes it away, and the list stays open. Escape, Tab and a press elsewhere close it and undo nothing.
What is chosen and isn't among the `items` any more, as when a server filters them, stays chosen. A `Field`'s `validate` is
given their keys with commas, or null. A value that the app's array has twice is shown once; the array stays as it is until that one
is taken away, which takes both.

A closed `MultiSelect` shows the labels with commas, or what the slot `value` draws. A letter opens it at the item that it finds:
choosing what one doesn't see might take it away. Alt+Up only closes it. For a reader the box has the labels as its value.

In a `MultiCombobox` each is a tag before the text, and the box grows by lines. A choice empties the text, and so does leaving.

| On a tag | |
|---|---|
| (from an empty text) Backspace, Left | to the last tag. A Backspace that is held goes no further than the text |
| Left, Right, Home | from one to the next; from the last back to the text |
| End, Escape | to the text |
| Down, Up | to the text, and open the list |
| Backspace, Delete | take it away; the focus goes to the one before, or to the one that takes its place |
| A letter | goes on in the text |

| `zero` | Here | Why |
|---|---|---|
| Left at the start of a text goes to the tags | only when the text is empty | The text is dropped when the focus leaves it; it isn't to be lost by an arrow |
| `Combobox.Tag`, `.TagLabel`, `.TagRemove`, the slot `tag` | later | The look is `looks.tag` |
| `label` of `TagRemove` | `removeLabel` | "Remove", before the tag's text |

From core: `Picker` (the list beside a field, without looks: open, the one in question, the keys) and `Finder` (typing finds
by how a name begins, as in a menu). Looks: `listbox`, `listboxItem`, `tag`, `clear`; the box is an `input`.

### 2c: `Toast`

```tsx
<Toast.Viewport placement="bottom-end" />                 // once, near the app's root

const toast = useToaster();                               // in a setup
toast.create({ title: "Saved", color: "success" });
toast.create({ title: "Deleted", action: { label: "Undo", onPress: undo } });
```

In `zero` one calls `toast()` from anywhere; here it is asked for in a setup, as all that is provided. Without a provider the
program has one, so an app needs only the viewport.

**What goes where.** Core gets `Toasts`, the queue by the window's clock, which knows ids, times and why one goes, and
nothing of what a toast shows: it is given a function that draws it. And `ToastStack`, where they stand: a layer over all
others, the pointer, the focus and the keys. The kit has `Toaster` with titles, colours and actions, and the looks `toast`.

**In several windows**, each with a viewport, they are seen in one: the one that is used, or was last. They go along when another
is, with the time that is left, and when that one closes. While none is used the time stands still.

**Its times**, in milliseconds, as a tooltip's delays:

| | Here | `zero` |
|---|---|---|
| How long one stays | 5,000, or its own `duration`; `Infinity`: until it is closed | the same |
| It begins | when it is seen, not while it waits for room | the same |
| How many at once | 5 (`max`, at least 1); the others wait in the order they came | the same |
| It stands still for all, and goes on with what was left | while the pointer is on one, the focus is in one, a finger holds one, or the window hasn't the keyboard | the same, and while the page is hidden |
| After that at least | 1,000: it isn't to go just as one lets go of it | what was left, however little |
| `update` with a `duration` | its time begins anew; without one it runs on | the same |
| `create` with an `id` that is there | changes that one | the same |
| What came, what goes | enters and leaves by its style; the others glide to their new places; with less motion at once | the design's |

**Its keys and presses.** The focus never comes by itself, nor by a press on a button of
a toast: whoever types goes on typing.

| | On one of them, or in it | Elsewhere |
|---|---|---|
| F8 (`hotkey`, `null` for none) | the next older one, round | to the newest. With none there, and under a modal dialog, it is the app's |
| Tab, Shift+Tab | to its buttons, then to the next one's; after the last out of the stack | comes by them last, as they are the last in the window |
| Escape | closes this one, and nothing else | not theirs: it closes the topmost layer below them |
| Enter, Space | on a button its press; on the toast nothing | |
| A press on the action | its `onPress`, then it closes; `e.stop()` keeps it. `zero` leaves it open, though "Undo" has been done then | |
| A press on the cross | closes it | |
| A press beside them | | not theirs: it closes no toast. One on a toast closes a menu or popover below, as any beside those does, and no modal dialog |
| Dragged to its side of the window | goes with 50 points or by a quick flick, and glides back otherwise. The other way it gives a little. One that begins on a button presses nothing, as with all that can be dragged | |

**Where the focus goes** when the one that has it closes: to the next in the stack, else to the one before, and from the last
back to where it was before it came to them.

**Why it went**, for `onDismiss`, once: "timeout", "close", "action" (`zero` has none, as it stays), "escape", "swipe",
"program" (`zero`: "programmatic").

**Over a modal dialog** a toast is seen, also one that came after it, and can be pressed, which closes nothing below. Its keys stay
the dialog's. The stack is the only layer that is over all others; a menu or tooltip that a toast opens goes over the toast.

**For a reader**: the stack is a `region` called "Notifications". A toast is a `status`, which waits until one has read on, or with
`role: "alert"` an `alert`, which interrupts. Its time is to stand still while the reader is on it, too: when E10 can tell.

**The order of the work:** the queue with its clock; the stack with its layer, places and focus; the kit's looks, page and
pictures; dragging; `toast.promise(p, { loading, success, error })`, one toast that says how a promise went.
Later, if somebody asks: a stack that lies in cards until the pointer comes, other directions to drag in.

### 2d: `Table`, then `TreeView`

```tsx
<Table label="Orders" items={shown} itemKey={(o) => o.id} fixedColumns={1} selection="many" model={() => state.chosen}
  model:sort={() => state.sort} empty="No orders" loading={state.loading}
  columns={[
    { key: "name", title: "Name", width: 200.0, sortable: true, text: (o) => o.name },
    { key: "sum", title: "Sum", width: 90.0, align: "end", sortable: true, text: (o) => o.sum.toFixed(2) },
    { key: "state", title: "State", width: 100.0, cell: (o) => <Badge>{o.state}</Badge> },
  ]} />
```

**Built,** and otherwise than planned below: the `model` is `{ all, keys }`, the rows with these keys or every one but them, as a
million keys in a list cost 130 ms in each picture; `model:sort` is `{ key, direction }` or null; widths are points so far.
`TreeView` has the same choosing (`choosing.velt`), and `model:expanded`. Both are on the gallery's page "Table, TreeView".
**Still to come:** widths that are dragged; shares of the room, in the layout grid's words (`fr(1.0)`, `minmax(120.0, fr(1.0))`)
in place of "1fr" and `minWidth`; Left and Right to what takes the focus in a row; in a tree ticks, and children that load.

**Where it follows `zero`, and where not.** The same: `model:sort` with the column and "ascending" or "descending", `sortCycle`
"two" or "three", and the table never sorts: the app does, by the model. Not the same: it takes data, where `zero` has rows and
cells written out. Only so can what isn't seen not exist: written between the tags, a million rows would all be made before
anything could leave them out. And `zero`'s rows aren't chosen by keys and have no focus; that is ours, after the web's pattern
for a grid whose rows are chosen.

**Core: `DataGrid`, a list in both directions.** It is what `Table` stands on, without looks. (`Grid` is the layout's.)
- The rows are `List`'s own (`Rows`, `Sums`). None is measured: all are as high as `itemSize`, or each as the app says it. So
  nothing jumps when one scrolls sideways and other cells come, and it costs less.
- The columns are a second plan in the same step (`Columns`), not a second round after it. Their widths are given.
- Rows exist 3 beyond what is seen, columns 1. A cell that has the focus stays, whichever way it is scrolled away.
- The head sticks at the top, the first columns at the left (`sticks`, below), all of a row in one box. The corner needs nothing:
  what sticks at the left in a head goes with it.
- **What stays at an edge is a style of core's, `sticks: "top" | "left" | "both"`.** It is painted and hit where it stands, and
  nothing is rendered or laid out for it as one scrolls. What is scrolled into view, by a key or a handle, never ends up under it.
- A cell is a `text` of the item, one element and no component, or any element by `cell`.
- The handle: `scrollToCell(row, column)`, `scrollBy(x, y)`, and `view` for both axes, as `List`'s.
- A reader is told rows and cells by their numbers, which they don't carry: the grid is asked (E10).
- A million items stand outside of a `signal`, with a small one that says when they are others: what is in a signal is looked
  through for changes. That takes 2 ms in each picture and 4 in one that a row comes into (release, Linux).
- Nor are they a prop of a component of one's own: props are compared too, a million numbers took 150 ms a picture (debug,
  Linux). Hand on the object that has them, as `apps/scroll` does. (`DataGrid` and `List` take them as they are.)

**Widths:** points, and with `resizable` an edge at each title that is dragged, down to `minWidth` (40 when not said); Escape puts
it back. Two presses there: as wide as the title and the cells that exist need (`widest` of the handle). `model:widths` holds
`{ key, width }` of those columns that somebody changed, and only those: a list to keep (`persist`). One of a column that is gone
is not used and stays in the list, as the column may come back. To come: a reader is told the new width (by keys nothing says a
number yet; it needs a value on a column's head in all three adapters); `"1fr"`, a share of what is left and `minWidth` before
that, so that a narrow window scrolls; `"content"`, as wide as the title and the rows first seen, once, when the first ones come (a
table is often empty while it loads), and then it stays.

**A cell** is `text`, a string, or `cell`, any element. A text cell is one `<text>` with a style that all of its column share: no
component, no handler. If that is still too much (below), the row paints its texts itself; to be measured before anything is built
for it.

**The box of the rows has the focus and means a row** (`activeItem`, as the listbox does), never a cell. So a row that is scrolled
out of existence can't take the focus along. Tab comes by twice: once for the rows, once for the titles that sort
(all titles in a table that is `resizable`), where a title is meant in the same way.

| | On a row | In the head |
|---|---|---|
| Up, Down | the row before, the next | Down: to the rows |
| Page Up and Down, Home, End | so many as are seen; the first, the last | Home, End: the first and last title |
| Right | to the next in the row that takes the focus, among the columns seen; when there is none, one column on | the next title |
| Left | the same way back: to the one before, from the first to the row, and from the row a column back | the title before |
| Space | chooses the row; with "many" it adds it or takes it away | sorts |
| Enter | `onRowPress`; without one as Space | sorts |
| Shift+Up, Down, Page, Home, End | "many": from where one began to there | |
| Ctrl+A (Command on a Mac) | "many": all | |
| Escape | from something in the row to the row; on the row: none is chosen any more | |
| Tab, Shift+Tab | out of the table; from something in a row to the next in it, then out | to the rows; out |
| Alt+Left, Right | | makes the column narrower or wider, by 10 points |

The table takes only keys that what has the focus left alone: a text field in a cell keeps its arrows, its Space, its Ctrl+A and
its Escape.

A press chooses the row alone; with Ctrl it adds it or takes it away, with Shift it goes from the last one to there. A press on
something in the row that takes it is that one's alone. The `model` holds keys, one or a list. A row
looks its own up in a set, made when the model changes. All of a million is a million keys: we measure what that costs, and
Space on one row of them, and say so.

**Its times:** none of its own. A press on a title sorts when it is let go; a list that is held at its edge while one drags is for later.

**The kit's:** the looks `table`, `tableHead`, `tableCell`, `tableRow` (under the pointer, chosen, with the focus, every second one
with `striped`), the arrow of the sort, `size`, the empty text, a line that says it loads.

**For a reader** the roles are there (`grid`, `row`, `columnheader`, `rowheader`, `gridcell`), and all three adapters know
`count`, `index` and `sorted`: rows and columns out of how many. Core says them, so of a million rows each
is told with its place. **Missing:** while the head has the focus, which title is meant, and a row's name, which is to be its
cells (both core's). A reader finds only rows that exist,
30 of a million, unless the keys go on: that it could ask for row n is for later.

**What it may cost** (release, a million rows by 50 columns, about 35 by 12 seen; `apps/bench`, page `table`):

| | |
|---|---|
| A picture while it scrolls and nothing new comes in | under 0.5 ms, and no memory taken for a cell (`heapcount`) |
| One row or one column comes in | under 1 ms |
| All of it is new in each picture, at full speed | under 2 ms |
| The first frame; another sort | under 30 ms, without the app's sorting |

The third is the one in doubt: it is 420 new texts in 2 ms. So it is measured first, with the plainest rows there can be.

**`TreeView`** after it, on `List` alone: the open branches as one list of rows, each of which knows how deep it is. `itemChildren`
is asked for each node of an open branch, closed ones too, as only it tells a branch from a leaf; never for what is in a closed one. Its keys are `zero`'s, which are the web's pattern: Right opens, then goes in; Left closes, then goes
out; `*` opens all at that level; letters find; Enter and Space choose. `all` is every node there is, and only Ctrl+A writes it: a range has the keys of what is to
be seen. Indents take two fifths of a narrow tree at most. Later: ticks, and children that load, as in `zero`.

**The order of the work**, each a pull request of its own: `sticks` in core; `count`, `index` and `sorted`, for all tags and for
`List`; `DataGrid`, with a page of times (`bench grid`); the kit's table with its focus and its choosing; widths that are dragged; `TreeView`.

### `Split`

Areas beside or above each other, whose borders are dragged. `zero` has none, so names and form are ours.

```tsx
<Split.Root>
  <Split.Pane label="Files" model={() => kept.files} model:open={() => kept.filesOpen} min={160.0} foldable>…</Split.Pane>
  <Split.Fill min={240.0}>…</Split.Fill>
  <Split.Pane label="Outline" defaultSize={200.0}>…</Split.Pane>
</Split.Root>
```

**A border belongs to its pane.** One `Fill` takes the room that is left; every `Pane`, before or after it, has one border, on its
side towards the fill, which sets the size of that pane and of nothing else. No handles are placed, so none is forgotten, and one
that comes or goes brings its own. One `Split` may stand in another.

**Sizes are points**: a side bar keeps its width when the window grows. `share` counts from 0 to 1 of all the room instead, for two
areas that grow together; `min` and `max` are points either way. When there is too little room the fill gives way first, down to its
`min`, then the panes together, none below theirs. The models stay as they are, so all is back when there is room again.

**Folding**, with `foldable`: dragged below half its `min` a pane folds to nothing, or to `foldedSize`, and comes out in the same
drag. Its border stays at the edge with all that takes the pointer inside the window. Its size and the state of what is in it are kept.

| On a border | |
|---|---|
| the pointer | takes it up to 4 points beside the line; it goes along exactly; Escape gives back the size, and whether it was open |
| two presses | its `defaultSize`, when it has one |
| the arrows of its direction | 10 points the way they point, with Shift 50. On a folded one: what makes it larger opens it |
| Home, End | the pane's least, and its most: no more than its `max`, and what the fill's `min` and the other panes leave |
| Enter | folds it, or opens it as it was |

A reader is told of a `separator` with the pane's `label`: its value, least and most in points, or per cent with `share`.

**What a drag costs** (`apps/bench`, page `split`; release with cranelift, a busy Linux machine, a window of 1,200 by 800; each move to
the scene of its frame, median of 300): 0.1 ms with nothing in the areas, 0.7 to 0.9 beside a list of 100,000 rows, 1.4 to 1.9 beside a page
of text, which is wrapped anew at each width, and 1.9 to 2.1 between the two. Two small components render, nothing in the areas does.

From core: `Border`, all this without looks. Looks: `splitLine`. Not there yet: right to left (`Style` has no writing direction), a
word for a reader whether a separator stands or lies (E10), and the corner of two borders dragged at once.

### `Calendar`, `DateField`

A day, or the days from one to another. `zero` has none, so names and form are ours.

```tsx
<Calendar label="Due" model={() => state.due} min={today()} dayDisabled={(d) => Days.weekday(d) === 0} />
<RangeCalendar label="Your stay" model={() => state.stay} />

<Field.Root required validate={() => state.born === null ? "Please say when." : null}>
  <Field.Label>Born</Field.Label>
  <DateField model={() => state.born} max={today()} />
  <Field.Error />
</Field.Root>
<DateRangeField label="Your stay" model={() => state.stay} />

const SWEDISH: DateLocale = { ...ENGLISH_DATES, months: ["januari", …], order: "ymd", separator: "-" };
<LocaleProvider dates={SWEDISH}>…</LocaleProvider>
```

**A day is `Day`, `{ year, month, day }`**, the month from 1: a struct, compared by its value, which `persist` keeps. It is no moment, so no
time zone moves it. `Days` has its arithmetic: `add`, `addMonths` (31 January and a month is the last of February), `weekday` (0 is Sunday, as in
`Date`), `lengthOf` a month, `isLeap`, `weekOf`, `compare`, `between`, `number` and `from` (days since 1970), `text` and `parse` ("2026-12-24").
Only `today()` asks the clock. A range is `DayRange`, `{ from, to }`, both in it. No choice is `null`.

| Props | Of | |
|---|---|---|
| `model`, `defaultValue`, `onValueChange` | all | `Day \| null`, or `DayRange \| null` |
| `min`, `max`, `dayDisabled` | all | Days that can't be chosen. No range goes over one of them |
| `weekNumbers` | all | The number of each week before it |
| `today` | all | The day with the mark; the clock's when not said |
| `disabled`, `readOnly`, `label`, `color`, `size`, `style` | all | As the other controls have them |
| `invalid`, `required`, `autoFocus`; `placement`, `defaultOpen`, `onOpenChange` | the fields | As `Input` and as `Select` |

Two names for one day and for several, as JSX takes no props that depend on each other (velt #6455, #6456).

**The calendar** shows one month in six weeks, always, so that nothing below it moves from month to month. The days before and after it are
there, faint, and can be chosen, which goes to their month. Of a range the first press is one end, the second the other, whichever comes
first; between the two what it would be is seen under the pointer or the focus. The model changes with the second.

| On a day | |
|---|---|
| the arrows | a day, or a week, also into the next month |
| Home, End | the first and last day of the week |
| Page Up, Page Down | a month; with Shift a year |
| Enter, Space | choose it; of a range one end, then the other |
| Escape | while a range has one end only: gives that up. Else it is the popover's |
| Tab | comes by once: at the day chosen, else today, else the first that can be; the two arrows of the month come before it |

A day that can't be chosen gets the focus all the same, or nobody could hear that it can't; beyond `min` and `max` the focus doesn't go.
When these or the model change from outside, the day in question goes along, and the focus with it. A range whose first end
can't be chosen any more begins anew. With `min` after `max` all days are to be seen and none to be chosen. At the last month
there is, the focus goes from its arrow to the day. Two months on from 31 January is 28 March: it goes from the day it is on.

While a range waits for its other end, `dayDisabled` is asked at each month for all days from the first end on, a year away 365
of them: another answer for any day is heard at once.

Nobody hears the clock, so after midnight the mark stays until something else changes: an app that stays open gives `today`
from a signal, and `min` too. A calendar keeps its width in a narrower box, and stands out of it: 238 points for `md`, a column
more with `weekNumbers`.

**The field** has three parts, in the order the locale says, and a button that opens the calendar in a `Popover`.

| In a part | |
|---|---|
| digits | fill it; when no further digit fits, the next part is in question. One that no day has, as the 5 of 35, isn't taken |
| `.` `/` `-` Space | the next part |
| Left, Right | the part before, the next |
| Tab, Shift+Tab | the same, and out of the field after the last |
| Up, Down | one more or less: days and months go round, years don't; an empty one begins at today's |
| Home, End | its least, its most |
| Backspace, Delete | empties it; Backspace in an empty one: the part before |
| Alt+Down | opens the calendar |
| Enter | what is typed counts now, as when the focus leaves the field |
| Escape | takes back what was typed since; else it isn't the field's |

The focus is on the field, not on a part, so a `Field` around it hears only once that it was left; the parts are told as its
`activeItem`. The button is no stop for Tab: Alt+Down does the same. The calendar belongs to the field: who goes there and
back hasn't left it, and who goes on from there with Tab has, which closes the calendar. So does a field that becomes
disabled or read only.

**What is typed gets to the model** when the focus leaves the field, by Enter, or when its `Field` is asked to `validate()`;
the arrows count at once while it is a day that can be chosen. **The model never holds another one**: 30 February, half a
date, a year of fewer than four digits, or a day after `max` stays written, is marked as invalid, and the model is `null`.
(`NumberInput` takes the nearest number instead; a date that somebody typed and that quietly became another one is a mistake
nobody sees.) Its `Field` says what is wrong with words of the `DateLocale` as it is left, whatever `validateOn` says, and
`validate()` fails until it is mended or emptied, also where nothing is `required`: that `null` isn't "left empty". The app's
own `validate` is given the day as a text, "2026-12-24", a range as "2026-12-24/2026-12-31".

Setting the model to `null` empties no field in which something wrong is written, as it is `null` already: `clear()` of the
field's `ref` does, or `reset()` of the `Field`'s. What was wrong stays so when `min`, `max` or `dayDisabled` change, until
somebody was in the field again: a model doesn't change by itself. A range asks `dayDisabled` for each of its days.

**Names and orders are the app's**: `DateLocale` has the months and weekdays, long and short, the `order` ("dmy", "mdy",
"ymd"), the `separator`, `firstWeekday`, how many days of a year its first week has at least (4 as ISO 8601 has it, or 1),
what is wrong with a date ("There is no such day."), and the words a reader hears ("Next month"). `title` and `full` write a
month and a day otherwise than in English. `ENGLISH_DATES`, the default, is day, month, year with "/", and weeks from Monday,
the first with 4 days. One with names missing is an error that says so. Not said by the system: that is a question for the C
headers of three systems, for later.

**For a reader** the month is a `status`, so a new one is told; the days a `grid` of `row`s with `columnheader`s, each a
`gridcell` called "Thursday 24 December 2026", chosen or not; one outside `min` and `max` is `disabled`, one that
`dayDisabled` takes is called "not available", as it can have the focus. The date field is a `group` that says its date as
one, "Thursday 24 December 2026", or both ends of a range; its parts are `spinbutton`s ("Month, December"; in a range
"From: Month"), and the signs between them aren't told. In a `Field` both have its label, its hint and what is wrong.
While a part is being changed that date is the one from before, as it is for the app.

From core: `Day`, `Days`, `Dates` (which day has the focus, what is chosen, and the keys) and `TypedDate` (a date by its
parts), both without looks. Of the data grid (`core/data-grid`) nothing fits: its focus is on rows, and it is made for many.
Nor is a grid layout needed: seven equal columns are a row of `grow`. Looks: `calendar`, `calendarDay`, `datePart`; the
field's box is an `input`.

Not there yet: times of the day, several months side by side, other calendars than the Gregorian one, a choice of months and years by the pointer
(until then: Shift+Page, or the field), dragging a range, pasting a date.

### `ColorPicker`, `ColorArea`, `ColorSlider`, `ColorField`, `ColorSwatches`

```tsx
<ColorField model={() => state.tint} label="Tint" alpha swatches={BRAND} />
<ColorPicker model={() => state.tint} alpha swatches={BRAND} />
<ColorPicker model={() => state.tint}>
  <ColorArea />
  <ColorSlider channel="hue" />
</ColorPicker>
<ColorSwatches colors={BRAND} model={() => state.tint} />
```

- `zero` has none: the names are those of React Aria. The `model` is a `Color`. `onValueChange` tells each move, `onValueCommit` the end
  of a drag and each key, as in `Slider`; Escape in a drag takes it back.
- **Grey keeps its hue**, and black its strength too. The parts in one `ColorPicker` share what was chosen last; it counts for as
  long as the model has the colour that was made of it, also when the app keeps that with 8 bits a part. So an area and a slider
  that belong together stand in a `ColorPicker`.
- `ColorField`: digits as people write them, "#36f", "3366ff", "0x3366ff80"; they count at Enter and when the focus goes. What is no colour
  stays there and is wrong, until it is one, or Escape takes it back. The sample beside them opens the picker, and so does Alt+Down.
- Each part is 24 points or more to hit, in all sizes.
- **Drawn by gradients**: white to clear over the hue, clear to black over that. Nothing new in the scene.
- **From core**: `ColorChoice`, `hexOf`, `readHex`, `sameHex`, without looks.

| Key | `ColorArea` | `ColorSlider` |
|---|---|---|
| Right, Left | stronger, weaker by 1 %, with Shift 10 % | up, down, as in `Slider` |
| Up, Down | brighter, darker, the same steps | the same |
| Page Up, Page Down | brighter, darker by 10 % | by a large step |
| Home, End | no strength, all of it | the first, the last |

**For a reader** the area is one `slider`, whose text says both: there is no role for two directions. In a `Field` a picker has its
label, and its parts keep their names; a part that stands there alone is called as the field. A swatch is a `radio` with its
`colorLabel`, or its digits.

Not in it: a pipette, a wheel, other notations than digits.

Looks: `colorArea`, `colorTrack`, `colorThumb`, `colorSwatch`; the field is an `input`.

### 2e: `Accordion`, `ToggleGroup`, `MultiToggleGroup`

```tsx
<Accordion.Root model={() => state.open} multiple>
  <Accordion.Item value="cost">
    <Accordion.Trigger>What does it cost?</Accordion.Trigger>
    <Accordion.Panel>Nothing.</Accordion.Panel>
  </Accordion.Item>
</Accordion.Root>

<ToggleGroup.Root model={() => state.align} label="Alignment">
  <ToggleGroup.Item value="left">Left</ToggleGroup.Item>
  <ToggleGroup.Item value="right">Right</ToggleGroup.Item>
</ToggleGroup.Root>
<MultiToggleGroup.Root model={() => state.marks} label="Style">…</MultiToggleGroup.Root>
```

What is open is a `string[]`, with one at a time too. `collapsible={false}` keeps the last one open. Nothing of a closed panel
is there: what is typed in one and should last belongs in the app's state. While it opens and closes, only the room for it
changes; what is in it is as large all the while. When the panel that has the focus closes, its trigger gets it.

The toggle groups take over what their field says, as any control does. They are as wide as their items: in a narrow box they
neither wrap nor scroll.

| Key | `Accordion` | `ToggleGroup`, `MultiToggleGroup` |
|---|---|---|
| Tab | each trigger | once: the first that is on, else the first |
| Down, Up | the next, the one before; round at the ends unless `loop` is false | the same with `orientation="vertical"` |
| Right, Left | the panel's own | the next, the one before |
| Home, End | the first, the last | the first, the last |
| Enter, Space | opens, closes | on, off |

**For a reader**: a trigger is a `button` with `expanded` in a `heading` of `level`, 3 when not said. A panel is a `region` when it
has a `label`: one for each panel would be noise, as its heading stands right before it. A toggle is a `button` with
`checked`: the web's `aria-pressed`.

| `zero` | Here | Why |
|---|---|---|
| `ToggleGroup.Root multiple` | `MultiToggleGroup.Root` | Another type of model, and Velt's JSX takes no overloads (velt #6455, #6456) |
| `Accordion.Indicator`, `ToggleGroup.ItemIndicator` | the trigger brings its mark; a child of the item | As `Tabs.Tab` does |
| `Accordion.Root orientation` | not there | Until somebody has headings side by side |
| `Accordion.Root regions` | a `label` on the panel | See above |
| — | `Accordion.Root level` | The web's pattern wants a heading, `zero` leaves it to the app |
| `name` of `ToggleGroup` | not there | There is no `<form>` to be sent |

From core: nothing; both walk by `Choice`. Looks: `accordionItem`, `accordionTrigger`, `accordionPanel`; `toggleGroup`, `toggleItem`.

### 2f: `Alert`, `Avatar`, `Skeleton`, `Kbd`

```tsx
<Alert.Root color="warning" model={() => state.warns}>
  <Alert.Title>Nearly full</Alert.Title>
  <Alert.Description>You have used 92 % of your space.</Alert.Description>
  <Alert.Close />
</Alert.Root>
<Avatar name={user.name} image={photo.value} present />
<Skeleton loading={user.loading}><text>{user.value?.name ?? "Somebody"}</text></Skeleton>
<Kbd keys="mod+shift+k" />
```

- `Alert` stays until it is closed; `Toast` is what comes and goes. It is an `alert` for a reader, with `live="polite"` a `status`.
- `Avatar` shows a picture that the app has loaded (`useData`), and the initials while that is null: the first letters of the first and
  the last word, without what is in brackets.
- `Skeleton`: what is in it holds the room, out of reach of pointer, keys and readers, and shows once `loading` is false. A reader
  hears "Loading"; of several, all but one are `decorative`. With less motion wanted it stands still. Of one that loads again
  while the focus is in it the focus is lost, and isn't given back.
- `Kbd` writes the keys as core's `keysLabel` does: "⇧⌘K" on a Mac, "Ctrl+Shift+K" elsewhere.

| `zero` | Here | Why |
|---|---|---|
| `Alert.Icon` | a child like any other | It says nothing to a reader there either |
| `Alert.Root finalFocus` gives an element | is called when it closes | One brings the focus where one wants by a `ref` |
| `Avatar.Root`, `.Image src`, `.Fallback delay` | `Avatar` with `name` and `image` | There is no `<img>` that loads by itself; the initials follow from the name |
| — | `Avatar present` | |
| `Skeleton.Root model` | `loading` | Nothing in it ever changes that |
| `Kbd` around a text | `keys`, or a text in it | One text for what is shown and what works |

Looks: `alert`, `avatar`, `avatarDot`, `skeleton`, `kbd`.

### 2g: `Breadcrumbs`, `Pagination`

```tsx
<Breadcrumbs items={path} itemLabel={(folder) => folder.name} onSelect={(folder) => open(folder)} />
<Pagination count={20.0} model={() => state.page} withEdges />
```

- `Breadcrumbs`: what has no room goes into a menu at its place, those after the first one first; it follows when the room
  changes. The last item is where one is, and can't be pressed. The one that was just pressed is the last one then, and keeps
  the focus until that goes on.
- `Pagination`: the row has as many places whatever page is open, and is as wide, so nothing moves under the pointer. It knows
  no narrow box: what has no room sticks out. Give it fewer pages beside and at the ends there, or put it in what scrolls. At
  the first and the last page the buttons that go no further look faint and do nothing, but aren't `disabled`: they would lose
  the focus with the very press that got there.
- **For a reader** both are a `navigation` with a name; the way is a `list` of `link`s, a page a `button` called "Page 3", or "Page 3,
  current": there is no `aria-current` yet.

| `zero` | Here | Why |
|---|---|---|
| `Breadcrumbs.List`, `.Item`, `.Link`, `.Separator`, `.Ellipsis` … | `Breadcrumbs` with `items` | It has to know them all to know which have no room, as a `Select` does |
| `maxItems`, `itemsBeforeCollapse`, `itemsAfterCollapse`, `model:expanded` | as many as there is room for, the others in a menu | A window has any width |
| `Pagination.Root` | `Pagination`, with the same props | One part needs no name |
| `getPageHref`, `href` | `onSelect`, `onPageChange` | There are no addresses |

Looks: `crumb`; the buttons of `Pagination` are `button`s.

## Slots, props and models

As in SignalX's `zero`, checked in its source:

- What stands between the tags is `slots.default`; a slot with a name gets its value: `slots={{ item: (c) => … }}`.
- `model` is the one thing a control is about; a second one has a name (`model:open`, `model:expandedValues`). Without a
  `model` it keeps the value itself, from `defaultValue`, `defaultChecked` or `defaultOpen` on.
- `onValueChange`, `onCheckedChange`, `onOpenChange` tell of each change; `onValueCommit` of the end of a drag.
- The parts of a component find each other by `defineInjectable`, never by their order or depth: an app may put its own
  between them.

`apps/gallery` has a page a group, light and dark, all sizes and states; `scripts/dev.sh` isn't needed to see it:
`velt run` in its folder.

## Budget (release, quiet Mac)

| | Goal |
|---|---|
| A page of 1,000 buttons, from nothing to its first frame's scene | 30 ms |
| The pointer moves from one button to another | 0.1 ms, no render |
| A checkbox is pressed, with 1,000 on the page | 0.2 ms |
| The theme changes, 1,000 buttons | 15 ms |
| A menu of 10 items opens: from the press to the scene of its first frame | 2 ms |
| A slider is dragged: each move, to the scene of its frame | 0.2 ms |
| Nothing happens | no frame |

## Wanted from others

- **Core, for step 1c:** typing to find an item, the safe way to a menu in a menu (`core/menu-finds`). **For step 2,** in this
  order: hidden text and a greatest length in `<input>`; invalid, required and who describes whom in `Says`; a popup as
  wide as what it is beside; `Later` for components outside of core; for 2d a head that stays while a table scrolls sideways.
- **E10:** invalid, required, level, place among how many, sorted, and who names or describes whom.
- **Platform:** `dark` and the user's own colour (`vui_dark`, `vui_accent`) up to the app, for `theme={null}`.
- **E16:** icons from SVG paths. Until then marks are drawn with borders and turned.
