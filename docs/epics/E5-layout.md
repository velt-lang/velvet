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
`fr(1.0)` is, as in CSS, never narrower than what is in it, and to know that each text is asked for its longest word:
`minmax(0.0, fr(1.0))` is quicker, and right for whatever scrolls or is cut off.

**Where it isn't CSS to the letter**

- `column` and `row` count the columns and rows, where CSS counts the lines between them. From the start that is the same; from the
  end CSS's -1 is the end of the last one, where nobody wants to begin.
- In a grid that scrolls, what is centred or at the end starts where the box does, or it would be out of reach.
- `autoFill` stands alone: CSS lets columns of a size stand beside it. In a list a second one could be written, which is wrong.
- An absolute child goes by the grid's edges, also when it names a cell.

**Left out:** named areas and lines (text that is only looked at when it runs; a constant does the same), dense packing (children
would no longer stand in the order of the tree, which the keyboard and a screen reader follow), subgrid (a change deep in a child
would lay out all), a share in per cent as a column (`fr` leaves room for the gaps), `fit-content()`, several `autoRows`, columns
that move by `transition`.

**How it is made** (`packages/layout/src`): `cells.velt` says who is in which cell, `tracks.velt` how large the columns and rows
are from what the items bring to them, `grid.velt` asks the items for that and places them. The columns come first, then the rows;
where a child's width follows from its height (an aspect ratio), both once more. `Tree`'s nodes and what is remembered of them are
those of flexbox, so a change goes up as far as something else follows from it, and no further.

**How it is proven**
- `packages/layout/cases` lays out 732 grids in a browser: 332 written by hand, all the same to half a point, and 400 made by
  chance with flexboxes in them, of which 8 differ (`KNOWN` in `tests/cases.test.velt` says why). Of 4,000 more made by chance, those
  without aspect ratios are the same in 99.6 %, those with in 95 %.
- `tests/bound.test.velt` changes random trees of grids and flexboxes, and lays them out in part and from nothing: every box the same
  to the bit.
