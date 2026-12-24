// What goes into each line, whatever the OS: where lines end, what fits into one, hyphens and "…".
//
// The glyphs' own sum, added up as src/compose.velt does it, decides what fits. So a line's width is one number, the same
// for the check and for the caller, and a text laid out at the width it came to gives the same lines.
#include "breaker.h"

// A place for a "…" or a hyphen is looked for in this much more than there is: a letter may come closer to it than to what
// follows it in the text.
static const double SLACK = 1;
// So much nearer to a letter than it is wide a "…" may come, in ems.
static const double KERNING = 0.25;

// About where a line at most `width` wide ends: at a break of the text's, else (`letters`: always) after the last grapheme
// that fits, but after one at least. `after` when all fits up to the newline at `stop`. About, because letters may be a
// little wider or narrower at a line's end than in the text.
static int32_t guess(breaker *b, int32_t start, int32_t stop, int32_t after, double width, bool letters) {
  double x = 0;
  int32_t i = start;
  for (; i < stop; i++) {
    if (!measured(b, i)) {
      int32_t before = b->layout->glyphs.count;
      vb_measure(b, start, after, (i - start) * 2);
      drop(b->layout, before);
    }
    if (b->u[i] == '\t') x = (floor(x / b->source->tab) + 1) * b->source->tab;
    else x += wide_at(b, i);
    if (x > width && !vtext_is_space(b->u[i])) break;
  }
  if (i == stop) return after;
  if (!letters) {
    for (int32_t at = i; at > start; at--) {
      if (vb_ends_at(b, at, after)) return at;
    }
  }
  if (!begins(b, i)) i = vb_grapheme_before(b, i, start);
  return vb_hung(b, i > start ? i : vb_grapheme_end(b, start), stop, after);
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

static vtext_line line_of(const breaker *b, int32_t start, int32_t end, int32_t next, int32_t cut) {
  int32_t flags = vtext_paragraph_at(b->source, start)->rtl ? VTEXT_RTL : 0;
  return (vtext_line){.start = start, .end = end, .next = next, .cut = cut, .flags = flags};
}

// Puts the line from `start` that ends in a hyphen inside the word that a line up to `end` breaks before, or in. Gives its
// end, or -1, with nothing put, when the word has no place for it.
static int32_t put_hyphenated(breaker *b, int32_t start, int32_t end, int32_t stop, int32_t after) {
  if (end >= stop) return -1;
  // Else the line ends there only because the word is wider than it.
  bool whole = vb_ends_at(b, end, after);
  int32_t begin = vtext_paragraph_at(b->source, start)->start, before = b->layout->glyphs.count;
  int32_t most = guess(b, start, stop, after, b->width + SLACK, true) + 1;
  int32_t at = end;
  if (whole && !in_word(b->u[at])) return -1;
  for (;;) {
    // A part too wide for the line may end in signs, or hold several words.
    while (at > start && !in_word(b->u[at])) at--;
    int32_t first, past;
    vb_word_at(b, at, begin, stop, &first, &past);
    for (int32_t k = vb_hyphen_before(b, least_of(most, past - 1), first, past); k > (whole ? end : start);
         k = vb_hyphen_before(b, k, first, past)) {
      double width = vb_put(b, start, k, '-', k - 1, k);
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
  return soft ? vb_put(b, start, end - 1, '-', end - 1, end) : vb_put(b, start, end, 0, 0, end);
}

// The next place after `end` where the line may end; `end` when there is none near.
static int32_t next_end(breaker *b, int32_t end, int32_t stop, int32_t after) {
  for (int32_t at = end + 1; at - end <= WORD * 4; at++) {
    if (at >= stop) return after;
    if (vb_ends_at(b, at, after)) return at;
  }
  return end;
}

// Makes the line from `start`, put up to `end`, which fits, longer for as long as it does: by whole parts, or by graphemes
// when it ends inside a word. Gives its end.
static int32_t grow(breaker *b, int32_t before, int32_t start, int32_t end, int32_t stop, int32_t after) {
  for (bool letters = false; end < stop;) {
    int32_t next = letters ? vb_hung(b, vb_grapheme_end(b, end), stop, after) : next_end(b, end, stop, after);
    if (next != end && !too_wide(b, start, next, 0, 1)) {
      int32_t had = b->layout->glyphs.count;
      if (put_plain(b, start, next, stop) <= b->width) {
        vb_replace(b->layout, before, had);
        end = next;
        continue;
      }
      drop(b->layout, had);
    }
    if (letters || vb_ends_at(b, end, after)) break;
    letters = true;
  }
  return end;
}

// Puts the longest line from `start` that fits, up to its newline at `stop`; gives its end (`after`, when it goes that far).
static int32_t put_longest(breaker *b, int32_t start, int32_t stop, int32_t after) {
  int32_t before = b->layout->glyphs.count;
  if (!measured(b, start)) {
    // Most texts are one line, and have it with this.
    if (vb_measure(b, start, after, 0) <= b->width && b->to == after) return after;
    drop(b->layout, before);
  }
  int32_t end = guess(b, start, stop, after, b->width, false);
  if (put_plain(b, start, end, stop) <= b->width) return grow(b, before, start, end, stop, after);
  for (int32_t at = least_of(end, stop) - 1; at > start; at--) {
    if (!vb_ends_at(b, at, after)) continue;
    drop(b->layout, before);
    if (put_plain(b, start, at, stop) <= b->width) return at;
  }
  // A word wider than the line: as many graphemes as fit, one at least.
  int32_t one = vb_grapheme_end(b, start);
  for (end = guess(b, start, stop, after, b->width, true);; end = vb_grapheme_before(b, least_of(end, stop), start)) {
    if (end <= one) end = vb_hung(b, one, stop, after);
    drop(b->layout, before);
    if (put_plain(b, start, end, stop) <= b->width) return grow(b, before, start, end, stop, after);
    if (end <= vb_hung(b, one, stop, after)) return end;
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
  bool keeps = !vb_anew && strlen(language) < sizeof known->language;
  size_t i = hash % 64;
  if (keeps && known[i].width > 0 && known[i].run.face == run->face && known[i].run.size == run->size &&
      known[i].run.spacing == run->spacing && !strcmp(known[i].language, language)) {
    return known[i].width;
  }
  int32_t before = b->layout->glyphs.count;
  vb_shape(b, like, like, DOTS, like);
  double width = vb_width_to(b, before, like + 1);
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
    while (word > start && !vb_is_apart(b, word)) word--;
    if (word > start && vb_slice(b, start, word)) {
      int32_t i = b->layout->glyphs.count;
      vb_shape(b, word, cut, DOTS, cut);
      while (i < b->layout->glyphs.count && !(b->layout->glyphs.all[i].flags & VTEXT_RTL)) i++;
      if (i == b->layout->glyphs.count) return vb_width_to(b, before, end);
      drop(b->layout, before);
    }
  }
  vb_shape(b, start, cut, DOTS, cut);
  return vb_width_to(b, before, end);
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
    int32_t past = cut < most ? vb_grapheme_end(b, cut) : most, letter = past;
    while (past < most && past - cut < LIGATURE && measured(b, past) && wide_at(b, past) == 0) {
      past = vb_grapheme_end(b, past);
    }
    if (past > letter) cut = least_of(past, most);
  }
  for (;;) {
    while (cut > start && vtext_is_space(b->u[cut - 1]) && begins(b, cut - 1)) cut--;
    // (Not inside a ligature, all of whose width counts for its first letter.)
    bool known = !vb_anew && limited && cut > start && cut < most && measured(b, cut) && wide_at(b, cut) > 0;
    if (!known || !too_wide(b, start, cut, dots_width(b, cut), KERNING)) {
      double width = put_cut(b, start, cut, end);
      if (cut == start || width <= b->width) break;
      drop(b->layout, before);
    }
    cut = vb_grapheme_before(b, cut, start);
  }
  vb_add_line(b->layout, before, line_of(b, start, end, next, cut));
}

double vb_break_lines(breaker *b, vtext_options o) {
  vtext_layout *l = b->layout;
  int32_t length = b->length, seen = length;
  // A "…" stands for text that would be seen.
  while (seen > 0 && vtext_is_space(b->u[seen - 1])) seen--;
  for (int32_t start = 0, stop; start < length;) {
    // [start, stop) is up to the next newline, which ends at `after`.
    int32_t after = vb_newline_after(b, start, &stop);
    while (start < after) {
      bool last = o.max_lines > 0 && l->line_count + 1 >= o.max_lines;
      int32_t before = l->glyphs.count, next = after;
      bool wide = false;
      if (stop == start) {
        vb_put(b, start, after, 0, 0, stop);
      } else if (o.wrap) {
        next = put_wrapped(b, start, stop, after);
      } else {
        double width = vb_put_all(b, start, after);
        wide = o.max_lines > 0 && width > b->width;
      }
      bool more = last && next < seen;
      if (wide || more) {
        drop(l, before);
        int32_t most = more ? stop : vb_grapheme_before(b, stop, start);
        add_cut_line(b, start, most, stop, after, last ? length : stop, last ? length : after);
        next = after;
      } else {
        vb_add_line(l, before, line_of(b, start, least_of(next, stop), next, -1));
      }
      if (last) return 0;
      start = next;
    }
  }
  if (o.last_line && vtext_ends_line(b->u[length - 1])) {
    int32_t flags = o.direction == VTEXT_RIGHT_TO_LEFT ? VTEXT_RTL : 0;
    vb_add_line(l, l->glyphs.count,
             (vtext_line){.start = length, .end = length, .next = length, .cut = -1, .flags = flags});
  }
  return 0;
}

// The end of the part from `from` that no line breaks.
static int32_t part_end(breaker *b, int32_t from, int32_t stop, int32_t after) {
  for (int32_t at = from + 1; at < stop; at++) {
    if (vb_ends_at(b, at, after)) return at;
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
    vb_word_at(b, at, start, end, &first, &past);
    for (int32_t k = first + 1; k < past; k++) {
      if (vb_hyphen_before(b, least_of(k + 1, past - 1), first, past) != k) continue;
      widest = fmax(widest, vb_put(b, from, k, '-', k - 1, k));
      from = k;
    }
    at = past;
  }
  widest = fmax(widest, put_plain(b, from, end, stop));
  drop(b->layout, 0);
  return widest;
}

double vb_min_width(breaker *b, vtext_options o) {
  double widest = 0;
  b->keeps = true;
  b->sparing = false;
  for (int32_t start = 0, stop, after; start < b->length; start = after) {
    after = vb_newline_after(b, start, &stop);
    if (stop > start && !measured(b, start)) {
      vb_put_all(b, start, after);
      drop(b->layout, 0);
    }
    for (int32_t from = start, end; from < stop; from = end) {
      end = o.wrap ? part_end(b, from, stop, after) : after;
      widest = fmax(widest, part_width(b, from, end, stop));
    }
  }
  return widest;
}
