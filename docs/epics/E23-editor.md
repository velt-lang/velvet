# E23: a visual editor for scenes and for pages

**Status:** a plan, of which steps 1 and 4a are being built (`packages/tune`, `scripts/tune.sh`); what was tried is told where it counts.

**In ten lines.**
1. The editor is tools inside the running app, for development only: press on something, see its values, change them.
2. What one drags is seen in the next picture. When one lets go, that number is changed in the source, and nothing else.
3. So there is one truth, the code. Whoever likes to type goes on typing, and both can work on the same page.
4. Pages and 3D scenes are the same tags in Velvet, so it is one tool for both. That is the answer to the question asked.
5. Game levels, with hundreds of things, go into a data file, as code is the wrong place for them.
6. After step 1: in the gallery one presses on a component, drags a gap or a colour, and finds the change in the source.
7. After step 3 things in a 3D scene are moved, turned and scaled with handles; after step 5 a level is built that way.
8. An app that is shipped has nothing of it inside.
9. It needs a few things from the Velt compiler, two for step 1, after its version 0.7.0. Till then we mark tags by hand.
10. **The owner decides:** whether to begin; pages or 3D first (we advise pages, see 7); may Lamplight's level be a file? (Decided since: yes, `E26-levels.md`.)

```
 ┌ Tree ───────────┬ light · 360 ───────┬ dark · 360 ────────┬ Values ───────────────────┐
 │ ▾ Example       │ ┌────────────────┐ │ ┌────────────────┐ │ view      buttons.velt:45 │
 │   ▾ view      ● │ │ [Save] [More…] │ │ │ [Save] [More…] │ │ gap        ◂ 12 ▸         │
 │     Button      │ │ [Disabled]     │ │ │ [Disabled]     │ │ padding    ◂ 20 ▸         │
 │     Button      │ └────────────────┘ │ └────────────────┘ │ background ■ surface    ▾ │
 │     map × 5     ├ light · 720 ───────┴────────────────────┤ width      = props.wide 🔒 │
 │                 │ [Save] [Disabled] [Loading] [More…]     │ State  ▾ hover            │
 └─────────────────┴─────────────────────────────────────────┴─ 3 changes · Undo ────────┘
```
🔒: worked out by the program, so it is shown and not changed here. A press on it opens the line in one's text editor.

## 1. Where a scene or a page is kept

**Recommended: both. What is written once stays in the source: pages, small scenes. What is placed by the hundred is a data
file.**

Counted with Velt's own parser, on round 33:

| | Tags | Of them always there | Values written plainly | A constant of the file | Worked out |
|---|---|---|---|---|---|
| Gallery, all of it | 369 | 321 (87 %), 47 in a `map` | 371 (67 %) | 17 (3 %) | 165 (30 %) |
| Its page of buttons | 14 | 11 | 15 | 0 | 7 |
| Hearth, `face.velt` | 22 | 20 | 51 | 0 | 53 |
| `apps/dolls`, its room | **0** | | 16 of 38 places | | 22 |
| Lamplight, `level.velt` | **0** | | 91 of 123 places | | 32 |

- **Pages: the source works.** Two thirds of the values can be changed safely, and most of the rest is a theme's size times a
  number.
- **No app of ours has its 3D scene in tags.** `<canvas3d>` has all the tags, but only a bench and tests build a scene of them;
  dolls, Lamplight and the neon city make theirs by code. An editor of tags has no scene of ours to open yet.
- **A level can't be edited in its code.** 91 places are plain numbers, but they are counted from an island, or from the ground
  whose height is asked while the program runs. A tool finds the number and doesn't know what it means.
- **Nor should a level become tags.** 400 components in one function already stopped the release build (docs/spikes/RESULTS.md,
  S4).

| In the source | The editor |
|---|---|
| A number, text, colour, `true`, `vec3(1.0, 0.5, 0.0)`, each field of a `style={{ … }}` | changes it |
| A constant of the same file, `material={RED}` | changes it there, and says how many tags use it |
| `t.space * 2.0` | shows it; offers the theme's `space`, which all follow, or a number of its own in its place |
| Tags in a `map` | changes all of them, as they are one line of code. The tree says "× 5" |
| Tags behind `&&` or `?:` | changes them while they are there |
| `props.wide`, a signal, a call, a `{...spread}`, a handler | shows it, and opens the line |

### The level's file

```json
{ "format": "velvet-level 1", "things": [
{ "id": "k3f9wt", "kind": "tree", "at": [1.5, 0, -3.2], "seed": 7 },
{ "id": "p7aahd", "kind": "door", "at": [4, 0, 2], "turn": 90, "opens": "k3f9wt" }
] }
```

How it goes on is in `E26-levels.md`: kinds and their values, ids, places, groups, saved games, the form that is shipped, and a changed
file seen at once. For the editor it matters that a kind's panel is made from the types of its defaults, that a value left at its default
isn't in the file, that an unknown kind is kept and shown as a grey box, and that a level made by code can be made again or edited, not
both: the first change by hand asks, and then the file is the truth.

## 2. Reading and writing the source

**Recommended: Velt's parser says where each value stands; the editor replaces those letters and no others.**

Tried: a program of 120 lines on Velt's parser changed a value or added an attribute in 0.3 to 3.7 ms. Only the changed tag's
lines were different afterwards, also after `velt fmt`, which leaves a file of ours alone except for what it must wrap. So the
editor runs `velt fmt` only on files that were in that form before. If somebody else changed the file meanwhile, it looks for
the tag again, and does nothing when it isn't sure.

| Velt has | Good for this? |
|---|---|
| Its parser, with the place of each tag, attribute and value | Yes, but only from Rust, inside the compiler |
| Its language server: names, hover, completion, rename, "go to" | For opening a line. It says nothing of tags and values |
| Source generators: a function sees a type's fields while it is compiled | Yes, for the panel: a component's props, their types, which may be left out |

**What to ask Velt for,** the smallest things, in this order. Velt calls 1, 2 and 4 possible, after 0.7.0, and promises nothing yet:

1. **The place of a tag, told to the TSX runtime, in `velt dev` only,** as TypeScript's `jsx-dev-runtime` gets it. Best is no
   line but the declaration and the tag's number in it (`buttons.velt#Buttons:7`): then a moved line changes nothing below it.
   *For step 1.*
2. **A query for the tags of a file:** `velt syntax tags --json <file>`: each tag's place, its attributes and texts, and for
   each plain value where it stands. Not the whole tree. *For step 1.*
3. **`velt dev` tells the program that new code is in.** Today it can't know, and shows it only when it happens to render. *For
   step 2.*
4. **A text carried over a new start.** *For step 2.*
5. **A reload of the gallery that works, and a quicker one.** The crash is known to Velt and being mended. *For step 2.*

Exactly what we ask in 1, 2 and 4 is in the appendix. 4 is enough for us, though state by module would be better: Velt doesn't plan it.

## 3. Seeing a change at once

**The rule: a changed value is seen in the next picture, two at most, while one drags. It never waits for a build.**

Each tag goes through the TSX runtime, `jsx(tag, names, values, children)`. The development runtime looks there whether the
tools have put another value over this place in the source, and gives that on. It reads a signal of that place, so exactly the
components with tags from there render again. Setup doesn't run again, and nothing is lost.

Tried by hand, with a mark on the tag instead of its place: a wrapper of 100 lines and no change in core. Linux, 4 shared
cores, no graphics card, cranelift release:

| Dragged | From the move to the scene: best, median, 95 % | Picture drawn, median |
|---|---|---|
| In a page with 200 rows, all at once: a colour, a gap, a text, the padding of every row (one `map`) | 2.0, 2.7, 4.0 ms | 8.8 ms |
| A ball's place in a `<canvas3d>` | 0.4, 0.8, 1.7 ms | 38 ms, as the processor draws the 3D |

Each of the 100 moves was in the very next picture; setups: 1. On a 60 Hz screen there are 16 ms.

| Case | What happens |
|---|---|
| A tag in a `map` | All its rows change: they are one place in the source. For one row alone the code has to say so |
| `t.space * 2.0` | The theme's `space` is put over in the same way, and all that use it follow at once |
| A constant of the file | Put over at every tag that names it |
| Something from `new Material({ … })` at the top of a file | Its setters are called; they exist for colour, roughness, light and more |
| A prop that setup reads once | Its component is mounted again (step 2). Until then the panel says "seen after a restart" |
| One lets go | The source is written beside it, and `velt dev` builds. The value stays put over until the new code is in |
| The new code comes with the same value | The renderer compares, finds nothing different and touches nothing: no flicker. Then the override is dropped |
| The build fails | The old program goes on with the override, and the panel shows the error |

**Not at once, and shown as such in the editor:** another handler, a new condition or loop, a new import, a new prop, a changed
type, a shape worked out from numbers when making it takes longer than a picture. A tag of the kit that is added, taken out or
moved among its siblings can be shown at once, as the runtime has the list of children: step 4.

### What a build costs, and what `velt dev` can do today

Tried with the pinned Velt (15aca88c98) on the same slow machine. In December's first trial, on a busy Mac with an older Velt
and less code, a swap took 1.4 to 2 s; it has to be measured there again.

| | `apps/hello` | `apps/gallery` | Six tags in a `<canvas3d>` |
|---|---|---|---|
| `velt dev` until it runs | 55 s | 112 s | 84 s |
| An edit in a render | swapped in 38 and 39 s; seen at the next render; state kept | the compiler crashes (2 of 2), a restart, 131 s | swapped in 71 s, not seen, as nothing in it renders again |
| An edit in a setup | swapped in 44 s, not seen: setup runs once | | |
| An edit of a constant at the top of a file | swapped in 48 s, then our app ends in a panic (2 of 2) | | |
| A field added to a type, a closure added before others | a restart, as Velt's design says | | |
| Memory of `velt dev` | 3 to 5 GB | up to 4.8 GB | |

Nearly all of it is Velt compiling our packages and its own library again. Its mode that doesn't (`VELT_DEV_WARM=1`) is off by
default and fell back to the whole build for these edits. Its aim is under 0.1 s (velt #2621).

**So: values (colours, gaps, places, texts) change at once and without a build; `velt dev` is for changed code only.** The
editor is good even if swaps stay slow, and every edit that needs one gets better when Velt does.

### In the app's process, or in one of its own?

**Recommended: in the app's own, with `velt dev` around it as the one that starts it again.** Then a value is at once, choosing
by a press is a call, and it is the same picture as the user gets. A crash takes the tools along, and it costs little: each
change is in the source when one lets go, and the tools keep what was open and chosen in a file (`persist`). An editor in a
process of its own would need the program's picture handed over through shared textures, on three systems, which `wgpu-native`
doesn't offer.

## 4. What is there, and what is missing

| | Pages | 3D |
|---|---|---|
| Choosing by a press | exists: `hit` gives the element. *Small:* its place in the source | exists: `World.pick`, and bodies, joints, bones in `ViewTools` |
| Tree of all there is | *small:* the elements' tree is there; `TreeView` is planned (E9) | the same |
| Panel of values | *small* by the written values; *large* by all a component could have, made from types | *small:* `Inspector`, rows and fields exist (E20) |
| Handles | *large:* sizes, room inside, gaps | *large:* move, turn, scale; the lines over the picture exist (`addOver`, `Pen`) |
| Reorder | *large:* in a row, a column, from one to another | in the tree only: *small* |
| Snapping | *small:* to the theme's steps, to neighbours' edges | *small:* grid and angle. *Large:* onto surfaces |
| Undo | *small,* if it is there from step 1: a list of changes to files, each with before and after | the same list |
| Copying, taking out | *small:* the tag's text, with a new `key` where one is needed | *small* |
| Several chosen | *small* for values, *large* for handles | the same |
| Files with previews | *large.* Images and models can be read; the drawing of small pictures and the watching of folders are missing | the same |
| Drag from a list into it | *large:* dragging inside a window exists, not between lists and a page | *large* |
| Saving | *small:* step 1 writes a value. *Large:* tags moved between files | the level's file: *small* |

Undo goes the way of a change: put over, then written.

## 5. For pages

- **By the layout as it is.** Rows, columns, gaps, `grow`, and the grid when it is there (E5). Nothing is placed freely by
  points: that breaks with the first longer word or narrower window. What one drags is the gap, the room inside and the size; a
  size snaps to "as its content", "all there is" or a number. `position: "absolute"` can be edited where the code has it
  already.
- **The kit's components** with their props: a list for `variant`, a switch for `disabled`, a field for a text. Which there are
  comes from the type.
- **`<Preview>`:** a component as in a window of its own: its size, its theme, its own focus, menus and dialogs. What
  opens some needs a `height`, and the editor gives one. Several beside each other: light and dark, 360, 720 and 1,200 points. A `Stage` without a window does that already for tests; the tag puts one into the page.
  What it costs (`packages/tune/bench/previews.velt`, the page of buttons light and dark in those three widths, 686 elements,
  LLVM, without a card): core's work for a picture in which one of the six changes is 1.1 ms in the median and 1.8 at worst,
  1.1 and 5.0 when only the app beside them does, and 0.2 for a turn in which nothing happens. In each picture all six are laid
  out and painted again, as stages share one word for "something is to be laid out" (`elements.dirty`), and each compares its
  numbers with the last ones: only one that shows something else is drawn. A word for each stage would touch some 35 places in
  core and save five sixths of that millisecond at most: not built. With thirty previews at once it is to be asked again.
- **States:** hover, pressed, focus and disabled are held by a menu (the elements know these states). Loading or an error is a
  prop, or an example.
- **Examples:** a short list for each component, as TSX in a file beside it. They are what the preview shows, and the gallery's
  pages can be made of them.
- **The live preview the owner asked about** is this tag, a list of examples, and mounting again with the signals kept (E11:
  the setup's signals get their old values by their order, if their number and types are the same; else it begins anew). In the
  app's own process it costs a texture for each. A process for each costs `velt dev`'s start and 3 GB each time: not worth it.

## 6. For games

```
 ┌ Level: yard ────┬──────────────────────────────────────────┬ door p7aa ────────────────┐
 │ ▾ island        │  ▶ Play  ⏸  ⏭      Move Turn Scale  ⌗ 0.5 │ at      4.0   0.0   2.0   │
 │     tree k3f9   │                 ↑ y                      │ turn    ◂ 90° ▸           │
 │   ● door p7aa   │            ┌────┼──┐                     │ opens   tree k3f9  ⌖      │
 │     crate × 12  │            │ door  ├──→ x                │ seconds 1.2 (as the kind) │
 │ Kinds           │            └───╱───┘        ♣            │                           │
 │ tree door crate │              z↙                          │ Put into the kind   Reset │
 └─────────────────┴──────────────────────────────────────────┴───────────────────────────┘
```

- **Placing:** a kind is dragged from the list; it stands on what is under the pointer (`pick`), and snaps to the grid.
- **Bodies and joints seen:** exists (`SceneTools`, `ViewTools`). New is only that a number which came from the file goes back
  there.
- **Lights and sky:** values as all others, seen at once. A sun is turned by dragging it across the sky.
- **Particles tuned live:** rate, wind and colours change while they run; what is fixed when they are made (`capacity`,
  `emitter`) makes them anew at each change, and `prewarm` hides that.
- **Play and stop:** play makes the world from the file, stop throws it away and makes it again from the file, with the
  editor's camera and choice kept. What is edited is always the file's thing and never the played one, so nothing leaks from
  one into the other. A number that was found while playing has a button "keep". This needs a game that can be ended and made
  anew; `Part.dispose` promises it, and dolls does it with R.
- **Prefabs:** a kind is one already: changed in code or by its defaults, it changes everywhere. Several things together become
  a kind by "make a kind of these": a file of things with an own list of values that may differ. *No* overriding of any inner
  value from outside: that is where other engines' prefabs became hard to understand.
- **What code makes** (dolls' room, the city) can be chosen, moved and measured. The panel says "made by code" and gives the
  number to copy.

### What a level looks like without the game

What a door or an oak looks like is the game's code, and the editor isn't built with it. So the game writes it down (`packages/level-view`):
a small tool of its own (`apps/game/tools/looks.velt`) calls `writeLooks` with its kinds and an empty stage. That makes each kind as the game
makes it and keeps what stands there: triangles with a colour at each corner, and lamps. Code stays the only truth, and nobody keeps a second
list by hand.

- **The files:** `levels/kinds.json` has the kinds' names, defaults, limits and links, and what a value takes where the default doesn't say it:
  a whole number, one of some words, a list of just so many. `levels/looks/<kind>.look` has the forms. The same kinds give the same files.
- **Which forms:** that of the defaults, and one for each different set of values that stands in the game's levels, at most 64 a kind.
  Links don't count: nobody sees where one leads.
- **Where the place counts,** each thing has a form of its own: kinds that `ask` what is around them, as grass does, and those that come out
  otherwise at another place, as an island whose hills are the world's. The tool finds these by making each kind at two places.
- **Values that nobody made a form for** get the nearest one, and `Look.real` says that it isn't theirs; `Look.later` names the values whose doing
  is seen only in the game. Where the kind says what makes it larger (`"grows"`, E26), the form is made as large as the thing says. A kind that the files don't know is a
  grey box. A level can always be opened.
- **Old files:** a test of the game makes all anew and compares (`oldLooks`).
- **In git or not:** together under a megabyte they are committed beside the levels, so that a fresh checkout opens in the editor at once;
  Lamplight's have 200 KB. A game with more puts `levels/looks` into `.gitignore` and makes them when it is built; `kinds.json` is small
  and always committed.
- **Files are read with limits:** 1 MB for `kinds.json`, 200,000 triangles a form, and for all together 256 MB and 4 million triangles or corners.
  Only plain files within the folder are read. What is broken or of a later version is told, and is a grey box.
- **Left out:** images, shaders and bones. What has its colour from an image is white, or its material's colour. The file has room for blocks
  that come later, as images and coarse forms for far away: a reader passes over what it doesn't know.
- **Next, after the editor's level view:** the running game writes the forms of new values itself, so that they are there at once.

### The level in the code editor

With the plugin `levelView` of `packages/level-view` a `.level.json` opens in the code editor with a picture of the level beside its text. Both
are one document: the picture shows what the text says and has nothing of its own to save or to undo.

**It isn't in the list of `apps/code` yet** (`src/plugins.velt`). Velt refuses closures all over the editor with it, though none of them leaves its
thread (`docs/velt-gaps.md`). Its tests have it in the frame of the editor, `velvet-workbench`.

- **Flying:** with the right button down the pointer looks around and W A S D, Q and E fly, with Shift faster. The wheel goes ahead, the
  middle button shoves, F goes to what is chosen. Without the right button W, E, R and G are the handles' and all other letters the app's.
- **Choosing:** a click chooses a thing and brings its line into view, without taking the keyboard; the caret in a line chooses that thing. A
  line that uses a group or sows has all that comes of it chosen.
- **Tabs:** a level is there as long as its tab. Whoever comes back from another one finds the place they had flown to, what they had chosen,
  and the picture at once. A file with a tab in two groups has a picture in each, with a camera and a choice of its own.
- **Moving:** what is chosen has handles: arrows and a square on the ground (W), rings (E) or boxes for its size (R), also by the buttons above
  the picture. The thing is where the hand is at once, by `FollowedLevel.put`; on letting go its line is written as one step to undo, and only
  the value that was dragged is written anew. Escape takes it back. G has things go by steps of half a metre and 15 degrees in the world, and
  the main key turns that about while it is held. What stands on the ground keeps its height above it, unless it is pulled by its upright arrow.
  Of a group, and of what a line sows, the whole goes with that line.
- **Typing:** a changed line is seen about 50 ms after it is typed. While a line can't be read all stays as it was, and which line is said.
- **A dashed amber box** is around each thing that looks otherwise in the game, as nobody made a form for its values. That the files may be
  old is hinted at when code of the game is a minute younger; how to make them is said, and never done.
- **What it costs** (Linux, no graphics card, release by Cranelift, 10,000 things, the processor alone): opened in 0.17 s; one picture while
  flying 0.1 ms; a changed line with its picture 1.4 ms; **one line more or less 34 ms, which is too much** and has to be mended before things
  are dragged in from a list.
- **The values of what is chosen** stand in the editor's panel "Values" (`src/values`), which is the same place where a tag's values are beside
  Velt text: `PluginHost.showsValues` has a part for each sort of file, and shows that of the tab in front. It comes by itself with the first
  thing that is chosen, once.
  - Place, turn, scale, and what `kinds.json` says of the kind: names, defaults, limits, words. What the line doesn't say is pale. Of a kind that
    nobody knows, or a line that sows or uses a group, it is what the line says, as plain fields.
  - Numbers are dragged by their name, stepped by the arrows (Up, Down) or typed; Escape brings back what was. While the hand is on it the
    picture alone shows it (`LevelScene.put`); the text gets it once, at the end, as one step to undo, and every other letter of the line stays.
    When somebody else changed the line meanwhile, theirs counts.
  - A value that is typed stays written, also where it is the default. The arrow beside it alone takes it out of the line.
  - Of a thing that comes of a group, or is sown, it shows the line that it comes of, and says so. Links and what is no short value are shown, and
    changed in the text.
  - "seen in the game" stands under a value whose form nobody made; "about so" under one that only makes the thing larger (`grows`, E26).
  - A wrong value is shown as it stands, with the reason why it doesn't count. 200 values are shown at most.
  - A move of the pointer and its picture take 1.3 ms in Lamplight's garden and 1.8 ms with 5,000 things more (median; an M-series Mac, a debug
    build, the processor alone), seen in that very picture. Letting go takes 2 and 31 ms.
- **Not yet:** a level with parts shows them, and finds only its own lines; what another tab changes in a part is seen when the level is
  opened again. A list of kinds to drag in is the next piece; then the running game writes the forms that are missing.

## 7. The order

Pages come first though 3D was asked for first: the gallery has 369 tags to try it on, and no 3D scene of ours has any.
Choosing, panel, override, undo and writing are the same code for both, so 3D loses nothing.

| Step | What | Shown to the owner | One could stop here |
|---|---|---|---|
| **0** | Ask Velt for 1 and 2 of section 2; report its faults | | |
| **1. Tune** (a week, two sessions) | The development runtime with overrides; choosing in a page; a panel of plain values and texts; writing; undo; `<Preview>` light, dark and in three widths, for the gallery | A gap, a colour and a text dragged and typed on the button page, then `git diff` | Yes: finer work on every page we have |
| **2. New code live** (needs 3 to 5 from Velt) | A changed component mounts again with its signals; examples beside components | A component edited in a text editor, seen without a restart | Yes: it is E11's core |
| **3. Scenes** | The same panel for `<canvas3d>`; handles to move, turn, scale; grid; constants such as materials | A small room in tags, a new scene for the showcase, furnished by mouse | Yes: small scenes in apps |
| **4. Build pages** | Tags of the kit added, taken out, reordered; sizes and gaps dragged on the page; all props from the types | A settings page made by mouse, its code read aloud | Yes: that is a page editor |
| **5. Levels** | On steps 1 to 3 of `E26-levels.md`: the panel, placing, play and stop, for Lamplight's second island first | The island rebuilt, played, stopped, played | Yes: a level editor |
| **6. More hands** | Groups as kinds, several chosen, files with previews, particles and sky by hand | A new island nobody wrote code for | |

Each step has tests as everything here has: a stage without a window, events sent, the file compared letter by letter. A limit
for step 1: 100 moves, each in the next picture, on the gallery's largest page.

**Till Velt has 1 and 2 (after 0.7.0)** step 1 is built with marks written on the tags by hand, as in the trial: choosing, the
panel, dragging, undo and the preview work on the marked pages. Only the writing waits, and the panel says which number to
type.

**Left out on purpose:** free placing by points; editing handlers and logic by boxes and lines; modelling and painting of
shapes; animation curves; an editor for people who have no checkout; working together live; a code editor of our own; importing
from design programs.

## 8. Risks

- **Nobody uses it,** as whoever writes the code is quicker by keyboard. So step 1 is for what is slow by keyboard: finding the
  right gap, colour or place by eye. If the owner and the sessions haven't used it for real work four weeks after step 1, we
  stop.
- **It writes ugly code,** and people switch it off. It changes a value where it stands, or offers the theme's step first, and
  never writes a file anew.
- **It depends on Velt:** two wishes before step 1 can write, after 0.7.0, and faults in `velt dev` that end our apps. Reported with this
  plan.
- **Overrides lie:** the screen shows a value that the source doesn't have, because writing failed. The panel counts what isn't
  written, in a colour nobody misses, and a restart shows the truth.
- **What others learnt.** *Unity:* changes made while playing are lost at stop, scene files conflict in git, and nested prefabs
  with overrides on overrides confuse people and the merge tool. Hence "keep", one line a thing, and no inner overrides.
  *Godot:* names as links broke when something was renamed. Hence ids. *Flutter's* property editor does our step 1 for plain
  values and leaves complex ones to the text editor: a sign that this much is useful alone. *Old form builders:* points that
  fit one window only, and generated code nobody dared to touch. Hence the layout as it is, and no generated code.
- **An app that doesn't use it pays nothing.** The tools are a package of their own; `velt build` never takes the development
  runtime. The proof is a test, as in E20: hello is built with and without the package in its workspace, and no name of it is
  in the program, and its size is the same. The level's reader is a small package that only games with such levels import.

## Step 4: a component is dragged into the page

**Status:** 4a is being built, in `packages/tune`; the rest is a plan.

**What one does:** the panel has a list of components, each as a small picture. One is dragged over the page. A line shows
between which two things it will stand, and around what box. Let go, it is there in the next picture, chosen, with its values
in the panel, and the tag stands in the source with its import. Undo takes back both.

```
 │ [ Values ] [ Add ]      │        ┌ view · row ──────────────────────────┐
 │ find: but               │        │ [Save]  [Disabled] ┃ [Loading]  […]  │
 │  Button     [Save]    ⠿ │   ➜    └────────────────────┃────────────────┘
 │  Button     [⋯]       ⠿ │          into view, buttons.velt:49, before Button "Loading"
```

### Where the list comes from

**Recommended: a file of pieces in TSX, `pieces.velt`:** one for the kit, and one an app may have for its own components.

```tsx
export const PIECES: Piece[] = [
  { name: "Button", group: "Press", show: () => <Button onPress={() => {}}>Save</Button> },
  { name: "Card", group: "Boxes", show: () => <Card style={{ padding: 20.0 }}><text>Text</text></Card> },
];
```

The program runs `show` for the picture and for the page. The reader of step 1 takes the text between its tags from the same
file for the source, and the imports from its top. So what is seen and what is written can't differ, and a piece that doesn't
compile is found by the compiler. A list made from the kit's types would know every prop and no sensible first look. Rules for
a piece, which a test checks for all: one tag around it, plain values only, nothing that is declared elsewhere in the file. So
it compiles wherever it is put.

### Where it lands

- **Into which parent:** the innermost tag under the pointer that has children in the source: a `<view>`, a `Row`, a `Card`.
  With Alt the one around it. Its frame is shown, and its name and line are in the panel.
- **Between which:** by the parent's direction, before the child whose middle the pointer hasn't passed. Only a tag of the
  source counts as a child. Beside one that comes from a `map` or a `?:` it stands before or behind all of that `{ … }`, never
  in it.
- **A parent in a `map`** gets it in each of its rows: it is one place in the source. The panel says "in 5 places" before one
  lets go.
- **Not into:** a `<text>`, a list that makes its rows itself (`Table`, `List`), or a component whose children aren't between
  its tags in the source. The pointer then shows that it can't.

### Into the source

- Before the child's line, with its indentation; as the last one before `</view>`; `<view />` becomes `<view>…</view>`. Then
  `velt fmt`, if the file was in that form before.
- The import: the name goes into the `import { … } from "velvet-kit"` that is there, or a new line comes below the last import.
  If the file has another thing of that name, nothing is written, and the panel says so.
- The same care as for a value: the file is read again, the parent must be there for sure, and afterwards the reader must find
  every other tag with its values as before, and one more.
- **What step 1 has to learn:** tags are counted, so one more shifts the numbers of those behind it, while the running program
  still has the old marks. `Sources` therefore keeps for each tag the mark that the program knows, and a new one gets a mark of
  its own.

### At once, and what only a build brings

| At once, in the next picture | With the next build |
|---|---|
| The component in its place, with the page's theme, all its looks, hover and focus | What it does: a handler that somebody writes |
| Its plain values changed in the panel, as those of any tag | A value from the page's state, a `model`, a condition around it |
| Undo and redo; moving and taking out a tag that is there | A component that isn't in this program: it needs an import that isn't compiled in |

The runtime can already put a child more into a tag and take it out (`Overs.add`). The list shows the pieces themselves, in
the light theme. `<Preview>` was tried for them: all previews are laid out again with each change, so with 18 of them a move of the
pointer took 13.7 ms in place of 3.9 (a debug build), and the line has to follow in each picture.

**What Velt's reload has to do:** nothing for seeing it. When the new code comes, the program has to be told ("new code is in",
wish 3 of section 2), so that the piece put in by the tools goes in the same moment as the one of the source comes. Until Velt
tells us, the piece of the tools stays until the program is started again. It must never be there twice: that is a test.

**A restart before that build:** the piece is in the source, so it is simply there: `scripts/tune.sh` makes the copy with the
marks and builds it anew each time. What the tools had put in ends with the program. Only a program started again without a
build would lack it: so the tools compare the source with the copy as they start, and when it is newer they say "Built from
older files: start scripts/tune.sh".

**Undo:** a step with two sides, as for a value: shown (put in, or taken out) and written (the tag and its import, or neither).
If somebody changed the new tag by hand meanwhile, undo takes it out of the picture only. The panel says how many things stand in
the source and aren't seen, or are seen and don't stand there, until that is settled; it looks into the files once a second.

### The pieces of the work

| | What | How large |
|---|---|---|
| 4a | The list for some 15 pieces of the kit, dropping, shown at once, written, undo | the most of it: about as much as step 1 |
| 4b | Tags that are there: moved within their parent or into another one, taken out, copied | half of that |
| 4c | An app's own pieces; all of the kit | small |
| 4d | Sizes and gaps dragged on the page itself | as in the table of section 7 |

A tag is moved into another declaration only if all in it is plain: else it may name something that isn't there (`t.space`,
`props`).

**For the owner to decide,** after trying step 1: whether 4a is next, or taking out and moving (4b) before the list. A dropped
component comes with its filled-in example.

## Appendix: what we ask of Velt, exactly

### 1. A tag's place, in `velt dev`

One more argument for `jsx` and `jsxComponent` in the development runtime, a constant text: the file, the declaration at its top
that the tag is in, and the tag's number there in the order of the source, `"src/buttons.velt#Buttons:7"`.

- An edit above changes no argument. A tag added or taken out changes only those after it in the same declaration, which is
  compiled again anyway. For us it is better, too: what was put over a tag stays there when lines move.
- `fileName`, `lineNumber` and `columnNumber`, as TypeScript gives them, would do as well.
- `velt build` takes `jsx-runtime` as today: nothing of this is in a shipped program.

### 2. The tags of a file: `velt syntax tags --json <file>`

Parsing only: no types, no other files. All tags of the file as a flat list. `at` is from and to, in bytes of UTF-8, the end not
included.

```json
{ "file": "src/buttons.velt", "tags": [
  { "place": "Buttons:7", "name": "view", "parent": "Buttons:6", "at": [1204, 1391], "nameAt": [1205, 1209],
    "within": "always",
    "attributes": [
      { "name": "style", "at": [1210, 1262], "value": { "kind": "object", "at": [1217, 1261], "fields": [
        { "name": "gap", "at": [1219, 1228], "value": { "kind": "number", "at": [1224, 1228] } },
        { "name": "color", "at": [1230, 1251], "value": { "kind": "call", "at": [1237, 1251], "name": "rgb",
          "args": [{ "kind": "number", "at": [1241, 1249] }] } }] } }],
    "texts": [{ "at": [1263, 1267] }] }] }
```

- `within`: `"always"`; `"choice"`, in `?:`, `&&`, `||` or `??`; `"loop"`, in a function that is given to a call, as `map`'s is.
- `kind`: `number` with its sign, `string` with its quotes, `bool`, `null`, `absent` (an attribute without a value), `object`,
  `array`, `call` (a plain name and its `args`), `name`, `spread`, and `other`: a function, arithmetic, `props.x`. Of `other` only
  the place is needed. A `name` that is a `const` at the top of the same file has `declared`, its value in the same form.
- A file that doesn't parse: exit 1, and the diagnostics as `velt check --json` gives them.
- Aim: under 50 ms a file. Reading from the standard input would be good, for a file that isn't saved.
- Not asked: writing. We replace from `at` to `at` ourselves, then run `velt fmt`.

### 3. The hook for a new start

Some edits can't be swapped, and one of a constant at the top of a file, as our styles often are, lets the state of *all* modules
begin anew. What the hook must give, in `velt/dev`:

- `onRestart(save: () => string)`: called on the main thread between two events, for *every* new start (a changed type or `main`,
  too), with time to answer. `carried(): string | null` gives that text to the next version, once.
- For a program that has asked for this, "all modules begin anew" is a new start as well: a new process, `main` from its
  beginning. In the same process the old `main`, its timers and its window would go on beside the new tables, which is today's
  panic.
- What we put in: the window's place and size, what was scrolled and focused, and the signals' values, by component and order,
  as far as JSON has them. The tree is made anew from that. What isn't JSON, a texture or a song that plays, begins again. The
  window closes and opens at the same place: a blink, no loss.
