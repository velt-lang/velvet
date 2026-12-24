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

**Weight, measured (task 6, Linux):** one line of text in real windows of GTK 4.14, Qt 5.15 and Qt 6.4 beside ours, in three
fonts, three sizes, at scales 1, 1.25 and 2, dark on light and light on dark. The ink in a line is 98 to 101 % of GTK's, and
98 to 102 % of Qt's in TrueType fonts; Qt makes light PostScript outlines on dark up to half as heavy again, GTK doesn't. All
of them blend plain linear coverage in sRGB, as our shader does: there is nothing to set. GTK and Qt also snap letters to
whole pixels upwards; hinting is left out here on purpose, as letters move and scale. Crisper horizontal strokes for text at
rest at scale 1 are a wish for later.

**No cache of shaped words, decided on these figures (task 5, macOS):** where a new label's time goes, in µs, each the best
of 60 rounds of 1,000 labels, three times over on a busy machine. The rows were timed apart, so they don't add up exactly.

| | 14 letters | 34 letters |
|---|---|---|
| CoreText's typesetter: about 1 a text and 0.35 a letter | 3.0 to 4.1 | 10.0 to 10.8 |
| Fonts, styles and dictionaries for it, made for each text and freed | 2.9 to 3.7 | 3.4 to 3.8 |
| The attributed string | 0.7 to 0.9 | 0.9 to 1.0 |
| The line, its glyphs copied, all released | 0.9 to 1.1 | 1.3 to 1.4 |
| Graphemes and the rest of our C | 0.6 to 0.8 | 1.0 to 1.1 |
| Velt: what C gets, and the layout's objects | 1.7 to 1.9 | 2.5 to 2.7 |
| All of `shape` | 11.5 to 12.4 | 19.2 to 20.8 |

The dictionaries are kept for the last few looks instead (`native/mac/shape.m`). Before and after, in turns three times over,
the middle one each, in µs. Nobody used the Mac, but its load average was 5 to 6: trust the difference more than the figures,
and don't hold them against those above, which are of another hour:

| | 14 letters | 34 letters | one letter |
|---|---|---|---|
| Fonts, styles and dictionaries | 1.78, now 0.03 | 1.81, now 0.03 | 1.71, now 0.03 |
| The layout in C, all of it | 6.05, now 4.03 | 10.52, now 8.41 | 3.86, now 1.95 |
| All of `shape` | 7.36, now 5.33 | 12.06, now 10.22 | not timed |

Beyond that a cache of words could save an estimated 4 µs of a short label and 11 of a longer one by the first table, if
it knew every word: 0.2 to 0.6 ms for a screen of 50 new labels, where a jump in a long list takes 8. For that it would need
rules of its own for scripts, for fonts that stand in, for kerning and for memory. A text that stays is shaped once as it is (`Paragraph`).

**Known, and left (Linux):**
- Hyphens by a language's rules need libhyphen's pattern files, and some are slow to load: German's once took 2.6 s, once in a
  program, at its first text with `hyphens: "auto"`. Pattern files of our own, for all systems, are to end that.
- A desktop's portal that is only being started, just after logging in, is too late to say the user's font: the program keeps
  the system's. Letters that change under the user would be worse.
- Nothing is drawn above 60,000 pixels an em, however small the glyph itself is.
- A drawing in colour takes 16 bytes a pixel for each group in it: 1 GB at the largest size.
- A face keeps the weight it was first asked for where its family has no other, so what it lacks comes in that weight.

Later:
- Hyphenation patterns of our own in common code, one language at a time, each with its licence: Windows has none, and
  the other systems not the same ones.
