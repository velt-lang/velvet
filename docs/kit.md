<!-- Made by scripts/lists.pl out of the code's own comments. Change those, and run it. -->

# The kit's components

What [`velvet/kit`](../packages/kit/README.md) has for a window, and what each takes. What has to be there is in bold, all else may be left out. To see them, light and dark:
[the gallery](../apps/gallery), `velt run` in its folder in a checkout. What a `style` can say is in [a list of its own](styles.md). What stands between a component's two tags is
what is in it.

What the types' words stand for:

- `AnchorWidth`: `"exact" | "least"`
- `AutoComplete`: `"current-password" | "new-password" | "one-time-code"`
- `DialogCloseReason`: `"close" | "cancel" | "escape" | "backdrop" | "swipe"`
- `DrawerVariant`: `"auto" | "side" | "sheet"`
- `FieldValidateOn`: `"submit" | "blur" | "change"`
- `FieldValue`: `string | f64 | bool | null`
- `Hue`: `"primary" | "neutral" | "info" | "success" | "warning" | "error"`
- `InputMode`: `"text" | "decimal" | "numeric" | "tel" | "search" | "email" | "url"`
- `InputType`: `"text" | "password" | "email" | "url" | "tel" | "search" | "number"`
- `Orientation`: `"horizontal" | "vertical"`
- `Placement`: `"top" | "top-start" | "top-end" | "bottom" | "bottom-start" | "bottom-end" | "left" | "left-start" | "left-end" | "right" | "right-start" | "right-end"`
- `Size`: `"xs" | "sm" | "md" | "lg" | "xl"`
- `TableSelection`: `"none" | "one" | "many"`
- `ToastPlacement`: `"top-start" | "top" | "top-end" | "bottom-start" | "bottom" | "bottom-end"`
- `Variant`: `"solid" | "outline" | "soft" | "ghost"`

[Accordion](#accordion) · [Alert](#alert) · [Avatar](#avatar) · [Badge](#badge) · [Breadcrumbs](#breadcrumbs) · [Button](#button) · [Calendar](#calendar) · [RangeCalendar](#rangecalendar) · [Card](#card) · [Checkbox](#checkbox) · [ColorArea](#colorarea) · [ColorField](#colorfield) · [ColorPicker](#colorpicker) · [ColorSlider](#colorslider) · [ColorSwatches](#colorswatches) · [Combobox](#combobox) · [MultiCombobox](#multicombobox) · [DateField](#datefield) · [DateRangeField](#daterangefield) · [Divider](#divider) · [Field](#field) · [Drawer](#drawer) · [Input](#input) · [Kbd](#kbd) · [Dialog](#dialog) · [Menu](#menu) · [Popover](#popover) · [Tooltip](#tooltip) · [LocaleProvider](#localeprovider) · [NumberInput](#numberinput) · [Pagination](#pagination) · [Progress](#progress) · [RadioGroup](#radiogroup) · [RangeSlider](#rangeslider) · [Center](#center) · [Column](#column) · [Row](#row) · [Spacer](#spacer) · [Stack](#stack) · [MultiSelect](#multiselect) · [Select](#select) · [Skeleton](#skeleton) · [ThemeProvider](#themeprovider) · [Slider](#slider) · [Spinner](#spinner) · [Split](#split) · [Switch](#switch) · [Table](#table) · [Textarea](#textarea) · [Toast](#toast) · [Tabs](#tabs) · [MultiToggleGroup](#multitogglegroup) · [ToggleGroup](#togglegroup) · [TreeView](#treeview)

## Accordion

Headings one under the other, each with what it opens. The arrows go from one to the next; Enter and Space open and close. What is in a closed one isn't there: what is typed in it and should last belongs in the app's state.

```tsx
<Accordion.Root defaultValue={["a"]}>
  <Accordion.Item value="a">
    <Accordion.Trigger>What does it cost?</Accordion.Trigger>
    <Accordion.Panel>Nothing.</Accordion.Panel>
  </Accordion.Item>
</Accordion.Root>
```

**`<Accordion.Root>`**

| | Takes | |
|---|---|---|
| `model` | `() => string[]` | It shows this and changes it: a signal, or a function that reads one field. |
| `defaultValue` | `string[]` | What is open at first, without a `model`. |
| `onValueChange` | `(value: string[]) => void` |  |
| `multiple` | `bool` | Several may be open at once; else one closes when another opens. |
| `collapsible` | `bool` | False: the last one that is open can't be closed. |
| `loop` | `bool` | The arrows go from the last to the first; true when not said. |
| `disabled` | `bool` |  |
| `level` | `i64` | How deep the headings are, for a reader: 3 when not said. |
| `size` | `Size` | "md" when not said. |
| `style` | `Style` |  |

**`<Accordion.Item>`**

| | Takes | |
|---|---|---|
| **`value`** | `string` |  |
| `disabled` | `bool` |  |
| `style` | `Style` |  |

**`<Accordion.Trigger>`**

| | Takes | |
|---|---|---|
| `label` | `string` |  |
| `style` | `Style` |  |

**`<Accordion.Panel>`** Takes what `<Accordion.Trigger>` takes.

## Alert

Something the user should know, where it belongs on the page. A `Toast` comes by itself and goes; this stays until it is closed, or for good.

```tsx
<Alert.Root color="warning" model={() => state.warns}>
  <Alert.Title>Nearly full</Alert.Title>
  <Alert.Description>You have used 92 % of your space.</Alert.Description>
  <Alert.Close />
</Alert.Root>
```

**`<Alert.Root>`**

| | Takes | |
|---|---|---|
| `model` | `() => bool` | It shows this and changes it: a signal, or a function that reads one field. |
| `defaultOpen` | `bool` | Whether it is there at first, without a `model`: true when not said. |
| `onOpenChange` | `(open: bool) => void` |  |
| `live` | `"assertive" \| "polite"` | "assertive" when not said: a reader interrupts itself for it. "polite": it waits, for what only confirms. |
| `finalFocus` | `() => void` | Where the focus goes when it is closed from within; nowhere when not said. |
| `color` | `Hue` | "info" when not said. |
| `variant` | `Variant` | "soft" when not said. |
| `size` | `Size` | "md" when not said. |
| `label` | `string` | Its name, when no title says. |
| `style` | `Style` |  |

**`<Alert.Title>`**

| | Takes | |
|---|---|---|
| `style` | `Style` |  |

**`<Alert.Description>`** Takes what `<Alert.Title>` takes.

**`<Alert.Close>`**

| | Takes | |
|---|---|---|
| `label` | `string` | What it does, for a reader: "Close" when not said. |
| `style` | `Style` |  |

## Avatar

What stands in it is there in place of the initials.

```tsx
const photo = useData(() => user.photo, (path) => loadPhoto(path));
<Avatar name={user.name} image={photo.value} present />
```

| | Takes | |
|---|---|---|
| **`name`** | `string` | Whose it is: the initials come from it, and a reader says it. |
| `image` | `Image \| null` | Null, while it is loaded or when that failed: the initials are there. Keep it as long as it is shown. |
| `present` | `bool` | They are there now: a dot at the edge. |
| `presentLabel` | `string` | What a reader says of the dot: "present" when not said. |
| `color` | `Hue` | Behind the initials: "neutral" when not said. |
| `size` | `Size` | "md" when not said. |
| `style` | `Style` |  |

## Badge

`<Badge color="success">Active</Badge>`

| | Takes | |
|---|---|---|
| `color` | `Hue` | "neutral" when not said. |
| `variant` | `Variant` | "soft" when not said. |
| `size` | `Size` | "md" when not said. |
| `label` | `string` | Its name, when what is in it doesn't say. |
| `style` | `Style` |  |

## Breadcrumbs

The way from the top to where one is. What has no room goes into a menu at its place, those in the middle first.

```tsx
<Breadcrumbs items={path} itemLabel={(folder) => folder.name} onSelect={(folder) => open(folder)} />
```

| | Takes | |
|---|---|---|
| **`items`** | `T[]` | From the top to here: the last one is where one is, and can't be pressed. |
| `itemLabel` | `(item: T) => string` | What is shown. An item that is a text is its own. |
| `onSelect` | `(item: T) => void` |  |
| `label` | `string` | What it is, for a reader: "Breadcrumb" when not said. |
| `moreLabel` | `(count: f64) => string` | What the button says that has those without room: "Show 3 more" when not said. |
| `disabled` | `bool` |  |
| `size` | `Size` | "md" when not said. |
| `style` | `Style` |  |

## Button

Something to press, by the pointer, Enter or Space:

```tsx
<Button onPress={save} loading={saving.value}>Save</Button>
<Button color="error" variant="soft" size="sm" onPress={remove}>Delete</Button>
<Button iconOnly label="Close" variant="ghost" color="neutral" onPress={close}><Cross /></Button>
```

| | Takes | |
|---|---|---|
| `color` | `Hue` | "primary" when not said. |
| `variant` | `Variant` | "solid" when not said. |
| `size` | `Size` | "md" when not said. |
| `onPress` | `Handler` |  |
| `disabled` | `bool` |  |
| `loading` | `bool` | What it began still goes on: it keeps the focus and its text, and can't be pressed again. |
| `iconOnly` | `bool` | Square, for a picture alone. Give it a `label`. |
| `label` | `string` | Its name, when its text doesn't say. |
| `autoFocus` | `bool` | It has the focus as soon as it is there. |
| `style` | `Style` |  |

## Calendar

A month to choose a day from: `due` is a `Day | null`. The arrows go from day to day, Page Up and Down from month to month, with Shift from year to year, and Enter or Space chooses. A day that can't be chosen gets the focus all the same, and says so. Nobody hears the clock: after midnight the mark is on the day before until something else changes. An app that stays open gives `today` from a signal of its own.

```tsx
<Calendar label="Due" model={() => state.due} min={today()} dayDisabled={(d) => Days.weekday(d) === 0} />
```

| | Takes | |
|---|---|---|
| `min` | `Day` | The first day that can be chosen, and the last. |
| `max` | `Day` |  |
| `dayDisabled` | `(day: Day) => bool` | One between them that can't be. No range goes over it. |
| `today` | `Day` | The day with the mark: the clock's when not said. |
| `weekNumbers` | `bool` | Each week has its number before it. |
| `disabled` | `bool` |  |
| `readOnly` | `bool` | The focus moves, and nothing is chosen. |
| `label` | `string` | What it is about, when no text beside it says. |
| `color` | `Hue` | "primary" when not said. |
| `size` | `Size` | "md" when not said. |
| `style` | `Style` |  |
| `model` | `() => Day \| null` | It shows this and changes it: a signal, or a function that reads one field. |
| `defaultValue` | `Day` | At first, without a `model`. |
| `onValueChange` | `(day: Day) => void` |  |

## RangeCalendar

A month to choose the days from one to another: `stay` is a `DayRange | null`. The first press is one end, the second the other, whichever is first; the model changes with the second. Escape gives up a range that has one end only.

```tsx
<RangeCalendar label="Your stay" model={() => state.stay} />
```

| | Takes | |
|---|---|---|
| `min` | `Day` | The first day that can be chosen, and the last. |
| `max` | `Day` |  |
| `dayDisabled` | `(day: Day) => bool` | One between them that can't be. No range goes over it. |
| `today` | `Day` | The day with the mark: the clock's when not said. |
| `weekNumbers` | `bool` | Each week has its number before it. |
| `disabled` | `bool` |  |
| `readOnly` | `bool` | The focus moves, and nothing is chosen. |
| `label` | `string` | What it is about, when no text beside it says. |
| `color` | `Hue` | "primary" when not said. |
| `size` | `Size` | "md" when not said. |
| `style` | `Style` |  |
| `model` | `() => DayRange \| null` | It shows this and changes it: a signal, or a function that reads one field. |
| `defaultValue` | `DayRange` | At first, without a `model`. |
| `onValueChange` | `(days: DayRange) => void` | Once both ends are chosen. |

## Card

```tsx
<Card.Root>
  <Card.Title>Backup</Card.Title>
  <Card.Description>Every night at three.</Card.Description>
  <Card.Footer><Button size="sm">Change</Button></Card.Footer>
</Card.Root>
```

**`<Card.Root>`**

| | Takes | |
|---|---|---|
| `variant` | `"outline" \| "raised" \| "soft"` | An edge ("outline") when not said; "raised" lies above the ground; "soft" is only a shade of it. |
| `label` | `string` | What it is about, when no title says. |
| `style` | `Style` |  |

**`<Card.Title>`**

| | Takes | |
|---|---|---|
| `style` | `Style` |  |
| `level` | `i64` | Which level of heading it is for a reader, who goes from one to another: 3 when not said, and 2 in a popup. (So no heading of one's own stands in it: that would be told twice.) |

**`<Card.Description>`**

| | Takes | |
|---|---|---|
| `style` | `Style` |  |

**`<Card.Footer>`** What can be done with it, at the end of the line. Takes what `<Card.Description>` takes.

## Checkbox

Yes or no, with its text, which can be pressed too: One that stands for others keeps nothing itself: its `model` is an object whose `value` is worked out from them, and sets them. (`model={() => all}` of a plain variable can't be written: a press on it is an error.) ```tsx class All { get value(): bool { return state.list.every((t) => t.on); } set value(on: bool) { for (const t of state.list) { t.on = on; } } } ```

```tsx
<Checkbox model={() => state.agreed}>Accept the terms</Checkbox>
<Checkbox model={all} indeterminate={some.value && !all.value}>All</Checkbox>
```

| | Takes | |
|---|---|---|
| `model` | `() => bool` | It shows this and changes it: a signal, or a function that reads one field. |
| `defaultChecked` | `bool` | At first, without a `model`. |
| `onCheckedChange` | `(checked: bool) => void` |  |
| `disabled` | `bool` |  |
| `readOnly` | `bool` | It has the focus and is read out, but doesn't change. |
| `label` | `string` | Its name, when no text beside it says. |
| `indeterminate` | `bool` | Neither: some of what it stands for is chosen. A press then sets it. |
| `invalid` | `bool` | What it says isn't right, or is missing. |
| `required` | `bool` |  |
| `color` | `Hue` | "primary" when not said. |
| `size` | `Size` | "md" when not said. |
| `style` | `Style` |  |

## ColorArea

From the left to the right it is stronger, from below upwards brighter. In a `ColorPicker` it is about that one's colour.

| | Takes | |
|---|---|---|
| `model` | `() => Color` | It shows this and changes it: a signal, or a function that reads one field. |
| `defaultValue` | `Color` | At first, without a `model`; white when not said. |
| `onValueChange` | `(value: Color) => void` | Each move of a drag, and each key. |
| `onValueCommit` | `(value: Color) => void` | Once at the end of a drag, and after each key: a step for an undo. |
| `disabled` | `bool` |  |
| `readOnly` | `bool` | It has the focus and is read out, but doesn't change. |
| `label` | `string` | What it is, for a reader. |
| `size` | `Size` | "md" when not said. |
| `style` | `Style` |  |
| `getValueText` | `(color: Hsv) => string` | How it is said: "Strength 40 %, brightness 70 %" when not said. |

## ColorField

"#36f", "3366ff", "0x3366ff80": what is typed counts at Enter and when the focus goes. What is no colour stays there and is wrong, until it is one, or Escape takes it back.

```tsx
<Field.Root>
  <Field.Label>Tint</Field.Label>
  <ColorField model={() => state.tint} alpha swatches={BRAND} />
  <Field.Error />
</Field.Root>
```

| | Takes | |
|---|---|---|
| `model` | `() => Color` | It shows this and changes it: a signal, or a function that reads one field. |
| `defaultValue` | `Color` | At first, without a `model`; white when not said. |
| `onValueChange` | `(value: Color) => void` | Each move of a drag, and each key. |
| `onValueCommit` | `(value: Color) => void` | Once at the end of a drag, and after each key: a step for an undo. |
| `disabled` | `bool` |  |
| `readOnly` | `bool` | It has the focus and is read out, but doesn't change. |
| `label` | `string` | What it is, for a reader. |
| `size` | `Size` | "md" when not said. |
| `style` | `Style` |  |
| `ref` | `Ref<TextHandle>` | What the app can ask it for later. |
| `alpha` | `bool` | Two digits more, and a slider in the picker, for how much is seen through it. |
| `swatches` | `readonly Color[]` | A few to choose from, in the picker. |
| `invalid` | `bool` |  |
| `required` | `bool` |  |
| `autoFocus` | `bool` | Takes the focus when it appears. |
| `placement` | `Placement` | Where the picker opens: "bottom-start" when not said. |
| `openLabel` | `string` | What the sample does, for a reader: "Choose a colour" when not said. |
| `wrongText` | `string` | What a `Field.Error` says of digits that are none: "That is no colour." when not said. |

## ColorPicker

What stands in it is about its colour, and shares what grey doesn't say: the hue that was chosen.

```tsx
<ColorPicker model={() => state.tint} alpha swatches={BRAND} />
<ColorPicker model={() => state.tint}>
  <ColorArea />
  <ColorSlider channel="hue" />
</ColorPicker>
```

| | Takes | |
|---|---|---|
| `model` | `() => Color` | It shows this and changes it: a signal, or a function that reads one field. |
| `defaultValue` | `Color` | At first, without a `model`; white when not said. |
| `onValueChange` | `(value: Color) => void` | Each move of a drag, and each key. |
| `onValueCommit` | `(value: Color) => void` | Once at the end of a drag, and after each key: a step for an undo. |
| `disabled` | `bool` |  |
| `readOnly` | `bool` | It has the focus and is read out, but doesn't change. |
| `label` | `string` | What it is, for a reader. |
| `size` | `Size` | "md" when not said. |
| `style` | `Style` |  |
| `alpha` | `bool` | With a slider for how much is seen through it. |
| `swatches` | `readonly Color[]` | A few to choose from, below. |

## ColorSlider

| | Takes | |
|---|---|---|
| `model` | `() => Color` | It shows this and changes it: a signal, or a function that reads one field. |
| `defaultValue` | `Color` | At first, without a `model`; white when not said. |
| `onValueChange` | `(value: Color) => void` | Each move of a drag, and each key. |
| `onValueCommit` | `(value: Color) => void` | Once at the end of a drag, and after each key: a step for an undo. |
| `disabled` | `bool` |  |
| `readOnly` | `bool` | It has the focus and is read out, but doesn't change. |
| `label` | `string` | What it is, for a reader. |
| `size` | `Size` | "md" when not said. |
| `style` | `Style` |  |
| **`channel`** | `"hue" \| "alpha"` | "alpha": from clear to opaque. |
| `getValueText` | `(value: f64) => string` | How it is said: "210°", "40 %" when not said. |

## ColorSwatches

The one that is the colour of now is marked, also when the app keeps that as digits. Tab comes by once; the arrows choose.

| | Takes | |
|---|---|---|
| `model` | `() => Color` | It shows this and changes it: a signal, or a function that reads one field. |
| `defaultValue` | `Color` | At first, without a `model`; white when not said. |
| `onValueChange` | `(value: Color) => void` | Each move of a drag, and each key. |
| `onValueCommit` | `(value: Color) => void` | Once at the end of a drag, and after each key: a step for an undo. |
| `disabled` | `bool` |  |
| `readOnly` | `bool` | It has the focus and is read out, but doesn't change. |
| `label` | `string` | What it is, for a reader. |
| `size` | `Size` | "md" when not said. |
| `style` | `Style` |  |
| **`colors`** | `readonly Color[]` |  |
| `colorLabel` | `(color: Color) => string` | What one is called, for a reader: its digits when not said. |

## Combobox

One of many, found by typing a part of its label: Down and Up open the list and move on in it, Enter chooses. Escape closes it, and takes back what was typed. Who leaves the field without choosing leaves it as it was; who emptied it, with nothing chosen.

```tsx
<Combobox items={countries} itemKey={(c) => c.code} itemLabel={(c) => c.name}
  model={() => state.country} placeholder="Search countries" />
```

| | Takes | |
|---|---|---|
| `defaultOpen` | `bool` | Open at first, without a `model`. |
| `onOpenChange` | `(open: bool) => void` |  |
| `placement` | `Placement` |  |
| `offset` | `f64` | Between the two, in points. |
| `alignOffset` | `f64` | With "-start" and "-end": how far from the edges that would be in line. |
| `collisionPadding` | `f64` | From the window's edges: 8 when not said. |
| `anchorWidth` | `AnchorWidth` | As wide as what opens it, or at least that wide. |
| `onEscapeKeyDown` | `Handler` |  |
| `onInteractOutside` | `Handler` |  |
| `placeholder` | `string` | Shown while nothing is chosen. |
| `disabled` | `bool` |  |
| `readOnly` | `bool` | It has the focus and is read out, but doesn't open. |
| `invalid` | `bool` | What is chosen isn't right, or nothing is. |
| `required` | `bool` |  |
| `clearable` | `bool` | While something is chosen there is a cross, which takes it away: the `model` is null then, or empty. |
| `clearLabel` | `string` | What the cross does, for a reader: "Clear" when not said. |
| `label` | `string` | Its name, when no `Field.Label` says. |
| `color` | `Hue` | "primary" when not said. |
| `size` | `Size` | "md" when not said. |
| `style` | `Style` |  |
| `emptyText` | `string` | Shown when nothing fits what was typed: "No match" when not said. |
| `filter` | `((item: T, query: string) => bool) \| false` | What fits: when not said, what has the text in its label, in small or capital letters. `false`: all of them, when the app looks for the items itself, by what `onInputValueChange` says. |
| `onInputValueChange` | `(text: string) => void` | What is typed, with each letter. |
| `removeLabel` | `string` | Of several: what the cross of a tag does, for a reader, before its text. "Remove" when not said. |
| **`items`** | `T[]` |  |
| `itemLabel` | `(item: T) => string` | What is shown, and found by typing. An item that is a text is its own. |
| `itemKey` | `(item: T) => string` | What tells one item from the others: its label when not said. |
| `itemValue` | `(item: T) => V` | What the `model` holds of an item: the item when not said. |
| `itemDisabled` | `(item: T) => bool` |  |
| `itemGroup` | `(item: T) => string` | The heading it stands under. Those with the same one stand together, in the order the first of each come. |
| `model` | `() => V \| null` | `model={() => state.country}`: null while nothing is chosen. |
| `defaultValue` | `V` | At first, without a `model`. |
| `onValueChange` | `(value: V \| null) => void` | Null: nothing is chosen any more. |
| `slots` | `{ item?: (item: T) => Element }` |  |

## MultiCombobox

A `Combobox` of several: a choice adds an item, which is a tag before the text then, or takes it away; the text is emptied, and the list stays open. Backspace in an empty text, or Left, goes to the tags: there Backspace and Delete take one away.

```tsx
<MultiCombobox items={countries} itemKey={(c) => c.code} itemLabel={(c) => c.name} model={() => state.countries} />
```

| | Takes | |
|---|---|---|
| `defaultOpen` | `bool` | Open at first, without a `model`. |
| `onOpenChange` | `(open: bool) => void` |  |
| `placement` | `Placement` |  |
| `offset` | `f64` | Between the two, in points. |
| `alignOffset` | `f64` | With "-start" and "-end": how far from the edges that would be in line. |
| `collisionPadding` | `f64` | From the window's edges: 8 when not said. |
| `anchorWidth` | `AnchorWidth` | As wide as what opens it, or at least that wide. |
| `onEscapeKeyDown` | `Handler` |  |
| `onInteractOutside` | `Handler` |  |
| `placeholder` | `string` | Shown while nothing is chosen. |
| `disabled` | `bool` |  |
| `readOnly` | `bool` | It has the focus and is read out, but doesn't open. |
| `invalid` | `bool` | What is chosen isn't right, or nothing is. |
| `required` | `bool` |  |
| `clearable` | `bool` | While something is chosen there is a cross, which takes it away: the `model` is null then, or empty. |
| `clearLabel` | `string` | What the cross does, for a reader: "Clear" when not said. |
| `label` | `string` | Its name, when no `Field.Label` says. |
| `color` | `Hue` | "primary" when not said. |
| `size` | `Size` | "md" when not said. |
| `style` | `Style` |  |
| `emptyText` | `string` | Shown when nothing fits what was typed: "No match" when not said. |
| `filter` | `((item: T, query: string) => bool) \| false` | What fits: when not said, what has the text in its label, in small or capital letters. `false`: all of them, when the app looks for the items itself, by what `onInputValueChange` says. |
| `onInputValueChange` | `(text: string) => void` | What is typed, with each letter. |
| `removeLabel` | `string` | Of several: what the cross of a tag does, for a reader, before its text. "Remove" when not said. |
| **`items`** | `T[]` |  |
| `itemLabel` | `(item: T) => string` | What is shown, and found by typing. An item that is a text is its own. |
| `itemKey` | `(item: T) => string` | What tells one item from the others: its label when not said. |
| `itemValue` | `(item: T) => V` | What the `model` holds of an item: the item when not said. |
| `itemDisabled` | `(item: T) => bool` |  |
| `itemGroup` | `(item: T) => string` | The heading it stands under. Those with the same one stand together, in the order the first of each come. |
| `model` | `() => V[]` | `model={() => state.countries}`: empty while nothing is chosen. It is given a new array each time. |
| `defaultValue` | `V[]` | At first, without a `model`. |
| `onValueChange` | `(value: V[]) => void` | All that are chosen now. |
| `slots` | `{ item?: (item: T) => Element; value?: (values: V[]) => Element }` | `value`: what is chosen, in a closed `MultiSelect`: their labels with commas when not said. |

## DateField

A date, typed by its parts, or chosen from the calendar that its button opens, or Alt+Down: `born` is a `Day | null`, and never a day that can't be chosen: what is typed gets there when the focus leaves, or by Enter, and 30 February, half a date or one after `max` stays written, is marked as wrong, and is null for the app. A `Field` around it says what is wrong, and its `validate()` fails until it is mended or emptied.

```tsx
<Field.Root required validate={() => state.born === null ? "Please say when." : null}>
  <Field.Label>Born</Field.Label>
  <DateField model={() => state.born} max={today()} />
  <Field.Error />
</Field.Root>
```

| | Takes | |
|---|---|---|
| `min` | `Day` | The first day that can be chosen, and the last. |
| `max` | `Day` |  |
| `dayDisabled` | `(day: Day) => bool` | One between them that can't be. No range goes over it. |
| `today` | `Day` | The day with the mark: the clock's when not said. |
| `weekNumbers` | `bool` | Each week has its number before it. |
| `disabled` | `bool` |  |
| `readOnly` | `bool` | The focus moves, and nothing is chosen. |
| `label` | `string` | What it is about, when no text beside it says. |
| `color` | `Hue` | "primary" when not said. |
| `size` | `Size` | "md" when not said. |
| `style` | `Style` |  |
| `ref` | `Ref<DateHandle>` | What the app can ask it for later. |
| `invalid` | `bool` | What is chosen isn't right, or nothing is. |
| `required` | `bool` |  |
| `autoFocus` | `bool` | Takes the focus when it appears. |
| `placement` | `Placement` | Where the calendar opens: "bottom-start" when not said. |
| `defaultOpen` | `bool` | The calendar is open at first. |
| `onOpenChange` | `(open: bool) => void` |  |
| `model` | `() => Day \| null` | It shows this and changes it: a signal, or a function that reads one field. |
| `defaultValue` | `Day` | At first, without a `model`. |
| `onValueChange` | `(day: Day \| null) => void` | Null: nothing is written any more, or no day that can be chosen. |

## DateRangeField

The days from one to another, typed, or chosen from a calendar: `<DateRangeField label="Your stay" model={() => state.stay} />`. `stay` is a `DayRange | null`. All else is as in `DateField`.

| | Takes | |
|---|---|---|
| `min` | `Day` | The first day that can be chosen, and the last. |
| `max` | `Day` |  |
| `dayDisabled` | `(day: Day) => bool` | One between them that can't be. No range goes over it. |
| `today` | `Day` | The day with the mark: the clock's when not said. |
| `weekNumbers` | `bool` | Each week has its number before it. |
| `disabled` | `bool` |  |
| `readOnly` | `bool` | The focus moves, and nothing is chosen. |
| `label` | `string` | What it is about, when no text beside it says. |
| `color` | `Hue` | "primary" when not said. |
| `size` | `Size` | "md" when not said. |
| `style` | `Style` |  |
| `ref` | `Ref<DateHandle>` | What the app can ask it for later. |
| `invalid` | `bool` | What is chosen isn't right, or nothing is. |
| `required` | `bool` |  |
| `autoFocus` | `bool` | Takes the focus when it appears. |
| `placement` | `Placement` | Where the calendar opens: "bottom-start" when not said. |
| `defaultOpen` | `bool` | The calendar is open at first. |
| `onOpenChange` | `(open: bool) => void` |  |
| `model` | `() => DayRange \| null` | It shows this and changes it: a signal, or a function that reads one field. |
| `defaultValue` | `DayRange` | At first, without a `model`. |
| `onValueChange` | `(days: DayRange \| null) => void` | Null: nothing is written any more, or no days that can be chosen. |

## Divider

`<Divider />`, or `<Divider>or</Divider>`.

| | Takes | |
|---|---|---|
| `orientation` | `"horizontal" \| "vertical"` | Lying, between what is below each other, when not said. "vertical": in a row. |
| `style` | `Style` |  |

## Field

A control with its label, a hint, and what is wrong. Any control of the kit in it takes over what the root says, and a press on the label is one on the control: What only the app can find, as a name that is taken, it says itself: `invalid={…}` on the root, and `{taken.value && <Field.Error>This name is taken.</Field.Error>}`.

```tsx
<Field.Root required validate={() => state.email.includes("@") ? null : "This is no address."}>
  <Field.Label>Email</Field.Label>
  <Input model={() => state.email} placeholder="you@example.com" />
  <Field.Description>We write once a month.</Field.Description>
  <Field.Error />
</Field.Root>
```

**`<Field.Root>`**

| | Takes | |
|---|---|---|
| `disabled` | `bool` |  |
| `invalid` | `bool` | What is in it isn't right: the app found that itself. |
| `required` | `bool` | It is to be filled in: the label has a star. That it is, `validate` has to look. |
| `readOnly` | `bool` |  |
| `size` | `Size` | Of the label and the control; "md" when not said. |
| `validate` | `(value: FieldValue) => string \| null` | What is wrong with the value, to be shown by `Field.Error`; null: nothing. What is disabled isn't looked at. |
| `validateOn` | `FieldValidateOn` | "blur" when not said: when the focus leaves it. "submit": when `validate()` of its `ref` is called. |
| `style` | `Style` |  |
| `ref` | `Ref<FieldHandle>` | What the app can ask it for later. |

**`<Field.Label>`**

| | Takes | |
|---|---|---|
| `style` | `Style` |  |

**`<Field.Description>`** Takes what `<Field.Label>` takes.

**`<Field.Error>`** Takes what `<Field.Label>` takes.

## Drawer

More of the app, beside what one is doing. The parts are `Dialog`'s:

```tsx
<Drawer.Root model={() => state.filters} variant="auto">
  <Drawer.Trigger>Filters</Drawer.Trigger>
  <Drawer.Popup label="Filters">
    <Drawer.Title>Filters</Drawer.Title>
    …
    <Drawer.Footer><Drawer.Close>Done</Drawer.Close></Drawer.Footer>
  </Drawer.Popup>
</Drawer.Root>
```

**`<Drawer.Root>`**

| | Takes | |
|---|---|---|
| `model` | `() => bool` | It shows this and changes it: a signal, or a function that reads one field. |
| `defaultOpen` | `bool` | Open at first, without a `model`. |
| `onOpenChange` | `(open: bool) => void` |  |
| `onEscapeKeyDown` | `Handler` |  |
| `onInteractOutside` | `Handler` |  |
| `modal` | `bool` | Nothing else can be used while it is open. True when not said. |
| `dismissible` | `bool` | Escape and a press beside it close it. True when not said. |
| `role` | `"dialog" \| "alertdialog"` | "alertdialog": it interrupts, to ask before something is lost. A press beside it doesn't close it then, `Dialog.Cancel` has the focus first, and a screen reader reads all of it out. |
| `onClose` | `(reason: DialogCloseReason, value: string \| undefined) => void` | Why it closed, and the `value` of the `Dialog.Close` that did it. Not when the app closed it. |
| `model:stop` | `() => f64` | It shows this and changes it: a signal, or a function that reads one field. |
| `variant` | `DrawerVariant` | "auto" when not said. |
| `side` | `"left" \| "right"` | For a panel at the side: "left" when not said. A sheet passes it over. |
| `stops` | `readonly f64[]` | For a sheet: how much of the window's free height it may take, each a share and the next one larger: `[0.5, 1.0]` is half of it, then all. A finger leaves it at one of them, and its bar is a button that goes to the next. As high as what is in it when not said. Read once. A panel passes it over, and so does a sheet on a stage without a window. |
| `defaultStop` | `f64` | Which of `stops` it has at first, without a `model:stop`: the first one when not said. |
| `onStopChange` | `(stop: f64) => void` |  |
| `stopLabel` | `(stop: f64, last: bool) => string` | What a reader says of the bar: "Sheet, 50 % open", and "Sheet, fully open" of the last one. |

**`<Drawer.Trigger>`** is [`<Dialog.Trigger>`](#dialog).

**`<Drawer.Popup>`**

| | Takes | |
|---|---|---|
| `style` | `Style` |  |
| `label` | `string` |  |

**`<Drawer.Title>`** is [`<Dialog.Title>`](#dialog).

**`<Drawer.Description>`** is [`<Dialog.Description>`](#dialog).

**`<Drawer.Footer>`** is [`<Dialog.Footer>`](#dialog).

**`<Drawer.Close>`** is [`<Dialog.Close>`](#dialog).

## Input

One line of text. With a label and a hint it stands in a `Field`: A press on what is in its slots leaves the focus in the text.

```tsx
<Input label="Search" model={() => state.query} placeholder="Search" slots={{ start: () => <Lens /> }} />
<Input
  type={shown.value ? "text" : "password"}
  model={() => state.password}
  slots={{ end: () => <Button size="xs" variant="ghost" onPress={turn}>{shown.value ? "Hide" : "Show"}</Button> }}
/>
```

| | Takes | |
|---|---|---|
| `disabled` | `bool` |  |
| `readOnly` | `bool` | What is in it can be read and copied, not changed. |
| `invalid` | `bool` | What is in it isn't right. |
| `required` | `bool` |  |
| `autoFocus` | `bool` | Takes the focus when it appears. |
| `label` | `string` | Its name, when no `Field.Label` says. |
| `placeholder` | `string` | Shown while it is empty. |
| `onFocus` | `(e: UiEvent) => unknown` |  |
| `onBlur` | `(e: UiEvent) => unknown` |  |
| `onKey` | `(e: UiEvent) => unknown` | Before the text gets the key: `e.stop()` keeps it from that. |
| `color` | `Hue` | Of its edge while it has the focus; "primary" when not said. |
| `size` | `Size` | "md" when not said. |
| `style` | `Style` |  |
| `model` | `() => string` | It shows this and changes it: a signal, or a function that reads one field. |
| `defaultValue` | `string` | At first, without a `model`. |
| `onValueChange` | `(value: string) => void` |  |
| `type` | `InputType` | "password": a dot for each letter. To show it for a while, say "text". The others only choose a phone's keyboard, as HTML's do. |
| `inputMode` | `InputMode` | HTML's `inputmode`, `autocomplete` and `enterkeyhint`, for a keyboard on the screen: its keys, what it may offer, its return key. |
| `autoComplete` | `AutoComplete` |  |
| `enterKeyHint` | `EnterKeyHint` |  |
| `maxLength` | `i64` | So many letters may be typed. |
| `slots.start` | `() => Child` |  |
| `slots.end` | `() => Child` |  |
| `ref` | `Ref<TextHandle>` | What the app can ask it for later. |

## Kbd

`<Kbd keys="mod+k" />`, or a text of one's own: `<Kbd>Any key</Kbd>`. It only shows them.

| | Takes | |
|---|---|---|
| `keys` | `string` | As `keys` and `keyShortcuts` take them: "mod+shift+k" is "⇧⌘K" on a Mac and "Ctrl+Shift+K" elsewhere. |
| `size` | `Size` | "md" when not said. |
| `style` | `Style` |  |

## Dialog

Something asked above all else: what is under it can't be used meanwhile. It is filled with the parts of a `Card`.

```tsx
<Dialog.Root onClose={(why, value) => { if (value === "deleted") remove(); }}>
  <Dialog.Trigger color="error" variant="soft">Delete …</Dialog.Trigger>
  <Dialog.Popup label="Delete the file?">
    <Dialog.Title>Delete the file?</Dialog.Title>
    <Dialog.Description>It can't be brought back.</Dialog.Description>
    <Dialog.Footer>
      <Dialog.Cancel>Keep it</Dialog.Cancel>
      <Dialog.Close value="deleted" color="error" variant="solid">Delete</Dialog.Close>
    </Dialog.Footer>
  </Dialog.Popup>
</Dialog.Root>
```

**`<Dialog.Root>`**

| | Takes | |
|---|---|---|
| `model` | `() => bool` | It shows this and changes it: a signal, or a function that reads one field. |
| `defaultOpen` | `bool` | Open at first, without a `model`. |
| `onOpenChange` | `(open: bool) => void` |  |
| `onEscapeKeyDown` | `Handler` |  |
| `onInteractOutside` | `Handler` |  |
| `modal` | `bool` | Nothing else can be used while it is open. True when not said. |
| `dismissible` | `bool` | Escape and a press beside it close it. True when not said. |
| `role` | `"dialog" \| "alertdialog"` | "alertdialog": it interrupts, to ask before something is lost. A press beside it doesn't close it then, `Dialog.Cancel` has the focus first, and a screen reader reads all of it out. |
| `onClose` | `(reason: DialogCloseReason, value: string \| undefined) => void` | Why it closed, and the `value` of the `Dialog.Close` that did it. Not when the app closed it. |

**`<Dialog.Trigger>`**

| | Takes | |
|---|---|---|
| `style` | `Style` |  |
| `label` | `string` |  |
| `color` | `Hue` |  |
| `variant` | `Variant` |  |
| `size` | `Size` |  |
| `disabled` | `bool` |  |
| `onPress` | `Handler` | Beside what it does anyway. |

**`<Dialog.Popup>`**

| | Takes | |
|---|---|---|
| `style` | `Style` |  |
| `label` | `string` |  |

**`<Dialog.Title>`** is [`<Card.Title>`](#card).

**`<Dialog.Description>`** is [`<Card.Description>`](#card).

**`<Dialog.Footer>`** is [`<Card.Footer>`](#card).

**`<Dialog.Close>`**

| | Takes | |
|---|---|---|
| `style` | `Style` |  |
| `label` | `string` |  |
| `color` | `Hue` |  |
| `variant` | `Variant` |  |
| `size` | `Size` |  |
| `disabled` | `bool` |  |
| `onPress` | `Handler` | Beside what it does anyway. |
| `value` | `string` |  |

**`<Dialog.Cancel>`** Takes what `<Dialog.Trigger>` takes.

## Menu

A button that opens a list of things to do, with a line between items (`Separator`), a heading over some (`GroupLabel`), and the keys that do the same (`Shortcut`, which only shows them). A `CheckboxItem` has a tick before its text, the chosen `RadioItem` a dot; the slot `mark` draws another. `ContextTrigger` opens it where the right button went down.

```tsx
<Menu.Root onSelect={(what) => act(what)}>
  <Menu.Trigger>Actions</Menu.Trigger>
  <Menu.Popup label="Actions">
    <Menu.Item value="copy">Copy<Menu.Shortcut keys="mod+c" /></Menu.Item>
    <Menu.CheckboxItem model={() => state.wifi}>Wi-Fi</Menu.CheckboxItem>
    <Menu.Separator />
    <Menu.Item value="delete" color="error">Delete</Menu.Item>
  </Menu.Popup>
</Menu.Root>
```

**`<Menu.Root>`**

| | Takes | |
|---|---|---|
| `model` | `() => bool` | It shows this and changes it: a signal, or a function that reads one field. |
| `defaultOpen` | `bool` | Open at first, without a `model`. |
| `onOpenChange` | `(open: bool) => void` |  |
| `placement` | `Placement` |  |
| `offset` | `f64` | Between the two, in points. |
| `alignOffset` | `f64` | With "-start" and "-end": how far from the edges that would be in line. |
| `collisionPadding` | `f64` | From the window's edges: 8 when not said. |
| `anchorWidth` | `AnchorWidth` | As wide as what opens it, or at least that wide. |
| `onEscapeKeyDown` | `Handler` |  |
| `onInteractOutside` | `Handler` |  |
| `onSelect` | `(value: string) => void` | The `value` of the item that was chosen. |
| `closeOnSelect` | `bool` | An item closes the menu. True when not said. |
| `loop` | `bool` | Down goes from the last item to the first. True when not said. |

**`<Menu.Trigger>`**

| | Takes | |
|---|---|---|
| `style` | `Style` |  |
| `label` | `string` |  |
| `color` | `Hue` |  |
| `variant` | `Variant` |  |
| `size` | `Size` |  |
| `disabled` | `bool` |  |
| `onPress` | `Handler` | Beside what it does anyway. |

**`<Menu.ContextTrigger>`** The right button on it opens the menu there.

| | Takes | |
|---|---|---|
| `style` | `Style` |  |
| `label` | `string` |  |

**`<Menu.Popup>`**

| | Takes | |
|---|---|---|
| `style` | `Style` |  |
| `label` | `string` |  |

**`<Menu.Item>`**

| | Takes | |
|---|---|---|
| `style` | `Style` |  |
| `label` | `string` |  |
| `value` | `string` | For the root's `onSelect`. |
| `onSelect` | `() => void` |  |
| `disabled` | `bool` |  |
| `closeOnSelect` | `bool` | This one closes the menu, or doesn't, whatever the root says. |
| `keyShortcuts` | `string` | The keys that do the same, for assistive technology: "mod+c". What they do is for an `onKey={keys({ … })}`. |
| `color` | `Hue` | "error" for what can't be taken back. The colour of all text when not said. |

**`<Menu.CheckboxItem>`**

| | Takes | |
|---|---|---|
| `style` | `Style` |  |
| `label` | `string` |  |
| `value` | `string` | For the root's `onSelect`. |
| `onSelect` | `() => void` |  |
| `disabled` | `bool` |  |
| `closeOnSelect` | `bool` | This one closes the menu, or doesn't, whatever the root says. |
| `keyShortcuts` | `string` | The keys that do the same, for assistive technology: "mod+c". What they do is for an `onKey={keys({ … })}`. |
| `model` | `() => bool` | It shows this and changes it: a signal, or a function that reads one field. |
| `slots.mark` | `(value: bool) => Child` |  |
| `defaultChecked` | `bool` | At first, without a `model`. |
| `onCheckedChange` | `(checked: bool) => void` |  |
| `color` | `Hue` |  |

**`<Menu.RadioGroup>`**

| | Takes | |
|---|---|---|
| `model` | `() => string` | It shows this and changes it: a signal, or a function that reads one field. |
| `defaultValue` | `string` | At first, without a `model`. |
| `onValueChange` | `(value: string) => void` |  |
| `style` | `Style` |  |
| `label` | `string` |  |

**`<Menu.RadioItem>`**

| | Takes | |
|---|---|---|
| `style` | `Style` |  |
| `label` | `string` |  |
| `value` | `string` | For the root's `onSelect`. |
| `onSelect` | `() => void` |  |
| `disabled` | `bool` |  |
| `closeOnSelect` | `bool` | This one closes the menu, or doesn't, whatever the root says. |
| `keyShortcuts` | `string` | The keys that do the same, for assistive technology: "mod+c". What they do is for an `onKey={keys({ … })}`. |
| `slots.mark` | `(value: bool) => Child` |  |
| **`value`** | `string` | For the group's `model`, and the root's `onSelect`. |
| `color` | `Hue` |  |

**`<Menu.Sub>`**

| | Takes | |
|---|---|---|
| `model` | `() => bool` | It shows this and changes it: a signal, or a function that reads one field. |
| `defaultOpen` | `bool` |  |
| `onOpenChange` | `(open: bool) => void` |  |
| `placement` | `Placement` | "right-start" when not said. |
| `offset` | `f64` | Between the item and the menu, in points. |
| `alignOffset` | `f64` | How far from the edges that would be in line: when not said, its first item is in line with the one that opens it. |

**`<Menu.SubTrigger>`** Its arrow at the end is drawn: two borders of a square, turned.

| | Takes | |
|---|---|---|
| `style` | `Style` |  |
| `label` | `string` |  |
| `disabled` | `bool` |  |

**`<Menu.SubPopup>`** Takes what `<Menu.Popup>` takes.

**`<Menu.Separator>`** Takes nothing.

**`<Menu.GroupLabel>`** What the items below it have in common. Takes what `<Menu.Popup>` takes.

**`<Menu.Shortcut>`** The keys that do what the item does, at its end: `<Menu.Item>Copy<Menu.Shortcut keys="mod+c" /></Menu.Item>`. It only shows them: what they do is for an `onKey={keys({ "mod+c": copy })}`. A text in it is shown instead. A screen reader says "Copy", and the keys as its user is used to; without `keys` it reads the text as a part of the item's name.

| | Takes | |
|---|---|---|
| `style` | `Style` |  |
| `label` | `string` |  |
| `keys` | `string` | As `keys` takes them: "mod+c". Shown as the system writes them: ⌘C, or Ctrl+C. |

## Popover

A small window beside what opened it; a press elsewhere closes it.

```tsx
<Popover.Root>
  <Popover.Trigger>View</Popover.Trigger>
  <Popover.Popup label="View">
    <Switch model={() => state.wifi}>Wi-Fi</Switch>
    <Popover.Close size="sm">Done</Popover.Close>
  </Popover.Popup>
</Popover.Root>
```

**`<Popover.Root>`**

| | Takes | |
|---|---|---|
| `model` | `() => bool` | It shows this and changes it: a signal, or a function that reads one field. |
| `defaultOpen` | `bool` | Open at first, without a `model`. |
| `onOpenChange` | `(open: bool) => void` |  |
| `placement` | `Placement` |  |
| `offset` | `f64` | Between the two, in points. |
| `alignOffset` | `f64` | With "-start" and "-end": how far from the edges that would be in line. |
| `collisionPadding` | `f64` | From the window's edges: 8 when not said. |
| `anchorWidth` | `AnchorWidth` | As wide as what opens it, or at least that wide. |
| `onEscapeKeyDown` | `Handler` |  |
| `onInteractOutside` | `Handler` |  |

**`<Popover.Trigger>`**

| | Takes | |
|---|---|---|
| `style` | `Style` |  |
| `label` | `string` |  |
| `color` | `Hue` |  |
| `variant` | `Variant` |  |
| `size` | `Size` |  |
| `disabled` | `bool` |  |
| `onPress` | `Handler` | Beside what it does anyway. |

**`<Popover.Anchor>`** What the popup goes beside, when that isn't the trigger: a field that the trigger is in.

| | Takes | |
|---|---|---|
| `style` | `Style` |  |
| `label` | `string` |  |

**`<Popover.Popup>`**

| | Takes | |
|---|---|---|
| `style` | `Style` |  |
| `label` | `string` |  |
| `labelledBy` | `Ref<UiElement>` |  |

**`<Popover.Title>`** is [`<Card.Title>`](#card).

**`<Popover.Description>`** is [`<Card.Description>`](#card).

**`<Popover.Close>`** Takes what `<Popover.Trigger>` takes.

## Tooltip

A few words on a thing, while the pointer rests on it or the keys are at it. Around several of them a `Group`, and the next one comes without waiting.

```tsx
<Tooltip.Root>
  <Tooltip.Trigger><Button onPress={save}>Save</Button></Tooltip.Trigger>
  <Tooltip.Popup>Keeps the file</Tooltip.Popup>
</Tooltip.Root>
```

**`<Tooltip.Group>`**

| | Takes | |
|---|---|---|
| `openDelay` | `f64` |  |
| `closeDelay` | `f64` |  |
| `skipDelay` | `f64` |  |

**`<Tooltip.Root>`**

| | Takes | |
|---|---|---|
| `model` | `() => bool` | It shows this and changes it: a signal, or a function that reads one field. |
| `defaultOpen` | `bool` | Open at first, without a `model`. |
| `onOpenChange` | `(open: bool) => void` |  |
| `placement` | `Placement` |  |
| `offset` | `f64` | Between the two, in points. |
| `alignOffset` | `f64` | With "-start" and "-end": how far from the edges that would be in line. |
| `collisionPadding` | `f64` | From the window's edges: 8 when not said. |
| `anchorWidth` | `AnchorWidth` | As wide as what opens it, or at least that wide. |
| `openDelay` | `f64` |  |
| `closeDelay` | `f64` |  |

**`<Tooltip.Trigger>`** What it is about, or a box around that: it doesn't take the focus itself.

| | Takes | |
|---|---|---|
| `style` | `Style` |  |
| `label` | `string` |  |
| `onPress` | `Handler` |  |

**`<Tooltip.Popup>`**

| | Takes | |
|---|---|---|
| `style` | `Style` |  |
| `label` | `string` |  |

## LocaleProvider

The components in it write dates as `dates` says:

```tsx
const AMERICAN: DateLocale = { ...ENGLISH_DATES, order: "mdy", firstWeekday: 0, firstWeekDays: 1 };
<LocaleProvider dates={AMERICAN}>…</LocaleProvider>
```

| | Takes | |
|---|---|---|
| `dates` | `DateLocale` | Keep it outside the render: another object renders all calendars anew. |

## NumberInput

A number that is known: typed, or stepped by the arrows, with Shift ten at once, and by its two buttons. An empty field is `null`, not 0: so `quantity` is an `f64 | null`. What is typed gets to the model when the focus leaves, and by Enter: brought to the nearest value that it takes, and what is no number is forgotten. A shortcut finds it there too, when it is taken as it stands.

```tsx
<NumberInput label="Quantity" min={0.0} max={99.0} model={() => state.quantity} />
<NumberInput label="Price" step={0.05} model={() => state.price} format={(v) => `${v.toFixed(2)} €`} parse={priceOf} />
```

| | Takes | |
|---|---|---|
| `disabled` | `bool` |  |
| `readOnly` | `bool` | What is in it can be read and copied, not changed. |
| `invalid` | `bool` | What is in it isn't right. |
| `required` | `bool` |  |
| `autoFocus` | `bool` | Takes the focus when it appears. |
| `label` | `string` | Its name, when no `Field.Label` says. |
| `placeholder` | `string` | Shown while it is empty. |
| `onFocus` | `(e: UiEvent) => unknown` |  |
| `onBlur` | `(e: UiEvent) => unknown` |  |
| `onKey` | `(e: UiEvent) => unknown` | Before the text gets the key: `e.stop()` keeps it from that. |
| `color` | `Hue` | Of its edge while it has the focus; "primary" when not said. |
| `size` | `Size` | "md" when not said. |
| `style` | `Style` |  |
| `model` | `() => f64 \| null` | It shows this and changes it: a signal, or a function that reads one field. |
| `defaultValue` | `f64 \| null` | At first, without a `model`; empty when not said. |
| `onValueChange` | `(value: f64 \| null) => void` | Null: it is empty. |
| `min` | `f64` |  |
| `max` | `f64` |  |
| `step` | `f64` | It takes only values that are so many of these from `min`, or from 0; 1 when not said. |
| `largeStep` | `f64` | What Page Up, Page Down and an arrow with Shift go; ten steps when not said. |
| `format` | `(value: f64) => string` | How it is written while nobody types; and what was typed, as a number again, or null when it is none. |
| `parse` | `(text: string) => f64 \| null` |  |
| `ref` | `Ref<TextHandle>` | What the app can ask it for later. |

## Pagination

`<Pagination count={12.0} model={() => state.page} />`. The row is as long whatever page is open. At the first and the last page the buttons that go no further keep the focus.

| | Takes | |
|---|---|---|
| `model` | `() => f64` | It shows this and changes it: a signal, or a function that reads one field. |
| **`count`** | `f64` | How many pages there are. |
| `defaultPage` | `f64` | The first is 1: that when not said, without a `model`. |
| `onPageChange` | `(page: f64) => void` |  |
| `siblingCount` | `f64` | So many beside the one that is open, on each side: 1 when not said. None in a narrow window, whatever is said. |
| `boundaryCount` | `f64` | So many at each end: 1 when not said, and in a narrow window whatever is said. |
| `withEdges` | `bool` | Buttons to the first and the last page too. Not in a narrow window: there the two pages stand in the row by their numbers. |
| `disabled` | `bool` |  |
| `label` | `string` | What it is, for a reader: "Pagination" when not said. |
| `pageLabel` | `(page: f64, current: bool) => string` | What a reader says of a page: "Page 3", and "Page 3, current" of the one that is open. |
| `prevLabel` | `string` |  |
| `nextLabel` | `string` |  |
| `firstLabel` | `string` |  |
| `lastLabel` | `string` |  |
| `color` | `Hue` | Of the page that is open: "primary" when not said. |
| `size` | `Size` | "md" when not said. |
| `style` | `Style` |  |

## Progress

How much is done, when somebody knows, and that it goes on when nobody does:

```tsx
<Progress label="Copying" value={copied.value} max={files.length} />
<Progress label="Connecting" />
```

| | Takes | |
|---|---|---|
| `value` | `f64 \| null` | From `min` to `max`. Not said or null: it goes on, but nobody knows how far. |
| `min` | `f64` | 0 when not said. |
| `max` | `f64` | 100 when not said. |
| `label` | `string` | What it is that goes on. |
| `getValueText` | `(value: f64) => string` | How the value is said: "3 of 5 files". A percentage when not said. |
| `color` | `Hue` | "primary" when not said. |
| `size` | `Size` | "md" when not said. |
| `style` | `Style` |  |

## RadioGroup

One of a few, which are all to be seen. Tab comes by it once; the arrows choose.

```tsx
<RadioGroup.Root model={() => state.plan} label="Plan">
  <RadioGroup.Item value="free">Free</RadioGroup.Item>
  <RadioGroup.Item value="pro">Pro</RadioGroup.Item>
</RadioGroup.Root>
```

**`<RadioGroup.Root>`**

| | Takes | |
|---|---|---|
| `model` | `() => string` | It shows this and changes it: a signal, or a function that reads one field. |
| `defaultValue` | `string` | At first, without a `model`. |
| `onValueChange` | `(value: string) => void` |  |
| `orientation` | `Orientation` | Below each other ("vertical") when not said. All four arrows go on either way. |
| `disabled` | `bool` |  |
| `readOnly` | `bool` | The arrows move the focus, and nothing is chosen. |
| `invalid` | `bool` | What is chosen isn't right, or nothing is. |
| `required` | `bool` |  |
| `label` | `string` | What is asked, when no text beside it says. |
| `color` | `Hue` | "primary" when not said. |
| `size` | `Size` | "md" when not said. |
| `style` | `Style` |  |

**`<RadioGroup.Item>`**

| | Takes | |
|---|---|---|
| **`value`** | `string` |  |
| `disabled` | `bool` |  |
| `label` | `string` |  |
| `style` | `Style` |  |

## RangeSlider

Two numbers between two others, the lower one first; the thumbs never pass each other: The keys are those of a `Slider`, on the thumb that has the focus: Home and End go as far as the other one lets it.

```tsx
<RangeSlider label="Price" labels={["Lowest price", "Highest price"]} max={500.0} model={() => state.price} />
```

| | Takes | |
|---|---|---|
| `model` | `() => SliderRange` | It shows this and changes it: a signal, or a function that reads one field. |
| `defaultValue` | `SliderRange` | At first, without a `model`; from `min` to `max` when not said. |
| `onValueChange` | `(value: SliderRange) => void` | Each change gives a new one. |
| `onValueCommit` | `(value: SliderRange) => void` | Once at the end of a drag, and after each key: when it is time to do what costs something. |
| `min` | `f64` | 0 when not said. |
| `max` | `f64` | 100 when not said. |
| `step` | `f64` | They take only values that are so many of these from `min`, and `max`; 1 when not said, 0: any. |
| `largeStep` | `f64` | What Page Up, Page Down and an arrow with Shift go; ten steps when not said. |
| `minStepsBetweenThumbs` | `f64` | So many steps are always between the two; 0 when not said: they may be the same. |
| `disabled` | `bool` |  |
| `readOnly` | `bool` | Both have the focus and are read out, but don't change. |
| `label` | `string` | What the two are of. |
| `labels` | `[string, string]` | What each is: "Minimum" and "Maximum" when not said. |
| `getValueText` | `(value: f64, index: i64) => string` | How each is said: "20 %". The number when not said. `index`: 0 for the lower one. |
| `orientation` | `"horizontal" \| "vertical"` | "vertical": from below upwards. As high as the row it is in, or as its style says. |
| `color` | `Hue` | "primary" when not said. |
| `size` | `Size` | "md" when not said. |
| `style` | `Style` |  |

## Center

What is in it is in its middle, both ways. It takes the room that is left in what it is in, or there would be no middle to go to: beside others in a `Row` it moves them aside. `style={{ grow: 0.0 }}` undoes that.

| | Takes | |
|---|---|---|
| `<view>` |  | All that a `<view>` can have ([the list](styles.md)). |
| `children` | `Children` |  |

## Column

Below each other: `<Column gap={8.0}>…</Column>`.

| | Takes | |
|---|---|---|
| `<view>` |  | All that a `<view>` can have ([the list](styles.md)). |
| `children` | `Children` |  |
| `gap` | `f64` | The room between two of them, and between two lines. |
| `align` | `"stretch" \| "start" \| "center" \| "end" \| "baseline"` | Across the line: "stretch" when not said, as in a style. |
| `justify` | `"start" \| "center" \| "end" \| "between" \| "around" \| "evenly"` | Along the line. |
| `wrap` | `bool \| "reverse"` | What doesn't fit goes on in another line. |

## Row

Side by side, from the left. It centres nothing by itself: what is lower than the row is as high as the row, or at its top when it has a height. `align="center"` puts it in the middle.

```tsx
<Row gap={12.0} align="center"><Avatar name="Ada" /><text>Ada</text></Row>
```

| | Takes | |
|---|---|---|
| `<view>` |  | All that a `<view>` can have ([the list](styles.md)). |
| `children` | `Children` |  |
| `gap` | `f64` | The room between two of them, and between two lines. |
| `align` | `"stretch" \| "start" \| "center" \| "end" \| "baseline"` | Across the line: "stretch" when not said, as in a style. |
| `justify` | `"start" \| "center" \| "end" \| "between" \| "around" \| "evenly"` | Along the line. |
| `wrap` | `bool \| "reverse"` | What doesn't fit goes on in another line. |

## Spacer

Takes the room that is left in a `Row` or a `Column`, so that what comes after it is at the end; with a `size`, so many points, whichever way they go. Where they have a `gap`, that is on both sides of it.

| | Takes | |
|---|---|---|
| `<view>` |  | All that a `<view>` can have ([the list](styles.md)). |
| `children` | `Children` |  |
| `size` | `f64` | So many points, no more and no less. All the room that is left when not said. |

## Stack

What is in it lies over each other, later ones on top, and the largest makes its size. Each is as large as the stack, or where `align` and `justify` say; one alone goes elsewhere by its own `alignSelf` and `justifySelf`. What is `position: "absolute"` counts for nothing in the size.

```tsx
<Stack align="end" justify="end"><Photo /><Badge>New</Badge></Stack>
```

| | Takes | |
|---|---|---|
| `<view>` |  | All that a `<view>` can have ([the list](styles.md)). |
| `children` | `Children` |  |
| `align` | `"stretch" \| "start" \| "center" \| "end" \| "baseline"` | Up and down: "stretch" when not said, as high as the stack. |
| `justify` | `"stretch" \| "start" \| "center" \| "end"` | From left to right: "stretch" when not said, as wide as the stack. |

## MultiSelect

A `Select` of several: a choice adds an item or takes it away, and the list stays open. (A component of its own, not a `multiple` of `Select`: JSX passes by the overloads of a function, docs/velt-gaps.md.)

```tsx
<MultiSelect items={countries} itemValue={(c) => c.code} itemLabel={(c) => c.name} model={() => state.codes} />
```

| | Takes | |
|---|---|---|
| `defaultOpen` | `bool` | Open at first, without a `model`. |
| `onOpenChange` | `(open: bool) => void` |  |
| `placement` | `Placement` |  |
| `offset` | `f64` | Between the two, in points. |
| `alignOffset` | `f64` | With "-start" and "-end": how far from the edges that would be in line. |
| `collisionPadding` | `f64` | From the window's edges: 8 when not said. |
| `anchorWidth` | `AnchorWidth` | As wide as what opens it, or at least that wide. |
| `onEscapeKeyDown` | `Handler` |  |
| `onInteractOutside` | `Handler` |  |
| `placeholder` | `string` | Shown while nothing is chosen. |
| `disabled` | `bool` |  |
| `readOnly` | `bool` | It has the focus and is read out, but doesn't open. |
| `invalid` | `bool` | What is chosen isn't right, or nothing is. |
| `required` | `bool` |  |
| `clearable` | `bool` | While something is chosen there is a cross, which takes it away: the `model` is null then, or empty. |
| `clearLabel` | `string` | What the cross does, for a reader: "Clear" when not said. |
| `label` | `string` | Its name, when no `Field.Label` says. |
| `color` | `Hue` | "primary" when not said. |
| `size` | `Size` | "md" when not said. |
| `style` | `Style` |  |
| **`items`** | `T[]` |  |
| `itemLabel` | `(item: T) => string` | What is shown, and found by typing. An item that is a text is its own. |
| `itemKey` | `(item: T) => string` | What tells one item from the others: its label when not said. |
| `itemValue` | `(item: T) => V` | What the `model` holds of an item: the item when not said. |
| `itemDisabled` | `(item: T) => bool` |  |
| `itemGroup` | `(item: T) => string` | The heading it stands under. Those with the same one stand together, in the order the first of each come. |
| `model` | `() => V[]` | `model={() => state.countries}`: empty while nothing is chosen. It is given a new array each time. |
| `defaultValue` | `V[]` | At first, without a `model`. |
| `onValueChange` | `(value: V[]) => void` | All that are chosen now. |
| `slots` | `{ item?: (item: T) => Element; value?: (values: V[]) => Element }` | `value`: what is chosen, in a closed `MultiSelect`: their labels with commas when not said. |

## Select

One of many, in a box that opens a list: The arrows, Enter and Space open it; there the arrows move on, letters find an item, and Enter or Space chooses it. Escape and Tab close it and choose nothing. While it is closed letters choose at once. Ten thousand items are no matter: only those that are seen exist. `V` is what the `model` holds. Where neither that nor `defaultValue` nor `itemValue` says what it is, it is the items' type.

```tsx
<Select items={countries} itemKey={(c) => c.code} itemLabel={(c) => c.name}
  model={() => state.country} placeholder="Pick a country" />
<Select items={countries} itemValue={(c) => c.code} itemLabel={(c) => c.name} model={() => state.code} />
<Select items={["Small", "Large"]} defaultValue="Small" slots={{ item: (size) => <Tag size={size} /> }} />
```

| | Takes | |
|---|---|---|
| `defaultOpen` | `bool` | Open at first, without a `model`. |
| `onOpenChange` | `(open: bool) => void` |  |
| `placement` | `Placement` |  |
| `offset` | `f64` | Between the two, in points. |
| `alignOffset` | `f64` | With "-start" and "-end": how far from the edges that would be in line. |
| `collisionPadding` | `f64` | From the window's edges: 8 when not said. |
| `anchorWidth` | `AnchorWidth` | As wide as what opens it, or at least that wide. |
| `onEscapeKeyDown` | `Handler` |  |
| `onInteractOutside` | `Handler` |  |
| `placeholder` | `string` | Shown while nothing is chosen. |
| `disabled` | `bool` |  |
| `readOnly` | `bool` | It has the focus and is read out, but doesn't open. |
| `invalid` | `bool` | What is chosen isn't right, or nothing is. |
| `required` | `bool` |  |
| `clearable` | `bool` | While something is chosen there is a cross, which takes it away: the `model` is null then, or empty. |
| `clearLabel` | `string` | What the cross does, for a reader: "Clear" when not said. |
| `label` | `string` | Its name, when no `Field.Label` says. |
| `color` | `Hue` | "primary" when not said. |
| `size` | `Size` | "md" when not said. |
| `style` | `Style` |  |
| **`items`** | `T[]` |  |
| `itemLabel` | `(item: T) => string` | What is shown, and found by typing. An item that is a text is its own. |
| `itemKey` | `(item: T) => string` | What tells one item from the others: its label when not said. |
| `itemValue` | `(item: T) => V` | What the `model` holds of an item: the item when not said. |
| `itemDisabled` | `(item: T) => bool` |  |
| `itemGroup` | `(item: T) => string` | The heading it stands under. Those with the same one stand together, in the order the first of each come. |
| `model` | `() => V \| null` | `model={() => state.country}`: null while nothing is chosen. |
| `defaultValue` | `V` | At first, without a `model`. |
| `onValueChange` | `(value: V \| null) => void` | Null: nothing is chosen any more. |
| `slots` | `{ item?: (item: T) => Element }` |  |

## Skeleton

The shape of what is on its way: `<Skeleton style={{ width: 200.0, height: 16.0 }} />`. What stands in it holds its room, unseen and out of reach, and shows once `loading` is false, so nothing jumps:

```tsx
<Skeleton loading={user.loading}><text>{user.value?.name ?? "Somebody"}</text></Skeleton>
```

| | Takes | |
|---|---|---|
| `loading` | `bool` | False: what is in it shows. True when not said. |
| `label` | `string` | What a reader says of it while it loads: "Loading" when not said. |
| `decorative` | `bool` | Something beside it says so already, or another of many: it isn't read out. |
| `style` | `Style` | How large it is, when nothing in it says. |

## ThemeProvider

The components in it look as `theme` says. It is the ground they stand on too, and fills what it is in.

| | Takes | |
|---|---|---|
| `theme` | `Theme` | `LIGHT` when not said. One for a part of an app is made from the app's own theme, `{ ...MINE, primary: … }`, and not from `useTheme()`: what that gives has all of `adapt` in it already, and would get it a second time. |
| `looks` | `Looks` | Other looks for some parts, everywhere in it: Keep it outside the render: another object makes all styles anew. |
| `adapt` | `Adapt` | How the theme and the looks differ by where the app runs: on which system, in a narrow window, under a finger, and for who wants more contrast (adapt.velt). The kit's own `ADAPT` when not said, and `{}` for nothing. Keep it outside the render, as `looks`. |
| `narrowBelow` | `f64` | Below so many points across the window is narrow: 600 when not said. |
| `textSizeMost` | `f64` | The most that the person's text size makes of what is in it, as a factor of 1 or more, text and controls: `textSizeMost={1.3}`. When not said, controls grow to twice their size, and text that stands free follows the person in full. It is the word of a style, for who has no kit; around the kit's controls say it here, as a style holds their text and not their height. Of several around each other the lowest counts. |
| `style` | `Style` |  |

## Slider

A number between two others, when about right is right enough:

```tsx
<Slider label="Volume" model={() => state.volume} />
<Slider label="Price" min={0} max={2.0} step={0.05} model={() => state.price} onValueCommit={search} />
```

| | Takes | |
|---|---|---|
| `model` | `() => f64` | It shows this and changes it: a signal, or a function that reads one field. |
| `defaultValue` | `f64` | At first, without a `model`; `min` when not said. |
| `onValueChange` | `(value: f64) => void` |  |
| `onValueCommit` | `(value: f64) => void` | Once at the end of a drag, and after each key: when it is time to do what costs something. |
| `min` | `f64` | 0 when not said. |
| `max` | `f64` | 100 when not said. |
| `step` | `f64` | It takes only values that are so many of these from `min`, and `max`; 1 when not said, 0: any. |
| `largeStep` | `f64` | What Page Up, Page Down and an arrow with Shift go; ten steps when not said. |
| `disabled` | `bool` |  |
| `readOnly` | `bool` | It has the focus and is read out, but doesn't change. |
| `label` | `string` | What the number is of. |
| `getValueText` | `(value: f64) => string` | How it is said: "20 %". The number when not said. |
| `orientation` | `"horizontal" \| "vertical"` | "vertical": from below upwards. As high as the row it is in, or as its style says. |
| `color` | `Hue` | "primary" when not said. |
| `size` | `Size` | "md" when not said. |
| `style` | `Style` |  |

## Spinner

Something takes its time, and nobody knows how long: `<Spinner label="Loading the photos" />`.

| | Takes | |
|---|---|---|
| `color` | `Hue` | "primary" when not said. |
| `size` | `Size` | "md" when not said. |
| `label` | `string` | What is waited for: "Loading" when not said. |
| `decorative` | `bool` | Something beside it says so already: it isn't read out. |

## Split

Areas beside each other, or above each other with `direction="column"`, whose borders are dragged: One `Fill` takes the room that is left; each `Pane`, before or after it, has a size of its own and one border, on its side towards the fill. When the window gets too small the fill gives way first, then the panes together, and what the models hold stays as it is. Tab comes by each border: the arrows move it, with Shift further, Home and End go to its ends, and Enter folds a `foldable` pane or opens it. Two presses give a pane its `defaultSize` again.

```tsx
<Split.Root>
  <Split.Pane label="Files" model={() => kept.files} model:open={() => kept.filesOpen} min={160.0} foldable>…</Split.Pane>
  <Split.Fill min={240.0}>…</Split.Fill>
  <Split.Pane label="Outline" defaultSize={200.0}>…</Split.Pane>
</Split.Root>
```

**`<Split.Root>`**

| | Takes | |
|---|---|---|
| `direction` | `"row" \| "column"` | "row", beside each other, when not said; "column": above each other. |
| `style` | `Style` |  |

**`<Split.Pane>`**

| | Takes | |
|---|---|---|
| `model` | `() => f64` | It shows this and changes it: a signal, or a function that reads one field. |
| `model:open` | `() => bool` | It shows this and changes it: a signal, or a function that reads one field. |
| **`label`** | `string` | What it is, for a reader: its border is named by that. |
| `defaultSize` | `f64` | At first, without a `model`, and when its border is pressed twice. 200 points when not said, or a quarter. |
| `share` | `bool` | Its size counts in shares of all the room, 0 to 1, and grows with that. `min` and `max` are points all the same. |
| `min` | `f64` | In points. 80 when not said. |
| `max` | `f64` |  |
| `foldable` | `bool` | Made smaller than half its `min` it folds to nothing, or to `foldedSize`, and Enter folds it too. |
| `foldedSize` | `f64` | What is left of it then, in points: a strip of icons. |
| `defaultOpen` | `bool` | Without a `model:open`: true when not said. |
| `onOpenChange` | `(open: bool) => void` |  |
| `onValueChange` | `(size: f64) => void` | With each move, in what the size counts in. |
| `onValueCommit` | `(size: f64) => void` | Once when the border is let go, and after each key. |
| `style` | `Style` |  |

**`<Split.Fill>`**

| | Takes | |
|---|---|---|
| `min` | `f64` | In points: it gives way to the others down to that. 0 when not said. |
| `style` | `Style` |  |

## Switch

On or off, at once: what waits for a button to be saved is a `Checkbox`.

```tsx
<Switch model={() => state.wifi} onCheckedChange={(on) => connect(on)}>Wi-Fi</Switch>
```

| | Takes | |
|---|---|---|
| `model` | `() => bool` | It shows this and changes it: a signal, or a function that reads one field. |
| `defaultChecked` | `bool` | At first, without a `model`. |
| `onCheckedChange` | `(checked: bool) => void` |  |
| `disabled` | `bool` |  |
| `readOnly` | `bool` | It has the focus and is read out, but doesn't change. |
| `label` | `string` | Its name, when no text beside it says. |
| `color` | `Hue` | "primary" when not said. |
| `size` | `Size` | "md" when not said. |
| `style` | `Style` |  |

## Table

A title that is `sortable` sorts by a press, or by Space and Enter: Tab comes by the titles once, and Left, Right, Home and End go from one to another. In a table that is `resizable` they go to every title, and with Alt, Left and Right make its column narrower and wider. Up, Down, Page Up, Page Down, Home and End go from row to row, Left and Right a column on. Space chooses, with "many" one more or one less; with Shift the keys choose all from where one began. Control and A (Command on a Mac) chooses all, Escape none. Enter is `onRowPress`, or as Space. A press chooses the row alone, with Control or Shift as the keys.

```tsx
<Table
  label="Orders"
  items={orders}
  itemKey={(o) => o.id}
  columns={[
    { key: "name", title: "Name", width: 200.0, text: (o) => o.name },
    { key: "sum", title: "Sum", width: 90.0, align: "end", text: (o) => o.sum.toFixed(2) },
  ]}
  fixedColumns={1}
  selection="many"
  model={() => state.chosen}
  style={{ grow: 1.0 }}
/>
```

| | Takes | |
|---|---|---|
| `fixedColumns` | `i64` | So many columns stay at the left edge. |
| `selection` | `TableSelection` | "none" when not said. |
| `color` | `Hue` |  |
| `size` | `Size` |  |
| `empty` | `string` | Stands there while there are no rows. |
| `loading` | `bool` | They are on their way: without any yet a sign of that stands in their place. |
| `loadingLabel` | `string` | What that sign is called, for a reader: "Loading" when not said. |
| `sortCycle` | `"two" \| "three"` | From "descending" a title goes to "ascending" again ("two", when not said), or first to none ("three"). |
| `titlesLabel` | `string` | What the row of titles is called, for a reader: "Titles" when not said. |
| `label` | `string` | The table's name, for a reader. |
| `style` | `Style` | It needs a size: its own, or by `grow` or what it is in. |
| `model` | `() => TableChosen` | What is chosen, at first `{ all: false, keys: [] }`. With "one" it is one key at most, and never `all`. |
| **`items`** | `T[]` |  |
| **`itemKey`** | `(item: T) => string` | What tells a row from the others: the `model` holds these. |
| **`columns`** | `TableColumn<T>[]` |  |
| `onRowPress` | `(item: T) => void` | A press on a row, and Enter. The press chooses the row as well, where rows can be chosen; with Control or Shift it only chooses. To open a row while several are chosen, Enter does, or a button in a cell: a press on that is its own. |
| `onValueChange` | `(chosen: TableChosen) => void` |  |
| `model:sort` | `() => TableSort \| null` | In which order the rows are asked for; null: as they are. The table never sorts: the app gives it `items` in that order, from a `computed` of what it has and the order, so that it sorts once and not in each render: That holds the window up while it runs: a million rows take about 0.3 seconds by a number and 0.8 by a text (release, on a Linux server), ten thousand a few milliseconds. |
| `onSortChange` | `(sort: TableSort \| null) => void` |  |
| `resizable` | `bool` | The columns can be made wider and narrower: at the edge of a title, which goes with the pointer (Escape puts it back), and by Alt with Left and Right on the title that is meant. Two presses on the edge: as wide as the title and the cells that are there need. (In a table that is scrolled to its right end, the columns before it move as well: there is less to scroll.) |
| `model:widths` | `() => TableWidth[]` | The widths that were changed, and only those: a list to keep, by `persist` say. A column that has its `width` again isn't in it; those of columns that are gone stay. |
| `onWidthsChange` | `(widths: TableWidth[]) => void` |  |

## Textarea

Any number of lines, as high as its text:

```tsx
<Textarea label="About you" model={() => state.about} maxRows={8} />
```

| | Takes | |
|---|---|---|
| `disabled` | `bool` |  |
| `readOnly` | `bool` | What is in it can be read and copied, not changed. |
| `invalid` | `bool` | What is in it isn't right. |
| `required` | `bool` |  |
| `autoFocus` | `bool` | Takes the focus when it appears. |
| `label` | `string` | Its name, when no `Field.Label` says. |
| `placeholder` | `string` | Shown while it is empty. |
| `onFocus` | `(e: UiEvent) => unknown` |  |
| `onBlur` | `(e: UiEvent) => unknown` |  |
| `onKey` | `(e: UiEvent) => unknown` | Before the text gets the key: `e.stop()` keeps it from that. |
| `color` | `Hue` | Of its edge while it has the focus; "primary" when not said. |
| `size` | `Size` | "md" when not said. |
| `style` | `Style` |  |
| `model` | `() => string` | It shows this and changes it: a signal, or a function that reads one field. |
| `defaultValue` | `string` | At first, without a `model`. |
| `onValueChange` | `(value: string) => void` |  |
| `maxLength` | `i64` | So many letters may be typed. |
| `rows` | `i64` | Always as high as so many lines, and what is more scrolls. |
| `minRows` | `i64` | It grows with its text: at first as high as so many lines, 3 when nothing is said, |
| `maxRows` | `i64` | and up to so many: then it scrolls. Without an end when not said. |
| `ref` | `Ref<TextHandle>` | What the app can ask it for later. |

## Toast

Short messages in a corner of the window, over everything. The viewport stands once, near the app's root and in the `ThemeProvider`; what makes them asks for the toaster in its setup: One goes after five seconds, or its own `duration`; the time stands still while the pointer or the focus is on one.

```tsx
<Toast.Viewport placement="bottom-end" />

const toast = useToaster();
toast.create({ title: "Saved", color: "success" });
toast.create({ title: "Deleted", action: { label: "Undo", onPress: () => undo() } });
toast.promise(send(file), { loading: "Sending", success: () => "Sent", error: (e) => e.message });
```

| | Takes | |
|---|---|---|
| `toaster` | `Toaster` | That of `useToaster` when not said. |
| `placement` | `ToastPlacement` | "bottom-end" when not said. |
| `offset` | `f64` | From the window's edges, in points: 16 when not said. |
| `hotkey` | `string \| null` | The key that goes to the newest, and from one to the next older: "f8" when not said, null for none. |
| `label` | `string` | What all of them are for a reader: "Notifications" when not said. |
| `closeLabel` | `string` | What the cross does, for a reader: "Close" when not said. |

## Tabs

One page of several, chosen in a row of names. Tab comes by the names once; the arrows go on from there.

```tsx
<Tabs.Root model={() => state.page}>
  <Tabs.List label="Settings">
    <Tabs.Tab value="general">General</Tabs.Tab>
    <Tabs.Tab value="sound">Sound</Tabs.Tab>
  </Tabs.List>
  <Tabs.Panel value="general">…</Tabs.Panel>
  <Tabs.Panel value="sound">…</Tabs.Panel>
</Tabs.Root>
```

**`<Tabs.Root>`**

| | Takes | |
|---|---|---|
| `model` | `() => string` | It shows this and changes it: a signal, or a function that reads one field. |
| `defaultValue` | `string` | At first, without a `model`. |
| `onValueChange` | `(value: string) => void` |  |
| `orientation` | `Orientation` | The names beside each other ("horizontal") when not said. |
| `activationMode` | `"automatic" \| "manual"` | "automatic" when not said: an arrow chooses at once. "manual": Enter or Space do, for pages that take a while. |
| `loop` | `bool` | The arrows go from the last to the first; true when not said. |
| `lazyMount` | `bool` | A page is made when it is first chosen, not with the others. |
| `unmountOnExit` | `bool` | A page ends when another is chosen: what was typed or scrolled in it is gone. |
| `color` | `Hue` | "primary" when not said. |
| `size` | `Size` | "md" when not said. |
| `style` | `Style` |  |

**`<Tabs.List>`**

| | Takes | |
|---|---|---|
| `label` | `string` |  |
| `style` | `Style` |  |

**`<Tabs.Tab>`**

| | Takes | |
|---|---|---|
| **`value`** | `string` |  |
| `disabled` | `bool` |  |
| `label` | `string` |  |
| `style` | `Style` |  |

**`<Tabs.Panel>`**

| | Takes | |
|---|---|---|
| **`value`** | `string` |  |
| `style` | `Style` |  |

## MultiToggleGroup

The same with any number pressed at once: its `model` is a `string[]`, in the order in which they were pressed.

**`<MultiToggleGroup.Root>`**

| | Takes | |
|---|---|---|
| `model` | `() => string[]` | It shows this and changes it: a signal, or a function that reads one field. |
| `orientation` | `Orientation` | Beside each other ("horizontal") when not said. Its arrows go from one to the next. |
| `loop` | `bool` | The arrows go from the last to the first; true when not said. |
| `disabled` | `bool` |  |
| `readOnly` | `bool` | They take the focus, and nothing changes them. |
| `invalid` | `bool` |  |
| `required` | `bool` |  |
| `label` | `string` | What they are about, when no text beside them says. |
| `color` | `Hue` | "primary" when not said. |
| `size` | `Size` | "md" when not said. |
| `style` | `Style` |  |
| `defaultValue` | `string[]` | Which are on at first, without a `model`. |
| `onValueChange` | `(value: string[]) => void` |  |

**`<MultiToggleGroup.Item>`**

| | Takes | |
|---|---|---|
| **`value`** | `string` |  |
| `disabled` | `bool` |  |
| `label` | `string` | Its name, when what is in it doesn't say. |
| `style` | `Style` |  |

## ToggleGroup

Buttons of which one stays pressed, or none. Tab comes by them once; the arrows go from one to the next and change nothing.

```tsx
<ToggleGroup.Root model={() => state.align} label="Alignment">
  <ToggleGroup.Item value="left">Left</ToggleGroup.Item>
  <ToggleGroup.Item value="right">Right</ToggleGroup.Item>
</ToggleGroup.Root>
```

**`<ToggleGroup.Root>`**

| | Takes | |
|---|---|---|
| `model` | `() => string` | It shows this and changes it: a signal, or a function that reads one field. |
| `defaultValue` | `string` | At first, without a `model`. |
| `onValueChange` | `(value: string) => void` |  |
| `orientation` | `Orientation` | Beside each other ("horizontal") when not said. Its arrows go from one to the next. |
| `loop` | `bool` | The arrows go from the last to the first; true when not said. |
| `disabled` | `bool` |  |
| `readOnly` | `bool` | They take the focus, and nothing changes them. |
| `invalid` | `bool` |  |
| `required` | `bool` |  |
| `label` | `string` | What they are about, when no text beside them says. |
| `color` | `Hue` | "primary" when not said. |
| `size` | `Size` | "md" when not said. |
| `style` | `Style` |  |
| `deselectable` | `bool` | False: a press on the one that is on leaves it on. |

**`<ToggleGroup.Item>`**

| | Takes | |
|---|---|---|
| **`value`** | `string` |  |
| `disabled` | `bool` |  |
| `label` | `string` | Its name, when what is in it doesn't say. |
| `style` | `Style` |  |

## TreeView

Right opens a branch, and in an open one goes to the first in it; Left closes it, and from any other node goes to the branch it is in. `*` opens all branches beside the one that is meant. Letters find a node. The other keys go and choose as in a `Table`: Control and A chooses all there are, closed branches too; Shift with an end only what is open. A press anywhere on a branch opens and closes it, Enter too, where the app writes the keys of `model:expanded` in `onItemPress`. The sign alone does it by itself, and doesn't call `onItemPress`.

```tsx
<TreeView
  label="Files"
  items={files}
  itemKey={(f) => f.path}
  itemLabel={(f) => f.name}
  itemChildren={(f) => f.files}
  selection="one"
  model={() => state.chosen}
  model:expanded={() => state.open}
  style={{ grow: 1.0 }}
/>
```

| | Takes | |
|---|---|---|
| `fixedColumns` | `i64` | So many columns stay at the left edge. |
| `selection` | `TableSelection` | "none" when not said. |
| `color` | `Hue` |  |
| `size` | `Size` |  |
| `empty` | `string` | Stands there while there are no rows. |
| `loading` | `bool` | They are on their way: without any yet a sign of that stands in their place. |
| `loadingLabel` | `string` | What that sign is called, for a reader: "Loading" when not said. |
| `sortCycle` | `"two" \| "three"` | From "descending" a title goes to "ascending" again ("two", when not said), or first to none ("three"). |
| `titlesLabel` | `string` | What the row of titles is called, for a reader: "Titles" when not said. |
| `label` | `string` | The table's name, for a reader. |
| `style` | `Style` | It needs a size: its own, or by `grow` or what it is in. |
| **`items`** | `T[]` | The outermost. |
| **`itemKey`** | `(item: T) => string` | What tells a node from all others, wherever it is. |
| **`itemLabel`** | `(item: T) => string` | What is shown, and found by typing. |
| **`itemChildren`** | `(item: T) => T[] \| null` | What is in a node: null when it is no branch. Asked of every node whose branch is open, also when it is closed itself, to know what is a branch, and again whenever something opens or closes: so give a list that is there, and read no folder here. |
| `model` | `() => TableChosen` | What is chosen, at first `{ all: false, keys: [] }`. `all` means every node there is, also in branches that are closed. A node that is folded away stays chosen. |
| `onValueChange` | `(chosen: TableChosen) => void` |  |
| `model:expanded` | `() => string[]` | The keys of the branches that are open. One that is in a closed one is open again with that. |
| `defaultExpanded` | `string[]` | At first, without that model. |
| `onExpandedChange` | `(keys: string[]) => void` |  |
| `onItemPress` | `(item: T) => void` | A press on a node, and Enter. The press chooses it as well, where nodes can be chosen. |
| `slots` | `{ item?: (item: T) => Element }` | `item`: a node drawn by the app. A reader calls it by the texts in that, so there has to be one. |
