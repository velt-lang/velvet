// What an OS gives the text layer: faces, shaped glyphs, marks in a text, and glyphs as pixels. Each OS implements all
// of this file with its own text system, in native/<os>/ (mac: CoreText). Everything else is common code, once for all
// (lines.c: where lines end; common.c), and what Velt calls is text.h.
//
// Points and pixels. A point is the logical unit that `scale` turns into pixels: on Windows 1/96 inch (DirectWrite's
// DIP), never 1/72 inch at some screen's DPI. A `size` is the height of the em in points, so a glyph's em is
// `size * scale` pixels. Nothing but the two raster functions knows a scale: advances and metrics come from the font's
// design units, not hinted and not rounded (DirectWrite: natural metrics, not GDI-compatible ones; FreeType:
// FT_LOAD_NO_HINTING; HarfBuzz: a scale fine enough that sums don't drift, `size` times 64 or more).
//
// Text is UTF-16 and well formed. It may hold any character, NUL among them, and it is never terminated: its length
// counts. Indices are of units. A grapheme's start is a place between two graphemes, or an end of the text.
//
// Threads: common code lets one in at a time, but not always the same one.
#ifndef VTEXT_SYSTEM_H
#define VTEXT_SYSTEM_H

#include <stdbool.h>
#include <stdint.h>

// ---- Faces

// A face is a font without a size, by its number: a family's member of a weight and a slope, with the bold or the slant
// the system makes up when the family has none, and with its place on each variable axis. Two that draw a glyph
// differently at the same size are two faces. Numbers are never taken back.
//
// The face of a family's member; -1 when there is no such family. `family` is one name in UTF-8: the typographic
// family's (DirectWrite: "Segoe UI" with a weight, not "Segoe UI Semibold"), in English or in the user's language, case
// ignored. A system that always finds something (fontconfig) must compare the name of what it found. These are always
// there: "" is the system's UI font, and "sans-serif", "serif", "monospace" and "emoji" are its fonts of these kinds.
// `weight`: 1 to 1000; the family's nearest, or as near as the system can make it. The same arguments give the same
// number. (Common code splits lists of families, and asks once for each.)
int32_t vtext_find(const char *family, int32_t weight, int32_t italic);

// Makes the fonts of a file (.ttf, .otf, .ttc; its path in UTF-8) known to `vtext_find`, by the typographic family's name,
// also where the font as it lies in the file goes by another ("Rubik Light"), and at any weight on its variable axis. They
// come before the system's of the same name, and are there for this process only. The file stays where it is for as long.
// 1 when that is done, also when it was before; 0 when there is no such file or it is no font.
int32_t vtext_add(const char *path);

// A font in memory, the one of a file (.ttf, .otf; never a .ttc, whose fonts each system counts in its own way), whose bytes stay where they are for as long as the process. `light`, `upright`: its
// family has no bolder one, or no slanted one, so the bold or the slant that is asked for is made up, where the system can.
typedef struct vtext_font {
  const uint8_t *bytes;
  int64_t size;
  bool light, upright;
} vtext_font;
// Its face, at that weight on its axis if it has one; -1 when the system can't read it. Two fonts are two faces, also when both say that they
// are called the same: whatever a system keeps by a font's own name must not mix them up.
int32_t vtext_open_bytes(const vtext_font *font, int32_t weight, int32_t italic);

// Of a face at a size, in points. All of them are 0 or more, but `underline`. DirectWrite and FreeType have other signs
// for some.
typedef struct vtext_metrics {
  // From the table `hhea`, or `OS/2`'s typo ones where its flag USE_TYPO_METRICS is set.
  double ascent;   // from the baseline up
  double descent;  // from the baseline down
  double leading;  // more between two lines; often 0
  // From the baseline down to the *top* of the line under a text (FreeType has its middle).
  double underline;
  double thickness;  // of that line, as the font says; 0 when it doesn't
  double x_height;   // of an "x"; half the ascent when the font doesn't say
  double space;      // a space's advance
} vtext_metrics;

// Here and below any number may come as a face: one that was never given out is the face of "" at weight 400. A size is
// finite and above 0: common code sees to that.
vtext_metrics vtext_face_metrics(int32_t face, double size);

// ---- Shaping

// `length` units of a text in `face`, with `spacing` points after each letter.
typedef struct vtext_run {
  int32_t length;
  int32_t face;
  float size;
  float spacing;
} vtext_run;

// A paragraph with the newline that ends it, and how it reads. `marked`: it holds characters that set directions for a
// stretch (U+202A to U+202E, U+2066 to U+2069), so any of its text may tell another part's order.
typedef struct vtext_paragraph {
  int32_t start;
  int32_t end;
  bool rtl;
  bool marked;
} vtext_paragraph;

// A text of at least one unit. All of it stays until `vtext_close`.
typedef struct vtext_source {
  const uint16_t *units;
  int32_t length;
  const vtext_run *runs;      // cover the text; two next to each other differ, and none but a text's only one is empty
  const int32_t *run_starts;  // where each begins
  int32_t run_count;
  const vtext_paragraph *paragraphs;  // cover the text
  int32_t paragraph_count;
  const char *language;  // of the text, as "en", "de-CH" or "zh-Hant"; "": the user's
  double tab;            // tab stops are this far apart
} vtext_source;

// The run, or the paragraph, that the unit `at` is in (common.c).
int32_t vtext_run_at(const vtext_source *s, int32_t at);
const vtext_paragraph *vtext_paragraph_at(const vtext_source *s, int32_t at);

enum {
  VTEXT_RTL = 1,    // read right to left
  VTEXT_ADDED = 2,  // not in the text: a hyphen or a "…"
};

// A glyph, where the pen is before it, which is then `advance` further right. It is drawn `dx` to the right of the pen
// and `dy` below the baseline: 0 for most, else a mark's place on its letter. `cluster`: the first unit of what it
// shows, the lowest index among its characters. All glyphs of a cluster have the same, and in a line no two clusters
// that aren't next to each other do (HarfBuzz: cluster level 0 or 1; DirectWrite's map goes the other way and must be
// turned round). `size`: may be another than the run's, where the system fits a fallback font to it.
typedef struct vtext_shaped {
  int32_t face;
  float size;
  int32_t glyph;
  int32_t cluster;
  float advance;
  float dx;
  float dy;
  int32_t flags;
} vtext_shaped;

typedef struct vtext_glyphs vtext_glyphs;

// Room for `count` more glyphs at the end of `into`, all 0, for the caller to fill (common.c).
vtext_shaped *vtext_more(vtext_glyphs *into, int32_t count);

// A text made ready to be shaped; whatever the system wants to keep between two calls is in it.
typedef struct vtext_text vtext_text;

vtext_text *vtext_open(const vtext_source *source);
void vtext_close(vtext_text *t);

// Adds the glyphs of the line [`start`, `end`), in the order they are seen, from left to right. Both are graphemes'
// starts in one paragraph, `start` before `end` unless there is a `mark`. The calls come in no order, and often for the
// same line again a little shorter or longer. Promised:
// - Letters look as they do in the whole paragraph: they join, and take their direction, across the ends of the line
//   and across runs, where the fonts allow it.
// - The order is that of Unicode's bidirectional algorithm for a line of this paragraph: the white space at the line's
//   end has the paragraph's direction (UAX 9, L1).
// - `mark`, when it isn't 0, is a character (a hyphen or U+2026) after the text, at the end that the paragraph's
//   direction gives. It looks like the unit `like`, whose index is its `cluster`, and has the flag VTEXT_ADDED.
// - `spacing` is part of a letter's advance, on its right. It never parts letters that join (Arabic): it stretches the
//   join, or is left out. Letters with spacing form no ligatures that are only for looks.
// - A tab reaches to the next multiple of `tab` from where the line starts (its right end in a paragraph that is `rtl`).
// - Newlines and other controls have no glyph, or one that draws nothing. Only a tab has an advance.
// - What the run's face lacks comes from a face that has it, chosen by the system with the text's language in mind, a
//   whole grapheme from one face; its number is given out like that of any other. What no font has is glyph 0 of the
//   run's own face, or what else the system shows for that. Chinese and Japanese have the shapes of the text's language.
// - Emoji are no exception: the run's face shows all it has, a picture too, in its own way. Only U+FE0F changes that: after
//   it the system's emoji font comes first, and the run's face when that lacks the character ("a" with one stays as it
//   was). U+FE0E asks for a plain shape, and counts only where the run's face lacks the character and another is looked
//   for: the emoji font is then the last, for what no other has. A run whose own face is the emoji font keeps it, as
//   whoever named it meant it.
// - The work is in step with the length of the line, and with that of the text once for all its lines; not with that of
//   the paragraph for each line. (A `marked` one is excused.)
void vtext_shape(vtext_text *t, int32_t start, int32_t end, uint16_t mark, int32_t like, vtext_glyphs *into);

// ---- What is where in a text

// A paragraph reads right to left by its first strong letter (UAX 9, rules P2 and P3: not an emoji, an accent, a digit or
// what an isolate holds); false without one.
bool vtext_reads_rtl(const uint16_t *units, int32_t length);

enum {
  VTEXT_GRAPHEME = 1,  // a grapheme begins (or the text ends) here
  VTEXT_SEGMENT = 2,   // a word, or what is between words, begins (or the text ends) here
  VTEXT_WORD = 4,      // with VTEXT_SEGMENT: it is a word: it has letters or digits
  VTEXT_BREAK = 8,     // a line may end before this
  VTEXT_HYPHEN = 16,   // a line may end before this if it gets a hyphen
};

// Sets the marks `which` in `into`, a byte for each unit and one for the end; the others stay as they are. Common code
// passes the whole text for graphemes and words, a stretch of it that begins and ends well away from what it asks about
// for breaks, and one word for hyphens.
// - Graphemes: UAX 29's, of some version of Unicode. (Common code itself sees to controls, "\r\n" and the AM of Thai and
//   Lao, in which systems differ.)
// - Words: letters and digits that belong together are one, by a dictionary in Chinese, Japanese, Thai and the like.
// - Breaks: UAX 14's, in Thai and the like between words. What is said beside white space doesn't matter: common code
//   lets lines end after all of it and nowhere in it.
// - Hyphens: by the rules of `language`; none for one that `vtext_hyphenates` denies.
void vtext_marks(const uint16_t *units, int32_t length, const char *language, int32_t which, uint8_t *into);

// The system has rules to hyphenate this language. ("": it hasn't.)
int32_t vtext_hyphenates(const char *language);

// `c`, which is below U+2E80, is a letter, or an accent on one: what words to hyphenate are made of.
bool vtext_is_letter(uint16_t c);

// ---- Pixels

// The most pixels a side of a glyph's picture may have.
enum { VTEXT_MOST = 8192 };

// A glyph's picture: its size, and from the glyph's origin to its top left corner, in pixels, y down. `color`: 1 when its
// pixels are RGBA, 0 when they are a byte of coverage each. That is the glyph's own, not its font's: a colour font has
// plain glyphs too, and these take the text's colour.
typedef struct vtext_image {
  int32_t width;
  int32_t height;
  int32_t left;
  int32_t top;
  int32_t color;
} vtext_image;

// The picture of a glyph `scale` pixels a point, `quarter` (0 to 3) quarters of a pixel to the right of its origin. It
// holds all that has any coverage, and one clear pixel more on each side: pictures lie next to each other in a texture.
// All of it is 0 for a glyph that draws nothing and for one of more than VTEXT_MOST pixels a side; no memory is asked
// for before that is known. `scale` is finite and above 0. A glyph in colour doesn't look at
// `quarter`: it has one picture.
vtext_image vtext_glyph_box(int32_t face, double size, int32_t glyph, double scale, int32_t quarter);

// Draws it into `into`, which is clear: `image` is what `vtext_glyph_box` gave for the same arguments, and `row` the bytes
// from one row to the next. 0 when it can't be done; the caller then takes it for one that draws nothing.
// - Coverage is that of the outline: linear, grey (no ClearType), not hinted, without the monitor's gamma, contrast or
//   smoothing. The renderer sees to weight and contrast, for all systems alike.
// - Colour is sRGB with premultiplied alpha, the bytes in the order R, G, B, A. A picture that a font has in some sizes
//   only is scaled to `size * scale`. A layer that asks for the text's colour is black.
// - A system may lack a kind of colour glyph: Windows shows neither PNG pictures nor COLR version 1 yet. Such a glyph is
//   drawn as the plain outline the font has for it, or not at all; it is then no glyph in colour.
int32_t vtext_draw(int32_t face, double size, int32_t glyph, double scale, int32_t quarter, vtext_image image,
                   uint8_t *into, int64_t row);

// ---- One at a time

// Common code holds this around whatever it does here. Never twice in one thread.
void vtext_lock(void);
void vtext_unlock(void);

#endif
