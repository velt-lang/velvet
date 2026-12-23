# E9: component kit

**Folder:** `packages/kit` (velvet-kit), `apps/gallery`. **Goal:** what an app's author sees first: components that look
finished, are pleasant to write, and can be made one's own. **Done when:** every component below works by keyboard
alone, has its gallery page and its pictures in light and dark, and an app can change its look without copying it.

```tsx
import { Button, Checkbox, Switch, ThemeProvider } from "velvet-kit";

<Button color="error" variant="soft" size="sm" onPress={remove}>Delete</Button>
<Button loading={saving.value} onPress={save}>Save</Button>
<Checkbox model={() => state.agreed}>Accept the terms</Checkbox>
<Switch model={() => state.wifi} onCheckedChange={(on) => connect(on)}>Wi-Fi</Switch>
```

The names are those of SignalX's `zero`, which splits things as we do: behaviour in one library, looks in another on top.

## Rules

- **Behaviour without looks is core's**, as the layers are. The kit gives it looks, and nothing else.
- **Theme roles only.** No colour, size of text or length of its own in a component; what isn't a role is worked out
  from one, in one place (`skin.velt`).
- **By keyboard alone.** Each has a role and a name for assistive technology, a focus ring that only the keyboard shows,
  and looks for disabled and for less motion. Text has a contrast of 4.5 to what is behind it, the edge or mark of a
  control 3: a test works that out for both themes.
- **A change of theme is seen at once**, in everything, also halfway through a motion.
- **Nothing changes, nothing is spent.** The style of a kind of button is one object, shared by all of them. No timers;
  hover and press are states of a style where they can be, and render one small component where they can't.
- **An app changes a look in three steps, each only if the one before isn't enough:** a theme of its own
  (`{ ...LIGHT, primary, radius: 2.0 }`), then `looks` on `ThemeProvider` for all of a kind, then `style` on one. For
  something else altogether it takes core's behaviour and draws it itself.

## Names, and where we differ from `zero`

| `zero` | Here | Why |
|---|---|---|
| `color`, `variant` (`solid`, `outline`, `soft`, `ghost`), `size` (`xs` … `xl`), `loading`, `disabled` | the same | |
| `model`, `defaultChecked`, `onCheckedChange`; `defaultValue`, `onValueChange`, `onValueCommit` | the same | |
| `<Button.Root>`, `<Checkbox.Root>`, `<Slider.Root>` with its track and thumb, `<Progress.Root>` | `<Button>`, `<Slider>`, `<Progress>`; `RadioGroup.Root` and `.Item`, `Tabs.Root`, `.List`, `.Tab`, `.Panel`, `Card.Root` … where there are parts to place | One part needs no name |
| `<Slider>` with several values | one value | Until somebody needs a range |
| `Tabs.Indicator` | each `Tabs.Tab` brings it | It goes from tab to tab by itself |
| `Dialog.Title`, `Dialog.Description` | `Card.Title`, `Card.Description`, `Card.Footer` in it | They look the same |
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

## Steps

| Step | What | Test |
|---|---|---|
| 1a | Theme, `ThemeProvider`, `looks`; `Button`, `Checkbox`, `Switch`; the gallery with their pages | The rules above, each by a test |
| 1b | `RadioGroup`, `Slider`, `Progress`, `Spinner`, `Tabs`, `Divider`, `Badge`, `Card` | Arrows, Home, End, PageUp; dragging; one Tab stop a group |
| 1c | The looks of `Menu`, `Dialog`, `Popover`, `Tooltip`; in core typing to find an item, and a safe way to a menu in a menu | Core's own tests of layers stay as they are |
| 2 | `Select`, `Combobox`, `TextField`, `TextArea`, `Table` and `Tree` on `List`, `Toast`, split panes, date and number fields | Needs text input |

`apps/gallery` has a page a group, light and dark, all sizes and states; `scripts/dev.sh` isn't needed to see it:
`velt run` in its folder.

## Budget (release, quiet Mac)

| | Goal |
|---|---|
| A page of 1,000 buttons, from nothing to its first frame's scene | 30 ms |
| The pointer moves from one button to another | 0.1 ms, no render |
| A checkbox is pressed, with 1,000 on the page | 0.2 ms |
| The theme changes, 1,000 buttons | 15 ms |
| Nothing happens | no frame |

## Wanted from others

- **Core, for E10:** what a control says of itself beside its role and name: checked (or mixed), expanded, selected,
  busy, its value and between what. Until then the kit keeps these in one place, to hand over.
- **Core, motion:** something that goes round without an end (a spinner). Until then: a very long curve.
- **Platform:** `dark` and the user's own colour (`vui_dark`, `vui_accent`) up to the app, for `theme={null}`.
- **E16:** icons from SVG paths. Until then marks are drawn with borders and turned.
