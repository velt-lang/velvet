// The text layer's C API: a string becomes glyphs with places, and a glyph becomes pixels. Each OS
// implements it with its own text system (native/mac: CoreText). One thread uses it.
#ifndef VTEXT_H
#define VTEXT_H

#include <stdint.h>

typedef struct vtext_layout vtext_layout;

typedef struct vtext_info {
  int32_t glyphs;
  int32_t lines;
} vtext_info;

// `font`: a glyph is one of a font asked for with `vtext_font`, or of one the system took because that
// font lacks the character; both have numbers of the same kind.
// `cluster`: the UTF-16 index of the first character it shows. Several glyphs may share one (a letter
// and its marks), and one glyph may show several characters (a ligature): the characters up to the next
// cluster of the line are then its own.
// `x`: where the pen is, in points, from any origin that is the same for the whole line. `y`: how far
// below the baseline (most are 0).
typedef struct vtext_glyph {
  int32_t font;
  int32_t glyph;
  int32_t cluster;
  float x;
  float y;
} vtext_glyph;

// More of the glyph of the same index. `advance`: the pen moves this far right for it; less than 0 for
// some marks. `flags`: VTEXT_RTL, VTEXT_ADDED.
typedef struct vtext_place {
  float advance;
  int32_t flags;
} vtext_place;

enum {
  VTEXT_RTL = 1,    // read right to left
  VTEXT_ADDED = 2,  // not in the text: a hyphen or a "…"
};

// A line's text is [`start`, `end`), and the next line's starts at `next`: after the newline, if one
// ended it, else at `end`. The white space it was wrapped at is in the line, however wide it is.
// `cut`: -1, or where the text that a "…" stands for begins; that text has no glyphs, and goes on to
// `end`.
typedef struct vtext_line {
  int32_t start;
  int32_t end;
  int32_t next;
  int32_t cut;
  int32_t glyphs;  // how many it has; the lines' glyphs follow each other
  int32_t flags;   // VTEXT_RTL: its paragraph reads right to left
} vtext_line;

// `length` UTF-16 units of the text in `font`, with `spacing` points after each letter.
typedef struct vtext_run {
  int32_t length;
  int32_t font;
  float spacing;
} vtext_run;

// Of a font, in points. `underline`: from the baseline down to the line's top, `strike`: up to it;
// `thickness` of both, never less than 1.
typedef struct vtext_metrics {
  double ascent;
  double descent;
  double leading;
  double underline;
  double strike;
  double thickness;
  double space;  // a space's width
} vtext_metrics;

// A glyph's pixels: `left`, `top` from its origin (pixels, y down) to the image's corner. `color`:
// 1 when the pixels are RGBA (emoji), 0 when they are one byte of coverage each.
typedef struct vtext_image {
  int32_t width;
  int32_t height;
  int32_t left;
  int32_t top;
  int32_t color;
} vtext_image;

// A font's number, the same for the same arguments. `family`: "" is the system's UI font,
// "monospace" its fixed-width one. `weight`: 100 to 900. Never fails: an unknown family is the
// system's font.
int32_t vtext_font(const char *family, double size, int32_t weight, int32_t italic);

// Here and below any `font` may come: a number that was never given out is the system's font.
vtext_metrics vtext_font_metrics(int32_t font);

enum { VTEXT_AUTO, VTEXT_LEFT_TO_RIGHT, VTEXT_RIGHT_TO_LEFT };
enum { VTEXT_HYPHENS_NONE, VTEXT_HYPHENS_SOFT, VTEXT_HYPHENS_AUTO };

typedef struct vtext_options {
  double width;       // 0 or less: no limit
  double tab;         // tab stops are this far apart, from where the paragraph's lines start
  int32_t wrap;       // 0: only newlines end lines
  int32_t max_lines;  // 0: no limit
  int32_t direction;  // VTEXT_AUTO: of the paragraph's first strong letter, left to right without one
  int32_t hyphens;    // VTEXT_HYPHENS_*
  int32_t last_line;  // a newline at the very end is followed by one more line, an empty one
} vtext_options;

// UTF-8 `text`, shaped and broken into lines. What every implementation must promise:
// - `runs` cover the text (at least one run, even of no text), and two next to each other differ. Letters
//   are joined across them where the fonts allow it.
// - A line is at most `width` points wide (0 or less: no limit), from its leftmost glyph's `x` to the
//   rightmost `x` + `advance`, but for the white space at its end (common.h `vtext_is_space`); the spacing
//   after its last letter counts. Only a grapheme wider than `width` goes over it.
// - Lines are filled one after another, each with all that fits by that sum: a text laid out again at the
//   width of its widest line has the same lines. Sums of another kind (the OS's own, rounded, or of a
//   hyphen by itself) may propose a line's end, not decide it.
// - Lines break where Unicode's UAX 14 allows (Thai and the like by their words; systems differ a little
//   beside spaces), and between two graphemes when a word is wider than the line.
// - The work grows in step with the length of the text, in one paragraph or in many.
// - Each of \n, \r\n, \r, \v, \f, U+0085, U+2028 and U+2029 ends a line. They, tabs and other control
//   characters have no picture: no glyph, or one that draws nothing.
// - Each paragraph is ordered by Unicode's bidirectional algorithm, a wrapped line's last white space
//   and what is added to a line at the end its direction gives.
// - A line's glyphs come in the order they are seen, left to right, in right-to-left text too, and
//   its advances add up: `x` + `advance` is the next glyph's `x`, but for small offsets of marks.
// - Spacing never parts letters that join (Arabic): it stretches the join, or is left out. Letters with
//   spacing form no ligatures that are only for looks.
// - With `max_lines`, the last line allowed ends in "…" when more than white space is left, and, without
//   `wrap`, so does each line wider than `width`. As many graphemes as fit stay before it, whole words
//   or not, but no white space. It fits in `width` unless it is alone. Its glyphs' `cluster` is `cut`,
//   and it looks like that character.
// - A line may break after a soft hyphen (U+00AD; not with VTEXT_HYPHENS_NONE), and shows a hyphen then,
//   whose `cluster` is the soft hyphen's; it shows nothing elsewhere. With VTEXT_HYPHENS_AUTO lines
//   also break inside words where the rules of `language` ("en", "de-CH"; "": none) allow, if the OS
//   has them; `cluster` is then the character's before. The hyphen fits in `width` too.
// - An empty text is one line without glyphs.
vtext_layout *vtext_layout_new(const char *text, int64_t bytes, const vtext_run *runs, int32_t count,
                               const char *language, vtext_options options);

// The width of the widest part of the text that no line breaks (between two breaks, or two places for a
// hyphen, which counts), without the white space after it: `vtext_layout_new` with that `width` breaks
// no word but at a hyphen. Without `wrap`, of the widest line. `width` and `max_lines` don't matter.
double vtext_min_width(const char *text, int64_t bytes, const vtext_run *runs, int32_t count,
                       const char *language, vtext_options options);

vtext_info vtext_layout_info(vtext_layout *l);
void vtext_layout_copy(vtext_layout *l, vtext_glyph *glyphs, vtext_place *places, vtext_line *lines);
void vtext_layout_free(vtext_layout *l);

enum {
  VTEXT_GRAPHEME = 1,  // a grapheme begins (or the text ends) here
  VTEXT_SEGMENT = 2,   // a word, or what is between words, begins (or the text ends) here
  VTEXT_WORD = 4,      // with VTEXT_SEGMENT: it is a word: it has letters or digits
};

// Fills `into`, a byte for each UTF-16 index of `text` and one for its end, with VTEXT_GRAPHEME and so
// on. Graphemes: \r\n is one, a newline or another control never joins what is beside it, and a letter with
// its marks (Thai's and Lao's AM too), a Hangul syllable, a flag and an emoji sequence are one each. In rarer
// cases (Indic conjuncts) it is what the system says, which follows some version of UAX 29.
// Words are the system's: letters and digits that belong together are one, by a dictionary in Chinese,
// Japanese, Thai and the like. Two systems may differ in them.
void vtext_breaks(const char *text, int64_t bytes, uint8_t *into);

// Draws a glyph `scale` pixels a point, `quarter` quarters of a pixel to the right of its origin;
// `vtext_raster_copy` then gives its pixels, rows without padding. All 0, before any memory is asked for: a
// glyph that draws nothing, one of more than `most` pixels a side, and a `scale` that is none.
vtext_image vtext_raster(int32_t font, int32_t glyph, double scale, int32_t quarter, int32_t most);
void vtext_raster_copy(uint8_t *into, int64_t bytes);

#endif
