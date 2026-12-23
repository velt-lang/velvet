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
