# E4: Text

**Folder:** `packages/text`. **Goal:** text as good as the OS's own. **Done when:** goldens in Latin, Arabic,
Japanese and emoji match, and an editor could be built on it.

| Task | What | Test |
|---|---|---|
| 1 (a) Spans | One layout with several fonts, sizes, colours, underline, letter spacing, line height. | Goldens |
| 2 (a) Lines | Alignment, most lines with "…", keep or fold white space, tabs, hyphens. | Line breaks as lists |
| 3 (b) Geometry | Point to index, index to caret, a range's rectangles, by grapheme and word, in mixed directions. | Tables of cases, with Arabic inside English |
| 4 (c) Fonts | Fonts from files, families listed, variable axes, features (ligatures, tabular numbers). | A font of ours |
| 5 (c) Speed | A cache of layouts by text, font and width; a long text laid out by paragraphs. Target: 1,000 short texts in 5 ms cold. | A benchmark |
| 6 (d) Looks | Gamma and weight of glyphs beside CoreText's own at 11 to 16 points, light on dark and dark on light. | Pictures side by side |

Later:
- Hyphenation patterns of our own in common code, one language at a time, each with its licence: Windows has none, and
  the other systems not the same ones.
