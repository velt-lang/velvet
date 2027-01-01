// The text layer's C API, for Velt: a string becomes glyphs in lines, and a glyph becomes pixels. Common code for every OS
// (text.c, kept.c), over what each OS gives (system.h, which also says what a point, a face and a grapheme are). Any
// thread may call it.
#ifndef VTEXT_H
#define VTEXT_H

#include "system.h"

// A face for the first of `families` there is: a list as in CSS, "Inter, 'Segoe UI', sans-serif". Without any of them, or
// for "", it is the system's UI font. The same arguments give the same number.
int32_t vtext_face(const char *families, int32_t weight, int32_t italic);

// `vtext_add` of system.h. What `vtext_face` gave before stays as it was; asked again, it may find the new font.
int32_t vtext_add_font(const char *path);

// Makes one font of a file's bytes, which are copied, a member of `family`, a name that the caller gives: whatever the font is called. `index`: which
// of the file's. `weight`, `italic`: its place in the family; `least` to `most`: the weights it can be brought to. They come before all other fonts
// of that name. 1: done, also when it was before; 0: the system can't read it; -1: the family has another font at that weight and slope.
int32_t vtext_add_font_bytes(const uint8_t *bytes, int64_t size, int32_t index, const char *family, int32_t weight, int32_t least, int32_t most,
                             int32_t italic);

// (`vtext_hyphenates`, for any thread.) "auto" parts words of this language: not every system has rules, or any at all.
int32_t vtext_can_hyphenate(const char *language);

// (`vtext_face_metrics`, for any number as a size.)
vtext_metrics vtext_metrics_of(int32_t face, double size);

typedef struct vtext_layout vtext_layout;

typedef struct vtext_info {
  int32_t glyphs;
  int32_t lines;
} vtext_info;

// A glyph is drawn at `x + dx`, `y + dy`. `x`: where the pen is, in points from the line's left end; `y`: 0, for the caller
// to put the baseline in. `face`: one asked for, or one the system took as that lacks the character. `cluster`: the UTF-16
// index of the first character it shows. Several glyphs may share one (a letter and its marks), and one glyph may show
// several characters (a ligature): the characters up to the next cluster of the line are then its own.
typedef struct vtext_glyph {
  int32_t face;
  float size;
  int32_t glyph;
  int32_t cluster;
  double x;
  double y;
  float dx;
  float dy;
} vtext_glyph;

// More of the glyph of the same index. `x + advance` is the next glyph's `x`, always. `flags`: VTEXT_RTL, VTEXT_ADDED.
typedef struct vtext_place {
  float advance;
  int32_t flags;
} vtext_place;

// A line's text is [`start`, `end`), and the next line's starts at `next`: after the newline, if one ended it, else at
// `end`. The white space it was wrapped at is in the line, however wide it is. `cut`: -1, or where the text that a "…"
// stands for begins; that text has no glyphs, and goes on to `end`.
typedef struct vtext_line {
  int32_t start;
  int32_t end;
  int32_t next;
  int32_t cut;
  int32_t glyphs;  // how many it has; the lines' glyphs follow each other
  int32_t flags;   // VTEXT_RTL: its paragraph reads right to left
} vtext_line;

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

// UTF-8 `text`, shaped and broken into lines:
// - `runs` cover the text (at least one run, even of no text), and two next to each other differ.
// - A line is at most `width` points wide (0 or less: no limit), by the sum of its glyphs' advances, but for the white space
//   at its end (common.h `vtext_is_space`); the spacing after its last letter counts. Only a grapheme wider than `width`
//   goes over it.
// - Lines are filled one after another, each with all that fits by that sum: a text laid out again at the width of its
//   widest line has the same lines.
// - Lines break where Unicode's UAX 14 allows, and between two graphemes when a word is wider than the line.
// - The work grows in step with the length of the text, in one paragraph or in many.
// - Each of \n, \r\n, \r, \v, \f, U+0085, U+2028 and U+2029 ends a line.
// - Each paragraph is ordered by Unicode's bidirectional algorithm, a wrapped line's last white space and what is added to
//   a line at the end its direction gives. A line's glyphs come in the order they are seen, left to right.
// - With `max_lines`, the last line allowed ends in "…" when more than white space is left, and, without `wrap`, so does each
//   line wider than `width`. As many graphemes as fit stay before it, whole words or not, but no white space. It fits in
//   `width` unless it is alone. Its glyphs' `cluster` is `cut`, and it looks like that character.
// - A line may break after a soft hyphen (U+00AD; not with VTEXT_HYPHENS_NONE), and shows a hyphen then, whose `cluster` is
//   the soft hyphen's; it shows nothing elsewhere. With VTEXT_HYPHENS_AUTO lines also break inside words where the rules of
//   `language` ("en", "de-CH"; "": none) allow, if the OS has them (`vtext_hyphenates`); `cluster` is then the character's
//   before. The hyphen fits in `width` too.
// - An empty text is one line without glyphs.
vtext_layout *vtext_layout_new(const char *text, int64_t bytes, const vtext_run *runs, int32_t count,
                               const char *language, vtext_options options);

// The width of the widest part of the text that no line breaks (between two breaks, or two places for a hyphen, which
// counts), without the white space after it: `vtext_layout_new` with that `width` breaks no word but at a hyphen. Without
// `wrap`, of the widest line. `width` and `max_lines` don't matter.
double vtext_min_width(const char *text, int64_t bytes, const vtext_run *runs, int32_t count,
                       const char *language, vtext_options options);

// A text that is asked more than once: it is shaped once, and gives its lines in one width after another, each time the same
// as `vtext_layout_new`. `options` of `vtext_keep`: `tab`, `direction` and `hyphens` are the text's own and stay; the others
// are each question's. One thread at a time may ask, any one.
typedef struct vtext_kept vtext_kept;

vtext_kept *vtext_keep(const char *text, int64_t bytes, const vtext_run *runs, int32_t count, const char *language,
                       vtext_options options);
vtext_layout *vtext_kept_lines(vtext_kept *k, vtext_options options);
double vtext_kept_narrowest(vtext_kept *k, vtext_options options);  // `vtext_min_width`
int64_t vtext_kept_bytes(const vtext_kept *k);  // the memory it takes now: most of it comes with the first question
void vtext_kept_free(vtext_kept *k);

// For tests: 1: every line is shaped by itself, for all texts, until it is 0 again. The lines must be the same.
void vtext_shape_anew(int32_t on);

vtext_info vtext_layout_info(const vtext_layout *l);
void vtext_layout_copy(const vtext_layout *l, vtext_glyph *glyphs, vtext_place *places, vtext_line *lines);
void vtext_layout_free(vtext_layout *l);

// Fills `into`, a byte for each UTF-16 index of `text` and one for its end, with VTEXT_GRAPHEME, VTEXT_SEGMENT and VTEXT_WORD.
// \r\n is one grapheme, a newline or another control never joins what is beside it, and a letter with its marks (Thai's and
// Lao's AM too), a Hangul syllable, a flag and an emoji sequence are one each. In rarer cases (Indic conjuncts), and in what
// a word is, two systems may differ.
void vtext_breaks(const char *text, int64_t bytes, uint8_t *into);

// The picture of a glyph (system.h, `vtext_glyph_box`), and its pixels, rows without padding: `into` is clear and has room
// for them. Any numbers will do: all of it is 0 for a size or a scale that isn't finite and above 0.
vtext_image vtext_picture(int32_t face, double size, int32_t glyph, double scale, int32_t quarter);
int32_t vtext_pixels(int32_t face, double size, int32_t glyph, double scale, int32_t quarter, vtext_image image,
                     uint8_t *into);

#endif
