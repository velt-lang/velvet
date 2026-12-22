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
