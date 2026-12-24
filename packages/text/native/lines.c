// text.h's layouts, whatever the OS: where lines end, what fits into one, hyphens and "…".
//
// The glyphs' own sum, added up as src/compose.velt does it, decides what fits. So a line's width is one number, the same
// for the check and for the caller, and a text laid out at the width it came to gives the same lines.
//
// A text is shaped once, up to each newline (`whole`), and its lines are cut out of that where their ends change no letter
// (`slice`): after white space, and between ideographs. Only the others are shaped by themselves: letters join, ligatures
// are parted, and what has two directions is in another order. A `vtext_kept` holds all that for the next question.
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
// A place for a "…" or a hyphen is looked for in this much more than there is: a letter may come closer to it than to what
// follows it in the text.
static const double SLACK = 1;
// So much nearer to a letter than it is wide a "…" may come, in ems.
static const double KERNING = 0.25;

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
static bool anew;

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

static int32_t least_of(int32_t a, int32_t b) { return a < b ? a : b; }
static int32_t most_of(int32_t a, int32_t b) { return a > b ? a : b; }

static bool begins(const breaker *b, int32_t i) { return b->marks[i] & VTEXT_GRAPHEME; }

// The end of the grapheme at `i`, and the start of the one before, `least` at the least.
static int32_t grapheme_end(const breaker *b, int32_t i) {
  do i++;
  while (i < b->length && !begins(b, i));
  return least_of(i, b->length);
}

static int32_t grapheme_before(const breaker *b, int32_t i, int32_t least) {
  do i--;
  while (i > least && !begins(b, i));
  return most_of(i, least);
}

// Where the line that starts at `start` stops: `*stop` at its newline, the result after it.
static int32_t newline_after(breaker *b, int32_t start, int32_t *stop) {
  const uint16_t *u = b->u;
  int32_t i = start;
  while (i < b->length && !vtext_ends_line(u[i])) i++;
  *stop = i;
  b->line = b->known = start;
  b->after = i + 1 < b->length && u[i] == '\r' && u[i + 1] == '\n' ? i + 2 : i < b->length ? i + 1 : i;
  if (b->marks[start] & WHOLE) {
    b->from = start;
    b->to = b->after;
  }
  return b->after;
}

// Glyphs and lines of the result.

vtext_shaped *vtext_more(vtext_glyphs *into, int32_t count) {
  if (into->count + count > into->room) {
    into->room = (into->count + count) * 2;
    into->all = realloc(into->all, (size_t)into->room * sizeof *into->all);
  }
  vtext_shaped *added = into->all + into->count;
  if (count > 0) memset(added, 0, (size_t)count * sizeof *added);
  into->count += count;
  return added;
}

static void drop(vtext_layout *l, int32_t glyphs) { l->glyphs.count = glyphs; }

// Drops the glyphs from `before` up to `from` only: those after them take their place.
static void replace(vtext_layout *l, int32_t before, int32_t from) {
  vtext_glyphs *g = &l->glyphs;
  memmove(g->all + before, g->all + from, (size_t)(g->count - from) * sizeof *g->all);
  g->count -= from - before;
}

static bool is_whole(const breaker *b) { return b->marks[b->line] & WHOLE; }

// Keeps the glyphs from `before` on, which are those of all the line up to its newline.
static void keep_whole(breaker *b, int32_t before) {
  int32_t count = b->layout->glyphs.count - before, first = b->whole.count;
  if (!b->at) {
    b->at = malloc((size_t)b->length * sizeof *b->at);
    for (int32_t i = 0; i < b->length; i++) b->at[i] = -1;
  }
  vtext_shaped *all = vtext_more(&b->whole, count);
  if (count > 0) memcpy(all, b->layout->glyphs.all + before, (size_t)count * sizeof *all);
  for (int32_t i = 0; i < count; i++) {
    int32_t c = all[i].cluster;
    if (c >= b->line && c < b->after && b->at[c] < 0) b->at[c] = first + i;
  }
  b->marks[b->line] |= WHOLE;
}

// White space a line may end after, which the next can't start with. No-break spaces aren't.
static bool parts_words(uint16_t c) { return vtext_is_space(c) && c != 0xA0 && c != 0x2007 && c != 0x202F; }

static bool is_ideograph(uint16_t c) { return c >= 0x3000 && c < 0xA000; }

// No letter before `i` joins the one there.
static bool parts_letters(const uint16_t *u, int32_t i) {
  return parts_words(u[i - 1]) || (is_ideograph(u[i - 1]) && is_ideograph(u[i]));
}

// Lines can be cut out of the text from `start` to `end`, wherever they are to end. Without that it isn't worth shaping
// whole; and a system may take long over a row of thousands that belong together (CoreText: flags).
static bool has_places(const uint16_t *u, int32_t start, int32_t end) {
  for (int32_t i = start + 1, last = start; i < end; i++) {
    if (parts_letters(u, i)) last = i;
    else if (i - last > STRETCH) return false;
  }
  return true;
}

// A line that ends or begins at `i` has the letters there that the whole text has.
static bool is_apart(const breaker *b, int32_t i) {
  if (i == b->line || i == b->after) return true;
  // (Without a glyph of its own it may be the rest of a ligature.)
  return begins(b, i) && b->at[i] >= 0 && parts_letters(b->u, i);
}

// Adds the glyphs of the text from `start` to `end` out of `whole`, if they are the same in a line of their own.
static bool slice(breaker *b, int32_t start, int32_t end) {
  if (anew || start >= end || !is_whole(b) || !is_apart(b, start) || !is_apart(b, end)) return false;
  bool all = start == b->line && end == b->after;
  const vtext_paragraph *p = vtext_paragraph_at(b->source, start);
  if (!all && p->marked) return false;
  int32_t first = INT32_MAX, past = 0, count = 0;
  for (int32_t i = start; i < end; i++) {
    // A tab is as wide as it must be where it is.
    if (!all && b->u[i] == '\t') return false;
    int32_t g = b->at[i];
    if (g < 0) continue;
    first = least_of(first, g);
    for (; g < b->whole.count && b->whole.all[g].cluster == i; g++, count++) {
      // What reads the other way than its paragraph lies elsewhere in another line.
      if (!all && ((b->whole.all[g].flags & VTEXT_RTL) != 0) != p->rtl) return false;
    }
    past = most_of(past, g);
  }
  if (count == 0 || past - first != count) return false;
  memcpy(vtext_more(&b->layout->glyphs, count), b->whole.all + first, (size_t)count * sizeof *b->whole.all);
  return true;
}

static void shape(breaker *b, int32_t start, int32_t end, uint16_t mark, int32_t like) {
  if (!b->text) b->text = vtext_open(b->source);
  vtext_shape(b->text, start, end, mark, like, &b->layout->glyphs);
}

// The width of the glyphs since there were `before`: of the text up to `seen`, to the bit what src/compose.velt `#reached`
// finds.
static double width_to(const breaker *b, int32_t before, int32_t seen) {
  const vtext_glyphs *g = &b->layout->glyphs;
  double left = INFINITY, right = -INFINITY, pen = 0;
  for (int32_t i = before; i < g->count; i++) {
    double next = pen + (double)g->all[i].advance;
    if (g->all[i].cluster < seen) {
      left = fmin(left, pen);
      right = fmax(right, next);
    }
    pen = next;
  }
  return left < right ? right - left : 0;
}

// The same without the white space that the text from `start` to `seen` ends with.
static double width_of(const breaker *b, int32_t before, int32_t start, int32_t seen) {
  while (seen > start && vtext_is_space(b->u[seen - 1])) seen--;
  return width_to(b, before, seen);
}

// Adds the glyphs of the text from `start` to `end`, then those of `mark` unless it is 0, and gives their `width_of`.
static double put(breaker *b, int32_t start, int32_t end, uint16_t mark, int32_t like, int32_t seen) {
  int32_t before = b->layout->glyphs.count;
  if (mark || !slice(b, start, end)) shape(b, start, end, mark, like);
  return width_of(b, before, start, seen);
}

// A line of the glyphs added since there were `before`.
static void add_line(vtext_layout *l, int32_t before, vtext_line r) {
  r.glyphs = l->glyphs.count - before;
  if (l->line_count == l->line_room) {
    l->line_room = l->line_room ? l->line_room * 2 : 4;
    l->lines = realloc(l->lines, (size_t)l->line_room * sizeof *l->lines);
  }
  l->lines[l->line_count++] = r;
}

// Paragraphs and their directions.

static vtext_paragraph *paragraphs_of(const uint16_t *u, int32_t length, int32_t direction, int32_t *count) {
  vtext_paragraph *all = NULL;
  int32_t room = 0;
  for (int32_t start = 0; start < length;) {
    vtext_paragraph p = {.start = start, .end = start, .rtl = direction == VTEXT_RIGHT_TO_LEFT};
    bool simple = true;
    while (p.end < length) {
      uint16_t c = u[p.end++];
      if (c >= 0x590) simple = false;
      if ((c >= 0x202A && c <= 0x202E) || (c >= 0x2066 && c <= 0x2069)) p.marked = true;
      if (!vtext_ends_paragraph(c)) continue;
      if (c == '\r' && p.end < length && u[p.end] == '\n') p.end++;
      break;
    }
    if (direction == VTEXT_AUTO && !simple) p.rtl = vtext_reads_rtl(u + start, p.end - start);
    if (*count == room) {
      room = room ? room * 2 : 8;
      all = realloc(all, (size_t)room * sizeof p);
    }
    all[(*count)++] = p;
    start = p.end;
  }
  return all;
}

// Where lines may end.

// Looks for places to break from `known` on, always in the same stretches of the text, however wide the lines are.
static void learn(breaker *b, int32_t after) {
  if (b->marks[b->known] & LEARNED) {
    while (b->known < after && b->marks[b->known] & LEARNED) b->known++;
    return;
  }
  int32_t from = most_of(b->line, b->known - MARGIN), to = b->known;
  while (from > b->line && !begins(b, from)) from--;
  to = after - to > CHUNK + MARGIN ? to + CHUNK + MARGIN : after;
  while (to < after && !begins(b, to)) to++;
  int32_t past = to < after ? to - MARGIN : after;
  uint8_t *found = calloc((size_t)(to - from) + 1, 1);
  vtext_marks(b->u + from, to - from, b->source->language, VTEXT_BREAK, found);
  for (int32_t i = b->known; i < past; i++) b->marks[i] |= (found[i - from] & VTEXT_BREAK) | LEARNED;
  free(found);
  b->known = past;
}

// A line may end at `at`, with the white space it ends in, up to the newline that ends at `after`. Only this says so, for
// lines and for `min_width`: systems differ a little beside spaces.
static bool ends_at(breaker *b, int32_t at, int32_t after) {
  if (parts_words(b->u[at]) || !begins(b, at)) return false;
  if (parts_words(b->u[at - 1])) return true;
  while (at >= b->known && b->known < after) learn(b, after);
  return b->marks[at] & VTEXT_BREAK;
}

// A line's end with the white space after it: it hangs over the edge, so it always has room.
static int32_t hung(const breaker *b, int32_t end, int32_t stop, int32_t after) {
  while (end < stop && parts_words(b->u[end]) && begins(b, end + 1)) end++;
  return end < stop ? end : after;
}

// Measures `least` units from `start` or more, if there are as many up to `after`: all, unless that may be in vain. Their
// glyphs are added; gives their width.
static double measure(breaker *b, int32_t start, int32_t after, int32_t least) {
  bool all = !anew && start == b->line &&
             (after - start <= LITTLE || (!b->sparing && has_places(b->u, start, after)));
  int32_t size = all ? after - start : most_of(b->stretch, least);
  if (!all) b->stretch = least_of(b->stretch * 2, STRETCH);
  int32_t to = after - start > size ? start + size : after, before = b->layout->glyphs.count;
  while (to < after && !begins(b, to)) to++;
  double width = put(b, start, to, 0, 0, to);
  b->from = start;
  b->to = to;
  // (What fits as it is needn't be cut.)
  if (all && (b->keeps || !(width <= b->width))) {
    keep_whole(b, before);
    return width;
  }
  b->wide = realloc(b->wide, (size_t)(to - start) * sizeof *b->wide);
  memset(b->wide, 0, (size_t)(to - start) * sizeof *b->wide);
  for (int32_t i = before; i < b->layout->glyphs.count; i++) {
    const vtext_shaped *g = &b->layout->glyphs.all[i];
    if (g->cluster >= start && g->cluster < to) b->wide[g->cluster - start] += g->advance;
  }
  return width;
}

static bool measured(const breaker *b, int32_t at) { return at >= b->from && at < b->to; }

// How wide what begins at the unit `at` is, which is `measured`.
static double wide_at(const breaker *b, int32_t at) {
  if (!is_whole(b)) return (double)b->wide[at - b->from];
  double x = 0;
  for (int32_t g = b->at[at]; g >= 0 && g < b->whole.count && b->whole.all[g].cluster == at; g++) {
    x += (double)b->whole.all[g].advance;
  }
  return x;
}

// Puts all from `start`, where a line up to a newline begins, to `after`; gives its width.
static double put_all(breaker *b, int32_t start, int32_t after) {
  return anew || measured(b, start) ? put(b, start, after, 0, 0, after) : measure(b, start, after, 0);
}

// About where a line at most `width` wide ends: at a break of the text's, else (`letters`: always) after the last grapheme
// that fits, but after one at least. `after` when all fits up to the newline at `stop`. About, because letters may be a
// little wider or narrower at a line's end than in the text.
static int32_t guess(breaker *b, int32_t start, int32_t stop, int32_t after, double width, bool letters) {
  double x = 0;
  int32_t i = start;
  for (; i < stop; i++) {
    if (!measured(b, i)) {
      int32_t before = b->layout->glyphs.count;
      measure(b, start, after, (i - start) * 2);
      drop(b->layout, before);
    }
    if (b->u[i] == '\t') x = (floor(x / b->source->tab) + 1) * b->source->tab;
    else x += wide_at(b, i);
    if (x > width && !vtext_is_space(b->u[i])) break;
  }
  if (i == stop) return after;
  if (!letters) {
    for (int32_t at = i; at > start; at--) {
      if (ends_at(b, at, after)) return at;
    }
  }
  if (!begins(b, i)) i = grapheme_before(b, i, start);
  return hung(b, i > start ? i : grapheme_end(b, start), stop, after);
}

// A letter that is as wide wherever it is, but for a hair (kerning): no Arabic, say, whose letters end otherwise than they
// go on.
static bool is_steady(uint16_t c) { return (c >= 0x20 && c < 0x300) || (c >= 0x3000 && c < 0xA000); }

// A line from `start` to `end` with `more` points after it is too wide by more than `hair` ems, by what was measured: it
// needn't be shaped to know.
static bool too_wide(const breaker *b, int32_t start, int32_t end, double more, double hair) {
  while (end > start && vtext_is_space(b->u[end - 1])) end--;
  if (start < b->from || end > b->to) return false;
  double x = 0;
  for (int32_t i = start; i < end; i++) {
    if (!is_steady(b->u[i])) return false;
    x += wide_at(b, i);
  }
  return x + more > b->width + hair * (double)b->source->runs[vtext_run_at(b->source, end - 1)].size;
}

// Breaking.

static vtext_line line_of(const breaker *b, int32_t start, int32_t end, int32_t next, int32_t cut) {
  int32_t flags = vtext_paragraph_at(b->source, start)->rtl ? VTEXT_RTL : 0;
  return (vtext_line){.start = start, .end = end, .next = next, .cut = cut, .flags = flags};
}

// Alphabets have words to hyphenate; ideographs don't, and go on without a space for pages.
static bool in_word(uint16_t c) { return c < 0x2E80 && vtext_is_letter(c); }

// The word the letter at `at` is in.
static void word_at(const breaker *b, int32_t at, int32_t start, int32_t stop, int32_t *first, int32_t *past) {
  *first = *past = at;
  while (*first > start && at - *first < WORD && in_word(b->u[*first - 1])) --*first;
  while (*past < stop && *past - at < WORD && in_word(b->u[*past])) ++*past;
}

// The last place before `at` where the word `first` to `past` may be hyphenated, or -1.
static int32_t hyphen_before(breaker *b, int32_t at, int32_t first, int32_t past) {
  if (at <= first || at >= past) return -1;
  if (b->first != first || b->past != past) {
    memset(b->hyphens, 0, sizeof b->hyphens);
    vtext_marks(b->u + first, past - first, b->source->language, VTEXT_HYPHEN, b->hyphens);
    b->first = first;
    b->past = past;
  }
  for (int32_t k = at - 1; k > first; k--) {
    if (b->hyphens[k - first] & VTEXT_HYPHEN) return k;
  }
  return -1;
}

// Puts the line from `start` that ends in a hyphen inside the word that a line up to `end` breaks before, or in. Gives its
// end, or -1, with nothing put, when the word has no place for it.
static int32_t put_hyphenated(breaker *b, int32_t start, int32_t end, int32_t stop, int32_t after) {
  if (end >= stop) return -1;
  // Else the line ends there only because the word is wider than it.
  bool whole = ends_at(b, end, after);
  int32_t begin = vtext_paragraph_at(b->source, start)->start, before = b->layout->glyphs.count;
  int32_t most = guess(b, start, stop, after, b->width + SLACK, true) + 1;
  int32_t at = end;
  if (whole && !in_word(b->u[at])) return -1;
  for (;;) {
    // A part too wide for the line may end in signs, or hold several words.
    while (at > start && !in_word(b->u[at])) at--;
    int32_t first, past;
    word_at(b, at, begin, stop, &first, &past);
    for (int32_t k = hyphen_before(b, least_of(most, past - 1), first, past); k > (whole ? end : start);
         k = hyphen_before(b, k, first, past)) {
      double width = put(b, start, k, '-', k - 1, k);
      if (width <= b->width) return k;
      drop(b->layout, before);
    }
    if (whole || first <= start) return -1;
    at = first - 1;
  }
}

// Puts the line from `start` to `end`, with a hyphen after a soft one; gives its width.
static double put_plain(breaker *b, int32_t start, int32_t end, int32_t stop) {
  bool soft = end < stop && b->u[end - 1] == 0xAD;
  return soft ? put(b, start, end - 1, '-', end - 1, end) : put(b, start, end, 0, 0, end);
}

// The next place after `end` where the line may end; `end` when there is none near.
static int32_t next_end(breaker *b, int32_t end, int32_t stop, int32_t after) {
  for (int32_t at = end + 1; at - end <= WORD * 4; at++) {
    if (at >= stop) return after;
    if (ends_at(b, at, after)) return at;
  }
  return end;
}

// Makes the line from `start`, put up to `end`, which fits, longer for as long as it does: by whole parts, or by graphemes
// when it ends inside a word. Gives its end.
static int32_t grow(breaker *b, int32_t before, int32_t start, int32_t end, int32_t stop, int32_t after) {
  for (bool letters = false; end < stop;) {
    int32_t next = letters ? hung(b, grapheme_end(b, end), stop, after) : next_end(b, end, stop, after);
    if (next != end && !too_wide(b, start, next, 0, 1)) {
      int32_t had = b->layout->glyphs.count;
      if (put_plain(b, start, next, stop) <= b->width) {
        replace(b->layout, before, had);
        end = next;
        continue;
      }
      drop(b->layout, had);
    }
    if (letters || ends_at(b, end, after)) break;
    letters = true;
  }
  return end;
}

// Puts the longest line from `start` that fits, up to its newline at `stop`; gives its end (`after`, when it goes that far).
static int32_t put_longest(breaker *b, int32_t start, int32_t stop, int32_t after) {
  int32_t before = b->layout->glyphs.count;
  if (!measured(b, start)) {
    // Most texts are one line, and have it with this.
    if (measure(b, start, after, 0) <= b->width && b->to == after) return after;
    drop(b->layout, before);
  }
  int32_t end = guess(b, start, stop, after, b->width, false);
  if (put_plain(b, start, end, stop) <= b->width) return grow(b, before, start, end, stop, after);
  for (int32_t at = least_of(end, stop) - 1; at > start; at--) {
    if (!ends_at(b, at, after)) continue;
    drop(b->layout, before);
    if (put_plain(b, start, at, stop) <= b->width) return at;
  }
  // A word wider than the line: as many graphemes as fit, one at least.
  int32_t one = grapheme_end(b, start);
  for (end = guess(b, start, stop, after, b->width, true);; end = grapheme_before(b, least_of(end, stop), start)) {
    if (end <= one) end = hung(b, one, stop, after);
    drop(b->layout, before);
    if (put_plain(b, start, end, stop) <= b->width) return grow(b, before, start, end, stop, after);
    if (end <= hung(b, one, stop, after)) return end;
  }
}

// The same, with the word after it hyphenated if that makes the line longer.
static int32_t put_wrapped(breaker *b, int32_t start, int32_t stop, int32_t after) {
  int32_t before = b->layout->glyphs.count, end = put_longest(b, start, stop, after);
  if (!b->hyphenates || end >= stop || b->u[end - 1] == 0xAD) return end;
  drop(b->layout, before);
  int32_t hyphen = put_hyphenated(b, start, end, stop, after);
  if (hyphen >= 0) return hyphen;
  put_plain(b, start, end, stop);
  return end;
}

static const uint16_t DOTS = 0x2026;

// How wide a "…" is that looks like the unit `like`. Kept for all texts: one is asked for with each that is cut.
static double dots_width(breaker *b, int32_t like) {
  static struct {
    vtext_run run;
    char language[16];
    double width;  // 0: none yet
  } known[64];
  const vtext_run *run = &b->source->runs[vtext_run_at(b->source, like)];
  const char *language = b->source->language;
  uint32_t hash = (uint32_t)run->face * 31 + (uint32_t)(run->size * 8);
  bool keeps = !anew && strlen(language) < sizeof known->language;
  size_t i = hash % 64;
  if (keeps && known[i].width > 0 && known[i].run.face == run->face && known[i].run.size == run->size &&
      known[i].run.spacing == run->spacing && !strcmp(known[i].language, language)) {
    return known[i].width;
  }
  int32_t before = b->layout->glyphs.count;
  shape(b, like, like, DOTS, like);
  double width = width_to(b, before, like + 1);
  drop(b->layout, before);
  if (keeps) {
    known[i].run = *run;
    known[i].width = width;
    memcpy(known[i].language, language, strlen(language) + 1);
  }
  return width;
}

// Puts the line from `start` to `cut` with a "…" after it; gives its width. Only its last word is shaped with the "…", where
// what is before that is the same as in the text. The "…" stands at `cut`, which may be white space that the text ends with:
// it counts there, too.
static double put_cut(breaker *b, int32_t start, int32_t cut, int32_t end) {
  int32_t before = b->layout->glyphs.count, word = cut;
  if (is_whole(b) && !vtext_paragraph_at(b->source, start)->rtl) {
    while (word > start && !is_apart(b, word)) word--;
    if (word > start && slice(b, start, word)) {
      int32_t i = b->layout->glyphs.count;
      shape(b, word, cut, DOTS, cut);
      while (i < b->layout->glyphs.count && !(b->layout->glyphs.all[i].flags & VTEXT_RTL)) i++;
      if (i == b->layout->glyphs.count) return width_to(b, before, end);
      drop(b->layout, before);
    }
  }
  shape(b, start, cut, DOTS, cut);
  return width_to(b, before, end);
}

// Adds the line from `start` that ends in "…", for all from there to `end` that doesn't fit before it; `most`: the "…" is
// there or before.
static void add_cut_line(breaker *b, int32_t start, int32_t most, int32_t stop, int32_t after, int32_t end,
                         int32_t next) {
  int32_t before = b->layout->glyphs.count, cut = most;
  bool limited = b->width < UNLIMITED;
  if (limited) {
    // More than fits; then less until it does. The "…" is of the font where it stands.
    cut = least_of(most, guess(b, start, stop, after, b->width + SLACK, true));
    for (int32_t from = b->length;;) {
      int32_t like = least_of(cut, least_of(from, b->length) - 1);
      double mark = dots_width(b, like);
      cut = least_of(cut, guess(b, start, stop, after, fmax(0, b->width + SLACK - mark / 2), true));
      from = b->source->run_starts[vtext_run_at(b->source, like)];
      if (cut >= from || from <= start) break;
      cut = from; // a font before it may have a narrower one, with room for more
    }
    // A ligature's first letter has the width of all of it: its others may fit where it doesn't as a whole.
    int32_t past = cut < most ? grapheme_end(b, cut) : most, letter = past;
    while (past < most && past - cut < LIGATURE && measured(b, past) && wide_at(b, past) == 0) {
      past = grapheme_end(b, past);
    }
    if (past > letter) cut = least_of(past, most);
  }
  for (;;) {
    while (cut > start && vtext_is_space(b->u[cut - 1]) && begins(b, cut - 1)) cut--;
    // (Not inside a ligature, all of whose width counts for its first letter.)
    bool known = !anew && limited && cut > start && cut < most && measured(b, cut) && wide_at(b, cut) > 0;
    if (!known || !too_wide(b, start, cut, dots_width(b, cut), KERNING)) {
      double width = put_cut(b, start, cut, end);
      if (cut == start || width <= b->width) break;
      drop(b->layout, before);
    }
    cut = grapheme_before(b, cut, start);
  }
  add_line(b->layout, before, line_of(b, start, end, next, cut));
}

static double break_lines(breaker *b, vtext_options o) {
  vtext_layout *l = b->layout;
  int32_t length = b->length, seen = length;
  // A "…" stands for text that would be seen.
  while (seen > 0 && vtext_is_space(b->u[seen - 1])) seen--;
  for (int32_t start = 0, stop; start < length;) {
    // [start, stop) is up to the next newline, which ends at `after`.
    int32_t after = newline_after(b, start, &stop);
    while (start < after) {
      bool last = o.max_lines > 0 && l->line_count + 1 >= o.max_lines;
      int32_t before = l->glyphs.count, next = after;
      bool wide = false;
      if (stop == start) {
        put(b, start, after, 0, 0, stop);
      } else if (o.wrap) {
        next = put_wrapped(b, start, stop, after);
      } else {
        double width = put_all(b, start, after);
        wide = o.max_lines > 0 && width > b->width;
      }
      bool more = last && next < seen;
      if (wide || more) {
        drop(l, before);
        int32_t most = more ? stop : grapheme_before(b, stop, start);
        add_cut_line(b, start, most, stop, after, last ? length : stop, last ? length : after);
        next = after;
      } else {
        add_line(l, before, line_of(b, start, least_of(next, stop), next, -1));
      }
      if (last) return 0;
      start = next;
    }
  }
  if (o.last_line && vtext_ends_line(b->u[length - 1])) {
    int32_t flags = o.direction == VTEXT_RIGHT_TO_LEFT ? VTEXT_RTL : 0;
    add_line(l, l->glyphs.count,
             (vtext_line){.start = length, .end = length, .next = length, .cut = -1, .flags = flags});
  }
  return 0;
}

// The end of the part from `from` that no line breaks.
static int32_t part_end(breaker *b, int32_t from, int32_t stop, int32_t after) {
  for (int32_t at = from + 1; at < stop; at++) {
    if (ends_at(b, at, after)) return at;
  }
  return after;
}

// The widest of the parts of [`start`, `end`), a part no line breaks but with a hyphen.
static double part_width(breaker *b, int32_t start, int32_t end, int32_t stop) {
  double widest = 0;
  int32_t from = start;
  for (int32_t at = start; b->hyphenates && at < end; at++) {
    if (!in_word(b->u[at])) continue;
    int32_t first, past;
    word_at(b, at, start, end, &first, &past);
    for (int32_t k = first + 1; k < past; k++) {
      if (hyphen_before(b, least_of(k + 1, past - 1), first, past) != k) continue;
      widest = fmax(widest, put(b, from, k, '-', k - 1, k));
      from = k;
    }
    at = past;
  }
  widest = fmax(widest, put_plain(b, from, end, stop));
  drop(b->layout, 0);
  return widest;
}

static double min_width(breaker *b, vtext_options o) {
  double widest = 0;
  b->keeps = true;
  b->sparing = false;
  for (int32_t start = 0, stop, after; start < b->length; start = after) {
    after = newline_after(b, start, &stop);
    if (stop > start && !measured(b, start)) {
      put_all(b, start, after);
      drop(b->layout, 0);
    }
    for (int32_t from = start, end; from < stop; from = end) {
      end = o.wrap ? part_end(b, from, stop, after) : after;
      widest = fmax(widest, part_width(b, from, end, stop));
    }
  }
  return widest;
}

// A text with all that the breaker needs of it.
struct vtext_kept {
  breaker b;
  vtext_source source;
  uint16_t *u;
  vtext_run *runs;
  int32_t *starts;
  vtext_paragraph *paragraphs;
  char *language;
};

// Makes `k`, which is all 0, ready for the text. Common code is let in (`vtext_lock`).
static void open_kept(vtext_kept *k, const char *text, int64_t bytes, const vtext_run *runs, int32_t count,
                      const char *language, vtext_options o) {
  int32_t length, paragraph_count = 0;
  uint16_t *u = k->u = vtext_utf16(text, bytes, &length);
  k->b.length = length;
  if (!length) return;
  if (o.hyphens == VTEXT_HYPHENS_NONE) {
    // A word joiner instead: as long, shows as little, and nothing breaks at it.
    for (int32_t i = 0; i < length; i++) u[i] = u[i] == 0xAD ? 0x2060 : u[i];
  }
  k->runs = malloc((size_t)count * sizeof *k->runs);
  k->starts = malloc((size_t)count * sizeof *k->starts);
  for (int32_t i = 0, at = 0; i < count; at += runs[i++].length) {
    k->starts[i] = at;
    k->runs[i] = runs[i];
    k->runs[i].size = (float)vtext_sane((double)runs[i].size);
  }
  size_t named = strlen(language) + 1;
  k->language = memcpy(malloc(named), language, named);
  k->paragraphs = paragraphs_of(u, length, o.direction, &paragraph_count);
  k->source = (vtext_source){.units = u,
                             .length = length,
                             .runs = k->runs,
                             .run_starts = k->starts,
                             .run_count = count,
                             .paragraphs = k->paragraphs,
                             .paragraph_count = paragraph_count,
                             .language = k->language,
                             .tab = o.tab > 0 ? o.tab : 1};
  k->b.source = &k->source;
  k->b.u = u;
  k->b.marks = vtext_marked(u, length, VTEXT_GRAPHEME);
  k->b.hyphenates = o.hyphens == VTEXT_HYPHENS_AUTO && language[0] && vtext_hyphenates(language);
}

// Puts the lines into `l`, or gives the width that `work` does.
static double ask(vtext_kept *k, vtext_layout *l, vtext_options o, double (*work)(breaker *, vtext_options)) {
  breaker *b = &k->b;
  b->layout = l;
  b->width = o.width > 0 ? o.width : UNLIMITED;
  b->sparing = o.wrap && o.max_lines > 0 && b->width < UNLIMITED;
  b->stretch = LITTLE;
  b->from = b->to = 0;
  if (b->length) return work(b, o);
  if (work == break_lines) {
    add_line(l, 0, (vtext_line){.cut = -1, .flags = o.direction == VTEXT_RIGHT_TO_LEFT ? VTEXT_RTL : 0});
  }
  return 0;
}

// Lets go of what is of use for one question only.
static void rest(vtext_kept *k) {
  breaker *b = &k->b;
  if (b->text) vtext_close(b->text);
  free(b->wide);
  b->text = NULL;
  b->wide = NULL;
  b->layout = NULL;
}

static void close_kept(vtext_kept *k) {
  rest(k);
  free(k->b.marks);
  free(k->b.whole.all);
  free(k->b.at);
  free(k->paragraphs);
  free(k->language);
  free(k->starts);
  free(k->runs);
  free(k->u);
}

vtext_layout *vtext_layout_new(const char *text, int64_t bytes, const vtext_run *runs, int32_t count,
                               const char *language, vtext_options o) {
  vtext_layout *l = calloc(1, sizeof *l);
  vtext_kept k = {0};
  vtext_lock();
  open_kept(&k, text, bytes, runs, count, language, o);
  ask(&k, l, o, break_lines);
  close_kept(&k);
  vtext_unlock();
  return l;
}

double vtext_min_width(const char *text, int64_t bytes, const vtext_run *runs, int32_t count,
                       const char *language, vtext_options o) {
  vtext_layout l = {0};
  vtext_kept k = {0};
  vtext_lock();
  open_kept(&k, text, bytes, runs, count, language, o);
  double width = ask(&k, &l, o, min_width);
  close_kept(&k);
  vtext_unlock();
  free(l.glyphs.all);
  return width;
}

vtext_kept *vtext_keep(const char *text, int64_t bytes, const vtext_run *runs, int32_t count, const char *language,
                       vtext_options o) {
  vtext_kept *k = calloc(1, sizeof *k);
  vtext_lock();
  open_kept(k, text, bytes, runs, count, language, o);
  vtext_unlock();
  k->b.keeps = true;
  return k;
}

// Asks a text that stays: with no more room in its lists than they need.
static double ask_again(vtext_kept *k, vtext_layout *l, vtext_options o, double (*work)(breaker *, vtext_options)) {
  vtext_lock();
  double width = ask(k, l, o, work);
  rest(k);
  vtext_unlock();
  vtext_glyphs *g = &k->b.whole;
  if (g->room > g->count && g->count > 0) {
    g->all = realloc(g->all, (size_t)g->count * sizeof *g->all);
    g->room = g->count;
  }
  return width;
}

vtext_layout *vtext_kept_lines(vtext_kept *k, vtext_options o) {
  vtext_layout *l = calloc(1, sizeof *l);
  ask_again(k, l, o, break_lines);
  return l;
}

double vtext_kept_narrowest(vtext_kept *k, vtext_options o) {
  vtext_layout l = {0};
  double width = ask_again(k, &l, o, min_width);
  free(l.glyphs.all);
  return width;
}

int64_t vtext_kept_bytes(const vtext_kept *k) {
  const breaker *b = &k->b;
  int64_t unit = (int64_t)(sizeof *b->u + sizeof *b->marks + (b->at ? sizeof *b->at : 0));
  return (int64_t)sizeof *k + b->length * unit + b->whole.room * (int64_t)sizeof *b->whole.all +
         k->source.run_count * (int64_t)(sizeof *k->runs + sizeof *k->starts) +
         k->source.paragraph_count * (int64_t)sizeof *k->paragraphs;
}

void vtext_kept_free(vtext_kept *k) {
  vtext_lock();
  close_kept(k);
  vtext_unlock();
  free(k);
}

void vtext_shape_anew(int32_t on) {
  vtext_lock();
  anew = on;
  vtext_unlock();
}

vtext_info vtext_layout_info(const vtext_layout *l) { return (vtext_info){l->glyphs.count, l->line_count}; }

void vtext_layout_copy(const vtext_layout *l, vtext_glyph *glyphs, vtext_place *places, vtext_line *lines) {
  for (int32_t n = 0, i = 0; n < l->line_count; n++) {
    lines[n] = l->lines[n];
    double pen = 0;
    for (int32_t past = i + lines[n].glyphs; i < past; i++) {
      const vtext_shaped *g = &l->glyphs.all[i];
      glyphs[i] = (vtext_glyph){.face = g->face, .size = g->size, .glyph = g->glyph, .cluster = g->cluster,
                                .x = pen, .y = 0, .dx = g->dx, .dy = g->dy};
      places[i] = (vtext_place){g->advance, g->flags};
      pen += (double)g->advance;
    }
  }
}

void vtext_layout_free(vtext_layout *l) {
  free(l->glyphs.all);
  free(l->lines);
  free(l);
}
