# E5: Layout

**Folder:** `packages/layout`. **Goal:** flexbox and grid as browsers do them, in Velt. **Done when:** the
browser-made cases match to half a pixel.

| Task | What | Test |
|---|---|---|
| 1 (a) Cases | A script that lays out HTML cases in a browser and keeps the boxes as data; a runner. First, because the others are measured by it. | The runner fails on a wrong box |
| 2 (b) Flexbox | Wrapping, `align-content`, basis, shrink by basis, minimum content sizes, baseline, reverse, order, percentages, aspect ratio. | Cases |
| 3 (c) Grid | Fixed, `fr`, `minmax`, repeat, spans, automatic places, gaps, alignment. | Cases |
| 4 (d) Only what changed | A changed text lays out its nearest box of fixed size, not all. Today a single change costs 2 ms for 4,000 elements. Target 0.05 ms. | Counted visits, and a benchmark |
| 5 (d) Scrolling | Content larger than its box, absolute places inside scrolled boxes, sticky. | Cases |

## Grid

A view with `columns`, `rows` or `flow` in its style is a grid: its children go to cells of columns and rows, not into lines.
There is no `display: "grid"`, and `direction` and `wrap` then count for nothing.

**Cards that fill the width.** As many as fit, each at least 240 wide, and together as wide as there is room:

```tsx
<view style={{ columns: autoFill(240.0, fr(1.0)), gap: 16.0 }}>
  {songs.map((s) => <Card key={s.id} song={s} />)}
</view>
```

**A page with a side bar.** The head goes over both columns; the page takes what is left, and may be narrower than its content:

```tsx
<view style={{ columns: [220.0, minmax(0.0, fr(1.0))], rows: ["auto", fr(1.0)], height: "100%" }}>
  <view style={{ columnSpan: "all" }}>…</view>
  <SideBar />
  <Page />
</view>
```

| On the view | |
|---|---|
| `columns`, `rows` | A list, each of them points, `"auto"`, `"min-content"`, `"max-content"`, `fr(1.0)` or `minmax(least, most)`; `repeat(3, …)` makes a list. Or as many as fit: `autoFill(least, most)`, and `autoFit`, which takes the empty ones out |
| `flow` | `"row"`, one after the other in rows; `"column"`, in columns; `"stack"`, all in the first cell, over each other |
| `autoColumns`, `autoRows` | Those that no list has: as many as the children need |
| `justifyItems`, `align` | Where the children go in their cells, across and up and down; stretched when not said |
| `justify`, `alignContent` | Where the columns and the rows go when they leave room; when not said, `"auto"` ones take it |

| On a child | |
|---|---|
| `column`, `row` | From 1; -1 is the last one of the list |
| `columnSpan`, `rowSpan` | How many it goes over; `"all"`: to the last one of the list |
| `justifySelf`, `alignSelf` | Where this one goes in its cell |

What can't be is refused by the compiler: a share as the least of a `minmax`, `"1fr"` as text, `autoFill` in a list or of `"auto"`.
`fr(1.0)` is, as in CSS, never narrower than what is in it; `minmax(0.0, fr(1.0))` may be, which is right for whatever scrolls or is
cut off.

**Where it isn't CSS to the letter**

- `column` and `row` count the columns and rows, where CSS counts the lines between them. From the start that is the same; from the
  end CSS's -1 is the end of the last one, where nobody wants to begin.
- In a grid that scrolls, what is centred or at the end starts where the box does, or it would be out of reach.
- `autoFill` stands alone: CSS lets columns of a size stand beside it. In a list a second one could be written, which is wrong.
- An absolute child goes by the grid's edges, also when it names a cell.
- `autoFill` and `autoFit` make no more than 1,000, and nothing goes over more than 1,000 columns or rows, or begins beyond the
  10,000th.
- Where grids with aspect ratios are in each other, only the four innermost size their columns a second time: each more would double
  the work.

**Left out:** named areas and lines (text that is only looked at when it runs; a constant does the same), dense packing (children
would no longer stand in the order of the tree, which the keyboard and a screen reader follow), subgrid (a change deep in a child
would lay out all), a share in per cent as a column (`fr` leaves room for the gaps), `fit-content()`, several `autoRows`, columns
that move by `transition`.

**How it is made** (`packages/layout/src`): `cells.velt` says who is in which cell, `tracks.velt` how large the columns and rows
are from what the items bring to them, `bring.velt` asks the items for that, and `grid.velt` places them. The columns come first,
then the rows; where a child's width follows from its height (an aspect ratio), both once more. In a column with a share a text
isn't asked for its longest word at first: what is in the column is laid out, and only what may have a wider word than that is
asked; so is a grid, and what has an aspect ratio in it. `Tree`'s nodes and what is remembered of them are those of flexbox, so a
change goes up as far as something else follows from it, and no further.

**How it is proven**
- `packages/layout/cases` lays out 792 grids in a browser: 392 written by hand, all the same to half a point, and 400 made by
  chance with flexboxes in them, of which 4 differ (`KNOWN` in `tests/cases.test.velt`). Of 4,000 more made by chance, those without
  aspect ratios are the same in 99.8 %, those with in 97.6 %.
- `tests/bound.test.velt` changes random trees of grids and flexboxes, and lays them out in part and from nothing: every box the same
  to the bit.

**What it costs** (`packages/layout/bench`, release with Cranelift, a cloud machine with 4 cores, best and median of three runs'
medians): a grid of 1,000 cards of a text each, as many in a row as fit, 0.64 and 0.65 ms from nothing; one text changed that stays as
high, 0.0003 ms; one that makes its card higher or lower, 0.18 and 0.20 ms, as all rows below move. A tree without a grid
pays for them too: 0.4 % more instructions for this bench's changes and 1.2 % for those of a tree with rows that wrap and flexible
columns; 1.5 to 5 % more to make a tree and lay it out the first time, and up to 5 % more memory at that.

Four columns of `fr(1.0)` with 1,000 real texts of six words: the first frame takes 27 to 35 ms (medians of three runs, a busy machine),
54 to 79 before a grid laid out first and asked later; by instructions 51 % fewer. It was the words that were shaped twice.
How often 300 texts are measured in three such columns, where it was 600 before: 300 when every word fits; when the last one has a word
that doesn't, 401 with texts of one line and 601 with long ones, which break anew in the narrower columns; 604 when none fits. The worst
that anybody could build is 901, where each column in turn takes room from the next one, whose last word then no longer fits.

A card that gets higher lays out the whole grid, all cards remembered: 0.2 ms for 1,000. To move only the rows below would save some
nine tenths of that, but takes the height of every row to be remembered, and holds only where nothing goes over several rows, takes a
share of the height, is aligned by its baseline or is spread out. Not done.

**What still differs from the browser**, all of it rare; each was made as small as it goes:
- Rows that grow to a limit, where one item is in several of them: the browser serves a row that is alone first, and leaves a little of
  the room unused. We go by the rules.
- `autoFill` for the rows, in a grid as wide as its content: the browser says how wide it is before it knows how high.
- An aspect ratio on the grid itself, with rows that are spread out: the browser counts the room between them twice.
- A grid with ratios in it has its rows sized twice; as its own height the browser now and then takes the second time's, we always the
  first's.
- In a flexbox: a share of the height on a child with a ratio, in a row that is as high as its content. The browser's row is lower
  than the text in it.
- Not known whose: a grid over three `auto` columns with `autoFill(70.0, "auto")` and `minWidth: "120%"` is 193.2 wide, in the browser
  185.58; a baseline beside a child whose height is a share of the row, and seven more trees of 4,000.
