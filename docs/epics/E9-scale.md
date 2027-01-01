# E9: scaling: the person's text size, zoom, and fit for games (a plan)

**Folder:** `packages/native` (where a style's numbers become layout's, and `Scale`), one word of `velvet/platform`, and the kit's controls
where they name a fixed height. **Status:** steps 1 to 5 are built and run on Linux, and of 7 a page that draws by itself; 6 is its systems'. **Beside:** [looks that adapt](E9-adapt.md), which reads the room that is
left after all of this.

**Goal:** three things that are kept apart, and none of them stretches an ordinary app by the size of its screen: a larger screen shows more,
not bigger.

1. **The person's text size.** Every app follows the size of text set in the phone or computer, by itself and while it runs.
2. **Zoom.** One number makes an app, or a part of it, larger or smaller, as Ctrl + does in a browser: `<Scale zoom={1.25}>`.
3. **Fit**, for games. `<Scale fit={{ width: 1280, height: 720 }}>` draws a menu or a game's display for one size, on any screen.

**Done when:** the gallery at text size 1, 1.3 and 2 has its pictures and cuts no text; a zoomed part is pressed, scrolled, typed in and read
by a screen reader at the right places; a menu drawn for 1280 by 720 fits a phone held either way; and an app that uses none of it costs what
it costs today.

## The order

| | What | Who sets it | What it changes |
|---|---|---|---|
| 1 | the screen's scale | the system | pixels for each point; as today, and nothing here touches it |
| 2 | the person's text size | the person, in the system | the size of text, and what stands beside text; a point stays a point |
| 3 | zoom, and fit (a zoom that is worked out) | the app | how much of the window a point of that part takes: everything in it |
| 4 | adapt | the app, once | looks at the room that is left: `narrow` is the window's width divided by the zoom of the whole app |

## 1. The person's text size

### Where the system tells it

One word in `packages/platform/native/vui.h`, for all systems at once, shaped as `vui_dark` is:

```c
// How many times larger than usual the user wants text: 1 as a rule, and 1 where the system has no such setting or doesn't say.
// Each open window is told of a change (VUI_TEXT_SCALE).
double vui_text_scale(void);
VUI_TEXT_SCALE = …,  // x: as `vui_text_scale` now
// Tests: as if the user had set it so; 0: as it really is.
void vui_test_text_scale(double times);
```

It is one number, the factor at the size of running text; the curve
below is ours and the same on every system, as we draw the text ourselves.

| System | Read | Told of a change | Range |
|---|---|---|---|
| iOS | `preferredContentSizeCategory`, as a number: `UIFontMetrics` of the body style, `scaledValue(for: 17) / 17` | `UIContentSizeCategory.didChangeNotification` | about 0.8 to 3.1 |
| Android | `Configuration.fontScale` | `onConfigurationChanged` (the activity keeps `fontScale` for itself) | 0.85 to 2 |
| Windows | `UISettings.TextScaleFactor` | `TextScaleFactorChanged` | 1 to 2.25 |
| Linux | the settings portal, `org.gnome.desktop.interface` `text-scaling-factor` (where `portal.c` reads the colours today) | its `SettingChanged` | 0.5 to 3; without a portal: 1 |
| macOS | 1. Apple's pages name no text size for all apps that another app may read: the one in Accessibility is for Apple's own apps | none | 1 |
| A page | the browser's own text size: see below | the same, while it is open | 0.5 to 3.5, where we hold it |

Android's pages say `fontScale` is for information only since 14, because their own views no longer use one factor. We take it as the person's
wish and apply our own curve, which does the same thing theirs does.

### The curve

A function from size to size, not one factor, as Android (since 14), Windows and Apple have it: running text grows in full, large text grows
less, and the order of sizes is kept.

```
sized(s, f) = s × (1 + (f − 1) × w(s))      w(s) = 1 up to 20 points, falling evenly to 0.5 at 60, and 0.5 from there
```

At 2: 14 becomes 28, 20 becomes 40, 28 becomes 53.2, 40 becomes 70, 60 becomes 90. Below 1 it is the same function. The factor is held
between 0.5 and 3.5; the order of sizes is kept for every factor below 5 (a fall to 0.5 at 40 already would turn it over at 3, below the iPhone's
3.1), and a test says so for every size at 3.1 and 3.5. WCAG 1.4.4 asks that text can be
made twice as large without loss; it is met for all text up to 20 points, and what is larger is large text already. A line height is a
multiple of its text's size here, so it follows by itself.

### What grows, and how a `Style` says it

Nothing is said at an element. It goes by the field, in the one place where a style's numbers become layout's:

| Grows as its text (`sized`) | Grows beside it: as running text does, by the factor itself, and never below what is written | Never |
|---|---|---|
| `fontSize`, `letterSpacing` | `minHeight`, the kit's controls and symbols, through the theme's `unit` | `padding…`, `gap`, `margin…`, `minWidth`, `width`, `height`, `maxWidth`, lines and borders, radii, shadows, pictures, offsets, everything in a canvas or a 3D view |

Room doesn't grow: at 2, and at the iPhone's 3.1, it would eat the width of a phone that the words need. A row is higher all the same, by
its text and its `minHeight`, and a column that was written as 320 wide stays 320 and shows fewer words to a
line. A `height` written as a number doesn't grow, in an app's own rows: those say `minHeight`.

**The kit's own controls grow as wholes, through the theme.** They take every height and every symbol's side from the theme's `unit`
already. The provider gives its skin a theme whose `unit` is the factor times as large (1 at least, 2 at most), and what has a height of its
own holds its text at the same 2 (`textSizeMost`), so a text never outgrows its control. Why not `minHeight` in each control, as this plan
said first: at 2 an icon's button and a round badge were no squares and circles any more, check boxes and switches stayed small, and one
picture of the desktop changed at the usual size. This way squares stay squares, none of the kit's files changes, and at the usual size the
theme is the very object that was given. The widths of whole panels (a dialog, a menu, a toast, a tooltip) are as written. It comes after
`adapt`: the unit from looks and touch first, then times the factor. Text that stands free follows the person's setting in full.

### The highest size

- At a text or any element, in its `Style`: `textSizeMost: 1.5`. It is inherited, and the lowest wins.
- At a part of an app the same word: in the style of a `<view>` around it for elements of one's own, and at the kit's provider,
  `<ThemeProvider textSizeMost={1.5}>`, for its controls too, as a style holds their text and not their height. Nothing of it is on `Scale`.
- The whole can't be switched off in passing: there is no word for "off", only `textSizeMost: 1.0` written around the app, where a reader of the
  code, devtools and the accessibility check of E10 all see it. The kit uses it for nothing by default.

### A page for a browser

**A page of elements:** the browser does it, and we build nothing that reads a factor. No such page takes the kit yet; when one does, the kit's sizes are written as `rem`, a sixteenth each: 14 points is
`0.875rem`, and so are the fields of the middle column above; those of the right column stay `px`. Then the browser's own text size and
its zoom both work, as WCAG asks.

**A page that draws by itself** (`packages/platform/src/web/platform.mjs`) answers `vui_text_scale` with the text size that the person chose in
the browser, divided by 16, and tells each change while it is open. It is read off a hidden element with `font: medium serif`, and not off the
root: a page's own sheet often sets that (`html { font-size: 62.5% }`), and would make all text small. The browser's zoom is another thing, the
window's scale, and works as ever.

![The gallery's first page in a browser whose text size is twice the usual: texts and buttons are twice as large, the room between them is as it was](../images/scale/page-200.png)

| Browser | What the element gives |
|---|---|
| Chrome, Edge, Firefox on a computer | the browser's own text size. Seen in Chromium on Linux |
| Chrome on Android | the system's, by [`env(preferred-text-scale)`](https://drafts.csswg.org/css-env-1/explainers/env-preferred-text-scale.html), where the browser knows it; 1 elsewhere. Not seen yet. A page with `<meta name="text-scale">` would count it twice: ours doesn't write that |
| Safari on an iPhone or iPad | always 1: there "medium" is [16 whatever the person chose](https://bugs.webkit.org/show_bug.cgi?id=260880). It needs a second element with `font: -apple-system-body`, which follows them and is 17 as a rule, used only where one points with a finger first, as on a Mac it is [13](https://bugs.webkit.org/show_bug.cgi?id=230348). Written once an iPad can show it |

## 2. Zoom

`<Scale zoom={1.25}>…</Scale>` around an app, `<ScalePart zoom={1.25}>…</ScalePart>` around a part: inside it a point means 1.25 of the points
around it. It is **not** a picture made larger, and it is not a
number at every element either: a stage already takes a width, a height and a scale, and all in it is right in its own points. So there
are two cases, and two components: with one, an app that only zooms its window would be 1.6 % larger for a part's code. `ScalePart` is imported
from `velvet/native/scale-part`, so that only who writes one pays for it.

- **Around the whole app it costs nothing.** The window's stage is laid out at the window's width and height divided by the zoom, and
  drawn at the screen's scale times the zoom, as Ctrl + in a browser is a scale of the device. The pointer's place, the caret's place for the
  system's keyboard and candidates, and the accessibility tree's frames are converted once, at the window's edge. `narrow` sees the divided
  width by itself.
- **Around a part it is a stage of its own in that element** (the stage in a stage that `velvet/native` has for such things): laid out in
  its own points and drawn into a picture of the screen's own pixels, so its text is shaped and drawn at its real size. Keys, the wheel,
  fingers, the focus, what is brought into view and a screen reader's frames already go through. It costs a picture of the part's size
  and one more pass when the part changes. What is opened over the page in it has its zoom and stays inside its box; what is provided around
  it (a theme, a router) is handed in.

In both:

- layout, wrapping, scrolling and the caret are right with no work of their own, as the part's points are simply its own;
- a zoom is held between 0.25 and 8, and a number that is none (NaN) throws; nested zooms multiply by themselves; the person's text size is
  applied first and is not undone by a zoom below 1;
- a style's `scale` stays what it is: the painter's, for motion.

Why not a factor at every length of a style, as this plan said first: it would be a number for each element in the two largest files of
`velvet/native`, and painting, hit, scrolling and the heard frames each multiplied or divided: a change of every element in every app for what
a stage does already.

A finger that comes down on a part, in which nothing scrolls its way, scrolls the page around it; a phone's "back" closes what is open in a
part; Tab passes one by that has nothing for it.

**Keys** are something an app turns on, never there by themselves: `zoomKeys(() => kept.zoom, (zoom) => { kept.zoom = zoom; })` gives a handler
for `onKey`, by which Ctrl or Cmd with +, - and 0 change the number in steps of 0.1 from 0.5 to 3. The app keeps it, where it keeps its settings.

## 3. Fit, for games

`<Scale fit={{ width: 1280, height: 720 }}>` is a zoom that is worked out from the room the element gets: the largest at which 1280 by 720 is
wholly seen. Which side counts when the shape differs, in the fewest words:

| Written | Meaning | Unity, Godot |
|---|---|---|
| `fit={{ width: 1280, height: 720 }}` | nothing is cut, no bars: the side with room to spare gets more points, and the layout fills them | expand |
| `… side: "width"` or `"height"` | that side always counts; the other shows more or less | match 0 or 1; keep width, keep height |
| `… bars: true` | exactly this size, in the middle, the rest is the ground behind it, whatever `side` says | keep |

No mode stretches the two sides differently. On a phone the room is what the system doesn't cover (the notch, the home bar), without the
keyboard, which comes and goes: all of the size is seen there, and the game's picture behind it goes to the edges. With bars the app is told that
nothing of it is covered, as its frame keeps off that already. The person's text size still holds inside a fit; a
game that has drawn its menu to the point says `textSizeMost` there, in writing.

## Cost

- An app with text size 1 and no `Scale` does one comparison where a style becomes layout's and no multiplication; no element gets a field,
  nothing is allocated. Native's cost rows and `packages/heapcount` are run before and after each step and must be the same, and no picture of
  the desktop changes (its golden images are the proof).
- A change of the text size or of a zoom lays out the part once, as a change of theme does. Glyphs are kept by size, as today.
- One number more in the stage; a `Scale` is one element.

## How others do it

From their documentation, not their source.

| Who | What they do | We |
|---|---|---|
| [Flutter](https://api.flutter.dev/flutter/painting/TextScaler-class.html) | `TextScaler`: a function from size to size, from the system; [`withClampedTextScaling`](https://api.flutter.dev/flutter/widgets/MediaQuery/withClampedTextScaling.html) bounds it for a part | take both: the curve as a function, the bound at a part |
| [Android](https://developer.android.com/about/versions/14/features#non-linear-font-scaling) | `sp` for text; to 200 % since 14, large text grows less; never `sp` for room, as sizes no longer add up | take the curve's idea; otherwise: room grows too, by the field |
| [Compose](https://developer.android.com/reference/kotlin/androidx/compose/ui/unit/Density) | `Density` (`density` and `fontScale`) is provided down the tree, and a part may be given another | take: zoom is a part's own meaning of a point, at layout, not a picture |
| [Apple](https://developer.apple.com/documentation/uikit/scaling-fonts-automatically) | Dynamic Type: a table of sizes for each text style; [`ScaledMetric`](https://developer.apple.com/documentation/swiftui/scaledmetric) lets a length grow with a text style; [`dynamicTypeSize`](https://developer.apple.com/documentation/swiftui/view/dynamictypesize(_:)) bounds a part | take: lengths beside text grow with that text; otherwise: without a word at each |
| [React Native](https://reactnative.dev/docs/text#maxfontsizemultiplier) | `maxFontSizeMultiplier` at a text; `allowFontScaling={false}` switches off | take the first; not an easy "off" |
| [.NET MAUI](https://learn.microsoft.com/dotnet/maui/user-interface/fonts#automatically-scale-fonts) | `FontAutoScalingEnabled`, true by default, at each control | take the default |
| [Windows](https://learn.microsoft.com/uwp/api/windows.ui.viewmanagement.uisettings.textscalefactor) | `TextScaleFactor`, 1 to 2.25; larger text is scaled less | read it; one curve of ours for all systems |
| [Unity](https://docs.unity3d.com/Packages/com.unity.ugui@2.0/manual/script-CanvasScaler.html) | Canvas Scaler: a reference size, and match width or height, expand or shrink | take the reference size; three words, expand by default, no shrink (it cuts) |
| [Godot](https://docs.godotengine.org/en/stable/tutorials/rendering/multiple_resolutions.html) | a base size with keep, keep width, keep height, expand; a content scale factor on top, for the player | take: fit and zoom are two things that multiply |
| [CSS](https://developer.mozilla.org/en-US/docs/Web/CSS/zoom) | `zoom` changes layout, `transform: scale` doesn't; `rem` follows the person's size | take the split: `Scale` is layout's, a style's `scale` the painter's |
| [WCAG 1.4.4](https://www.w3.org/WAI/WCAG22/Understanding/resize-text.html) | text can be made 200 % without loss of content | the test at 2 |

## Steps

Each a pull request of its own. Linux is run here; what the other systems need is written with each step and named as not run until their
sessions have.

| Step | What | Shows |
|---|---|---|
| 1 | The header's word and its test word on every system (Linux reads the portal; the others answer 1 until their sessions build theirs), the event, the stage's number | a test: the platform tells a change, the window hears it |
| 2 | The curve, and the fields that grow; `textSizeMost`; the kit's `height` to `minHeight` | the gallery at 1, 1.3 and 2 in pictures; at 1 every old picture and cost unchanged; no text cut at 2 |
| 3 | `<Scale zoom>` and `fit` around the whole app: the window's stage at another scale, and what is converted at the window's edge | one page at 1 and at a zoom of 2 in a window twice as large: the same picture; presses, scrolling, caret and heard frames at their places |
| 3b | `<ScalePart>`: a stage of its own | a part at 2 beside one at 1; a menu opened in it |
| 4 | `textSizeMost` at the kit's provider; the keys | a control, its letter and free text in a provider in a provider |
| 5 | `fit` with `side` and `bars`; a phone's covered room | a menu for 1280 by 720 on `PhoneStage` tall and wide, and on a desktop |
| 6 | Windows, iOS, Android: their reading of the setting, by their sessions | each system's own change, seen in a running app |
| 7 | A page that draws by itself: the browser's text size. A page of elements: the kit's sizes as `rem`, when one takes the kit | the gallery in a browser at 200 % |

## Settled (1 January 2027)

1. The header's word is `vui_text_scale`, with `VUI_TEXT_SCALE` and `vui_test_text_scale`.
2. What grows goes by the field, and beside text only `minHeight` does; the kit's controls and symbols grow through the theme's `unit`
   (above), agreed with pictures.
3. The highest size is `textSizeMost`, in a `Style` and at the kit's `ThemeProvider`.
4. The factor lives in the stage alone; no look asks for it.
5. At 1 and without a `Scale`, heapcount, native's cost and the desktop's pictures are the same: a step that changes one of them stops.

**Later, not built:** a key in `adapt` for very large text, so that a row can become a column.
