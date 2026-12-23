// text.h's layouts, whatever the OS: where lines end, what fits into one, hyphens and "…".
//
// The glyphs' own sum, added up as src/compose.velt does it, decides what fits. So a line's width is one number, the same
// for the check and for the caller, and a text laid out at the width it came to gives the same lines.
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

enum {
  WORD = 128,      // the longest word looked at whole, in units, on each side of a letter
  LITTLE = 192,    // so much is measured at first, for the lines in it: a text may be cut after two
  STRETCH = 768,   // and so much later
  LIGATURE = 8,    // the longest whose letters are looked at one by one, in units
  CHUNK = 1024,    // so much is looked through at once for places to break
  MARGIN = 160,    // and this much on each side, which may change what is found there
};

// The text while it is broken into lines.
typedef struct breaker {
  vtext_layout *layout;
  vtext_text *text;
  const vtext_source *source;
  const uint16_t *u;
  int32_t length;
  uint8_t *marks;   // of all graphemes; and of places to break, from the start of the line up to the newline to `known`
  int32_t line, known;
  double width;     // UNLIMITED: no limit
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
  if (i + 1 < b->length && u[i] == '\r' && u[i + 1] == '\n') return i + 2;
  return i < b->length ? i + 1 : i;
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

// Adds the glyphs of the text from `start` to `end`, then those of `mark` unless it is 0, and gives the width of the text up
// to `seen` without the white space it ends with: to the bit what src/compose.velt `#part` finds.
static double put(breaker *b, int32_t start, int32_t end, uint16_t mark, int32_t like, int32_t seen) {
  vtext_glyphs *g = &b->layout->glyphs;
  int32_t before = g->count;
  vtext_shape(b->text, start, end, mark, like, g);
  while (seen > start && vtext_is_space(b->u[seen - 1])) seen--;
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

// White space a line may end after, which the next can't start with. No-break spaces aren't.
static bool parts_words(uint16_t c) { return vtext_is_space(c) && c != 0xA0 && c != 0x2007 && c != 0x202F; }

// Looks for places to break from `known` on, always in the same stretches of the text, however wide the lines are.
static void learn(breaker *b, int32_t after) {
  int32_t from = most_of(b->line, b->known - MARGIN), to = b->known;
  while (from > b->line && !begins(b, from)) from--;
  to = after - to > CHUNK + MARGIN ? to + CHUNK + MARGIN : after;
  while (to < after && !begins(b, to)) to++;
  int32_t past = to < after ? to - MARGIN : after;
  uint8_t *found = calloc((size_t)(to - from) + 1, 1);
  vtext_marks(b->u + from, to - from, b->source->language, VTEXT_BREAK, found);
  for (int32_t i = b->known; i < past; i++) b->marks[i] |= found[i - from] & VTEXT_BREAK;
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

// Measures `least` units from `start` or more, if there are as many up to `after`. Their glyphs are added; gives their width.
static double measure(breaker *b, int32_t start, int32_t after, int32_t least) {
  int32_t size = most_of(b->stretch, least);
  b->stretch = least_of(b->stretch * 2, STRETCH);
  int32_t to = after - start > size ? start + size : after, before = b->layout->glyphs.count;
  while (to < after && !begins(b, to)) to++;
  double width = put(b, start, to, 0, 0, to);
  b->from = start;
  b->to = to;
  b->wide = realloc(b->wide, (size_t)(to - start) * sizeof *b->wide);
  memset(b->wide, 0, (size_t)(to - start) * sizeof *b->wide);
  for (int32_t i = before; i < b->layout->glyphs.count; i++) {
    const vtext_shaped *g = &b->layout->glyphs.all[i];
    if (g->cluster >= start && g->cluster < to) b->wide[g->cluster - start] += g->advance;
  }
  return width;
}

static bool measured(const breaker *b, int32_t at) { return at >= b->from && at < b->to; }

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
    else x += (double)b->wide[i - b->from];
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

// A line from `start` to `end` is much too wide, by what was measured: it needn't be shaped to know.
static bool too_wide(const breaker *b, int32_t start, int32_t end) {
  while (end > start && vtext_is_space(b->u[end - 1])) end--;
  if (start < b->from || end > b->to) return false;
  double x = 0;
  for (int32_t i = start; i < end; i++) {
    if (!is_steady(b->u[i])) return false;
    x += (double)b->wide[i - b->from];
  }
  return x > b->width + (double)b->source->runs[vtext_run_at(b->source, end - 1)].size;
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
    if (next != end && !too_wide(b, start, next)) {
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

// Adds the line from `start` that ends in "…", for all from there to `end` that doesn't fit before it; `most`: the "…" is
// there or before.
static void add_cut_line(breaker *b, int32_t start, int32_t most, int32_t stop, int32_t after, int32_t end,
                         int32_t next) {
  int32_t before = b->layout->glyphs.count, cut = most;
  if (b->width < UNLIMITED) {
    // More than fits; then less until it does. The "…" is of the font where it stands.
    cut = least_of(most, guess(b, start, stop, after, b->width + SLACK, true));
    for (int32_t from = b->length;;) {
      int32_t like = least_of(cut, least_of(from, b->length) - 1);
      double mark = put(b, like, like, DOTS, like, like + 1);
      drop(b->layout, before);
      cut = least_of(cut, guess(b, start, stop, after, fmax(0, b->width + SLACK - mark / 2), true));
      from = b->source->run_starts[vtext_run_at(b->source, like)];
      if (cut >= from || from <= start) break;
      cut = from; // a font before it may have a narrower one, with room for more
    }
    // A ligature's first letter has the width of all of it: its others may fit where it doesn't as a whole.
    int32_t past = cut < most ? grapheme_end(b, cut) : most, letter = past;
    while (past < most && past - cut < LIGATURE && measured(b, past) && b->wide[past - b->from] == 0) {
      past = grapheme_end(b, past);
    }
    if (past > letter) cut = least_of(past, most);
  }
  for (;;) {
    while (cut > start && vtext_is_space(b->u[cut - 1]) && begins(b, cut - 1)) cut--;
    double width = put(b, start, cut, DOTS, cut, end);
    if (cut == start || width <= b->width) break;
    drop(b->layout, before);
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
        double width = put(b, start, after, 0, 0, stop);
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
  for (int32_t start = 0, stop, after; start < b->length; start = after) {
    after = newline_after(b, start, &stop);
    for (int32_t from = start, end; from < stop; from = end) {
      end = o.wrap ? part_end(b, from, stop, after) : after;
      widest = fmax(widest, part_width(b, from, end, stop));
    }
  }
  return widest;
}

// Calls `work` with a breaker of the text, which has at least one unit.
static double with_breaker(vtext_layout *l, uint16_t *u, int32_t length, const vtext_run *runs, int32_t count,
                           const char *language, vtext_options o, double (*work)(breaker *, vtext_options)) {
  if (o.hyphens == VTEXT_HYPHENS_NONE) {
    // A word joiner instead: as long, shows as little, and nothing breaks at it.
    for (int32_t i = 0; i < length; i++) u[i] = u[i] == 0xAD ? 0x2060 : u[i];
  }
  vtext_run *own = malloc((size_t)count * sizeof *own);
  int32_t *starts = malloc((size_t)count * sizeof *starts), paragraph_count = 0;
  for (int32_t i = 0, at = 0; i < count; at += runs[i++].length) {
    starts[i] = at;
    own[i] = runs[i];
    own[i].size = (float)vtext_sane((double)own[i].size);
  }
  vtext_lock();
  vtext_paragraph *paragraphs = paragraphs_of(u, length, o.direction, &paragraph_count);
  vtext_source source = {.units = u,
                         .length = length,
                         .runs = own,
                         .run_starts = starts,
                         .run_count = count,
                         .paragraphs = paragraphs,
                         .paragraph_count = paragraph_count,
                         .language = language,
                         .tab = o.tab > 0 ? o.tab : 1};
  breaker b = {.layout = l,
               .text = vtext_open(&source),
               .source = &source,
               .u = u,
               .length = length,
               .marks = vtext_marked(u, length, VTEXT_GRAPHEME),
               .width = o.width > 0 ? o.width : UNLIMITED,
               .stretch = LITTLE,
               .hyphenates = o.hyphens == VTEXT_HYPHENS_AUTO && language[0] && vtext_hyphenates(language)};
  double result = work(&b, o);
  vtext_close(b.text);
  vtext_unlock();
  free(b.wide);
  free(b.marks);
  free(paragraphs);
  free(starts);
  free(own);
  return result;
}

vtext_layout *vtext_layout_new(const char *text, int64_t bytes, const vtext_run *runs, int32_t count,
                               const char *language, vtext_options o) {
  vtext_layout *l = calloc(1, sizeof *l);
  int32_t length;
  uint16_t *u = vtext_utf16(text, bytes, &length);
  if (length) {
    with_breaker(l, u, length, runs, count, language, o, break_lines);
  } else {
    add_line(l, 0, (vtext_line){.cut = -1, .flags = o.direction == VTEXT_RIGHT_TO_LEFT ? VTEXT_RTL : 0});
  }
  free(u);
  return l;
}

double vtext_min_width(const char *text, int64_t bytes, const vtext_run *runs, int32_t count,
                       const char *language, vtext_options o) {
  vtext_layout *l = calloc(1, sizeof *l);
  int32_t length;
  uint16_t *u = vtext_utf16(text, bytes, &length);
  double w = length ? with_breaker(l, u, length, runs, count, language, o, min_width) : 0;
  free(u);
  vtext_layout_free(l);
  return w;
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
