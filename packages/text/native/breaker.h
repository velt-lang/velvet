// The text while it is broken into lines, between kept.c (which text, and who asks), lines.c (what goes into each line),
// places.c (where one may end) and glyphs.c (what is in it, and how wide that is).
#ifndef VTEXT_BREAKER_H
#define VTEXT_BREAKER_H

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "text.h"

struct vtext_glyphs {
  vtext_shaped *all;
  int32_t count, room;
};

struct vtext_layout {
  vtext_glyphs glyphs;
  vtext_line *lines;
  int32_t line_count, line_room;
};

static const double UNLIMITED = INFINITY;

enum {
  WORD = 128,      // the longest word looked at whole, in units, on each side of a letter
  LITTLE = 192,    // so much is measured at first, for the lines in it: a text may be cut after two
  STRETCH = 768,   // and so much later
  LIGATURE = 8,    // the longest whose letters are looked at one by one, in units
  CHUNK = 1024,    // so much is looked through at once for places to break
  MARGIN = 160,    // and this much on each side, which may change what is found there
  // More marks of a unit, beside system.h's.
  LEARNED = 32,    // breaks were looked for here
  WHOLE = 64,      // a line up to its newline begins here, and its glyphs are in `whole`
};

// For tests (text.h, `vtext_shape_anew`).
extern bool vb_anew;

// The text while it is broken into lines.
typedef struct breaker {
  vtext_layout *layout;
  vtext_text *text;  // NULL until something must be shaped
  const vtext_source *source;
  const uint16_t *u;
  int32_t length;
  uint8_t *marks;   // of all graphemes; and of places to break, from the start of the line up to the newline to `known`
  int32_t line, after, known;  // `after`: where the next such line starts
  double width;     // UNLIMITED: no limit
  bool sparing;     // few lines may be all there are: a long text isn't shaped whole
  bool keeps;       // all glyphs are wanted again
  // The glyphs of whole lines up to their newlines, and the index of the first one of what begins at each unit, or -1.
  vtext_glyphs whole;
  int32_t *at;
  bool hyphenates;  // by the language's rules
  // How wide what begins at each unit from `from` to `to` is.
  float *wide;
  int32_t from, to, stretch;
  // Where the word from `first` to `past` may get a hyphen.
  uint8_t hyphens[WORD * 2 + 1];
  int32_t first, past;
} breaker;

static inline int32_t least_of(int32_t a, int32_t b) { return a < b ? a : b; }
static inline int32_t most_of(int32_t a, int32_t b) { return a > b ? a : b; }

static inline bool begins(const breaker *b, int32_t i) { return b->marks[i] & VTEXT_GRAPHEME; }

static inline void drop(vtext_layout *l, int32_t glyphs) { l->glyphs.count = glyphs; }

static inline bool is_whole(const breaker *b) { return b->marks[b->line] & WHOLE; }
static inline bool measured(const breaker *b, int32_t at) { return at >= b->from && at < b->to; }

// How wide what begins at the unit `at` is, which is `measured`.
static inline double wide_at(const breaker *b, int32_t at) {
  if (!is_whole(b)) return (double)b->wide[at - b->from];
  double x = 0;
  for (int32_t g = b->at[at]; g >= 0 && g < b->whole.count && b->whole.all[g].cluster == at; g++) {
    x += (double)b->whole.all[g].advance;
  }
  return x;
}

// White space a line may end after, which the next can't start with. No-break spaces aren't.
static inline bool parts_words(uint16_t c) { return vtext_is_space(c) && c != 0xA0 && c != 0x2007 && c != 0x202F; }

// Alphabets have words to hyphenate; ideographs don't, and go on without a space for pages.
static inline bool in_word(uint16_t c) { return c < 0x2E80 && vtext_is_letter(c); }

// glyphs.c

// Drops the glyphs from `before` up to `from` only: those after them take their place.
void vb_replace(vtext_layout *l, int32_t before, int32_t from);

// A line of the glyphs added since there were `before`.
void vb_add_line(vtext_layout *l, int32_t before, vtext_line r);

// A line that ends or begins at `i` has the letters there that the whole text has.
bool vb_is_apart(const breaker *b, int32_t i);

// Adds the glyphs of the text from `start` to `end` out of `whole`, if they are the same in a line of their own.
bool vb_slice(breaker *b, int32_t start, int32_t end);

// Adds the glyphs of the text from `start` to `end` shaped by themselves, then those of `mark`, which looks like the unit
// `like`, unless it is 0.
void vb_shape(breaker *b, int32_t start, int32_t end, uint16_t mark, int32_t like);

// The width of the glyphs since there were `before`: of the text up to `seen`, to the bit what src/compose.velt `#reached`
// finds.
double vb_width_to(const breaker *b, int32_t before, int32_t seen);

// Adds the glyphs of the text from `start` to `end`, then those of `mark` unless it is 0, and gives their width up to `seen` without
// the white space it ends with.
double vb_put(breaker *b, int32_t start, int32_t end, uint16_t mark, int32_t like, int32_t seen);

// Measures `least` units from `start` or more, if there are as many up to `after`: all, unless that may be in vain. Their
// glyphs are added; gives their width.
double vb_measure(breaker *b, int32_t start, int32_t after, int32_t least);

// Puts all from `start`, where a line up to a newline begins, to `after`; gives its width.
double vb_put_all(breaker *b, int32_t start, int32_t after);

// places.c

// The end of the grapheme at `i`, and the start of the one before, `least` at the least.
int32_t vb_grapheme_end(const breaker *b, int32_t i);
int32_t vb_grapheme_before(const breaker *b, int32_t i, int32_t least);

// Where the line that starts at `start` stops: `*stop` at its newline, the result after it.
int32_t vb_newline_after(breaker *b, int32_t start, int32_t *stop);

// A line may end at `at`, with the white space it ends in, up to the newline that ends at `after`. Only this says so, for
// lines and for `vb_min_width`: systems differ a little beside spaces.
bool vb_ends_at(breaker *b, int32_t at, int32_t after);

// A line's end with the white space after it: it hangs over the edge, so it always has room.
int32_t vb_hung(const breaker *b, int32_t end, int32_t stop, int32_t after);

// The word the letter at `at` is in.
void vb_word_at(const breaker *b, int32_t at, int32_t start, int32_t stop, int32_t *first, int32_t *past);

// The last place before `at` where the word `first` to `past` may be hyphenated, or -1.
int32_t vb_hyphen_before(breaker *b, int32_t at, int32_t first, int32_t past);

// lines.c

// Puts all lines into the layout; gives 0.
double vb_break_lines(breaker *b, vtext_options o);

// How wide the widest part is that no line breaks.
double vb_min_width(breaker *b, vtext_options o);

#endif
