# E9: looks that adapt to where an app runs (a plan)

**Folder:** `packages/kit` (the provider and the kit's own defaults), a few lines of `packages/native` (what the window knows) and one word of
`velvet/platform`. **Status:** steps 1 to 3 are built, and `contrast`; the iPhone's line of step 3 goes with its folder. **First user:** the rows of menus, lists and calendars, which are too low for a finger
(E24, measured: 28 to 34 points, where the systems ask for 44 to 48).

**Goal:** an app says in one place how its theme and its looks differ by where it runs, and no component ever asks. **Done when:** the kit's own
rows are higher under a finger by this way alone, an app can take that back or go further in one line, and a package can bring a whole look as a
value.

## What it depends on

Three things, in this order of worth, and what the person asks of every app (`contrast`). Most of what is called "platform" is the first two.

| Key | When it holds | Changes while the app runs |
|---|---|---|
| `touch` | the pointer that pressed last was a finger | yes: an iPad with a mouse, a laptop with a touch screen |
| `narrow` | the window, without what is covered, is less than 600 points wide, or so many more as the person wants text larger (twice at most) | yes: the window is resized, the phone turned, the system's text size changed |
| `contrast` | the person wants more contrast, by the system's settings (`useWindow().moreContrast`) | yes: the setting is changed |
| `ios`, `android`, `mac`, `windows`, `linux`, `web` | the system the app was built for | no |

`touch` follows presses, not moves: a mouse that is only pushed aside doesn't turn a tablet's look over. 600 is where the gallery already goes from
two columns to one; an app may give another number (`narrowBelow`).

## The shape

```tsx
import { ADAPT, Adapt, ThemeProvider } from "velvet/kit";

const MINE: Adapt = {
  ...ADAPT, // the kit's own: higher rows under a finger
  touch: { looks: { ...ADAPT.touch?.looks, button: (base) => ({ ...base, minHeight: 44.0 }) } },
  narrow: { theme: { space: 6.0 } },
  ios: { theme: { radius: 12.0 }, looks: IOS_LOOKS },
};

<ThemeProvider theme={LIGHT} looks={LOOKS} adapt={MINE}>…</ThemeProvider>
```

- `Adapt` is an object type with exactly these keys, each a `{ theme?: Partial<Theme>; looks?: Looks }`, where `theme` may also be a function of the theme
  that holds without it, for what is worked out from an app's own colours: a misspelt key or part is an error of
  the compiler, as a misspelt look is today.
- **Which wins, in one sentence:** all that hold are laid over each other in the order system, `narrow`, `touch`, `contrast`: what the person asked
  for has the last word, and before that what the hand feels. A theme's values replace; a look is a `Remake` and gets what the one before it made, so nothing is lost when two fit.
- **The kit's own defaults go the same way.** `ADAPT` is an exported constant and what `adapt` is when it isn't given. Its first content: under
  `touch` a menu's item, an option, a tree's row and a table's row are at least 44 points high, a calendar's day 44 square. `adapt={{}}` takes
  all of it back.
- **A package brings a whole look as a value:** `export const CUPERTINO: Adapt`, or a theme and looks with it. Nothing registers itself.
- **Not in every `Style`, in this step.** A style has `hover`, `pressed`, `focus` and `disabled` today; `touch` and `narrow` could stand beside
  them, and the same machinery would carry them. But then each element is looked at when the window changes, where here one skin is made. So:
  the provider first, and the states of a style as a later step if apps miss them (settled, below).

## More contrast

Who has the system's setting for it gets the kit in stronger colours, in every app and without a word in it. They are worked out from the app's own theme
(`packages/kit/src/contrast.velt`):

- Text is read at 7:1, WCAG's highest level: on a ground, on a hint of its colour and on a fill. (As always, 4.5:1 is what `checkTheme` asks for.)
- Cards and lists have lines as plain as the edge of a control was; that edge, and quiet text, go half way to the text. Not further: a placeholder in the
  text's colour looks like something that was typed.
- The ring around what has the keyboard's focus is a point wider.
- In the light a fill gets darker. In the dark it turns light, with dark letters: dark enough for white ones it would be lost on the ground. What reads
  already stays. A mistake stays red: in the dark, letters on a hint of their own colour are at 5.5:1, as with more they would be white.

`adapt={{}}` takes it back, `{ ...ADAPT, contrast: … }` says something else. Less transparency is a wish of its own and changes nothing here: that glass is
plain then is velvet/native's (E7), and `adapt` has no word in it.

| Who | What they do | We |
|---|---|---|
| [CSS](https://developer.mozilla.org/en-US/docs/Web/CSS/@media/prefers-contrast) | `prefers-contrast: more`, and each page writes what it makes of it | the same wish, with an answer of the kit's own |
| [Apple](https://developer.apple.com/design/human-interface-guidelines/accessibility) | the system's colours each have a stronger one, and an app is to bring such for its own | take: every colour has one. Otherwise: nobody has to bring it |
| [Material](https://m3.material.io/styles/color/system/how-the-system-works) | a scheme is worked out from a colour, for a wanted contrast | take: worked out, not chosen by hand |
| [Windows](https://learn.microsoft.com/windows/apps/design/accessibility/high-contrast-themes) | contrast themes: a few colours that the person picked, for everything | **not built:** we hear the wish, and not the colours. A piece of its own, later |

![Buttons as they are, and for who wants more contrast; light above and dark below](../images/contrast/button.png)
![Ticks and switches, the same way](../images/contrast/checkbox.png)
![A form](../images/contrast/field.png)
![Alerts](../images/contrast/alert.png)

The pictures are made by `apps/gallery/tools/contrast.velt`.

## Who knows where it runs

Our rule stays: Velt code never asks which system it is on. `velvet/platform` has one word, the system's name, in its shared header for all
systems at once (`vui_built_for`, `systemName()`), and each system's folder answers it with one line. The window has it beside `touch` and
`narrow` (`win.systemBuiltFor`), and the provider is the only reader of it. An app's own
components may read `touch` and `narrow` from `useWindow()`, as they read the width today; the system's name is not given to them.

For tests it is told: `new PhoneStage("tall", app)` says `touch` and, by its width, `narrow`; a stage can be given a system's name, so a look
for iOS has its picture on Linux: `new AppWindow(null, { system: "ios" })` for a stage, `systemNameForTest("ios")` for all of a test. A phone that
is played has one of its own: "small" is an Android, "tall" an iPhone, "tablet" an iPad, and `VELVET_PHONE=tall:android` shows the tall one
with Android's looks.

## Cost

- A skin is made once for each combination that occurs, on its first use. The last two are kept, so a laptop with a touch screen that goes to and
  fro between finger and mouse makes nothing anew. Nothing is drawn twice: the change is one new render of what is in the provider, as a change
  of theme is today.
- With nothing that holds (a desktop with a mouse and a wide window) the skin is the one of today: no picture of the desktop changes, and no row
  of `packages/heapcount` or of native's costs gets dearer. Both are checked before it is merged.
- One signal more in the window, read by the provider alone.

## A page for a browser

There CSS does this, and we build nothing. The same names read so: `touch` is `@media (pointer: coarse)`, `narrow` is
`@media (max-width: 600px)`, and a system is a class on the root that the server or the page's first script sets. A look for a page would be
written out as rules under those, once, which is the web target's own work when it takes the kit.

## How others do it

From their documentation, not their source.

| Who | What they do | We |
|---|---|---|
| [Flutter](https://docs.flutter.dev/ui/adaptive-responsive) | `ThemeData.platform` says the system and can be set for a test; `Switch.adaptive` and a few others change their whole kind by it; [`VisualDensity`](https://api.flutter.dev/flutter/material/VisualDensity-class.html) makes everything tighter for a mouse | take: one value in the theme that a test can set, and density as a matter of the pointer. Not: components that ask by themselves |
| [.NET MAUI](https://learn.microsoft.com/dotnet/maui/xaml/markup-extensions/consume) | `OnPlatform` and `OnIdiom` (phone, tablet, desktop) at any single value | otherwise: said once at the provider, not at each value. Their idiom is our `narrow` and `touch` |
| [React Native](https://reactnative.dev/docs/platform-specific-code) | `Platform.select({ ios: …, android: …, default: … })` anywhere in the code, and files by ending | take the shape of the keys; not the asking anywhere |
| [SwiftUI](https://developer.apple.com/documentation/swiftui/environmentvalues) | the environment carries `horizontalSizeClass` (compact, regular) and `controlSize` down the tree; a view reads them | take: two classes of room and not a list of widths, carried by the provider |
| [Material](https://m2.material.io/design/layout/applying-density.html) | density: the same component in several heights; never denser where a finger is used | take: the rule is the kit's default under `touch` |
| [CSS](https://developer.mozilla.org/en-US/docs/Web/CSS/@media/pointer) | `pointer: coarse` and widths in media queries, laid over the base rules in their order | take the names' meaning, so that a page and a window say the same |

Touch sizes: [Apple asks for 44 by 44 points](https://developer.apple.com/design/human-interface-guidelines/accessibility),
[Android for 48 by 48](https://support.google.com/accessibility/android/answer/7101858), and
[WCAG 2.2 for 24 at least, 44 at best](https://www.w3.org/WAI/WCAG22/Understanding/target-size-minimum.html).

## Steps

| Step | What | Shows |
|---|---|---|
| 1 | The window's value (`touch`, `narrow`), told by `PhoneStage`; `adapt` at the provider; the skin for each combination | a test: the same page, a press by a finger, and the skin is another; by a mouse, the old one again and nothing made anew |
| 2 | The kit's `ADAPT`: rows of menus, options, trees and tables, and days, under `touch` | the gallery on a phone, measured again by `apps/gallery/tools/fingers.velt`; the desktop's pictures unchanged |
| 3 | The system's name in `velvet/platform`'s header, and its keys | a look for iOS photographed on Linux |
| 4 | If it is missed: `touch` and `narrow` as states of a `Style` | |

The larger reach of a finger around what is drawn (E24) is apart from this and doesn't wait for it: it changes no look.

## Settled (1 January 2027)

1. When two fit they are laid over each other in the order system, `narrow`, `touch`, `contrast`, and the last wins.
2. `adapt` is said at the provider only. `touch` and `narrow` as states of a `Style` are step 4, and built only if they are missed.
3. An app's own component may read `touch` and `narrow`, never the system's name.
