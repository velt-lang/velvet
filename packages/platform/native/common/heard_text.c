// A field's text by letters, words, lines and places, for all adapters (heard_tree.h). Nothing here asks the program: the
// paragraphs brought along where everything begins.
#include "heard_tree.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

// A paragraph, or a `text` by itself. `start`: where it begins in the whole, `units`: how long it is without its \n.
typedef struct {
  const heard_node *n;
  int64_t id;
  long start, units;
  int last;
} para;

// The next one after `p`, from the first when `p->n` is NULL. 0: no more.
static int next(const heard_tree *t, int64_t id, uint32_t *i, para *p) {
  const heard_node *n = heard_get(t, id);
  uint32_t many, bytes;
  if (!n) return 0;
  const int64_t *in = heard_list(n, HEARD_CHILDREN, &many);
  const heard_node *found = NULL;
  int64_t found_id = 0;
  for (; *i < many && !found; ++*i) {
    const heard_node *c = heard_get(t, in[*i]);
    if (c && c->role == HEARD_ROLE_paragraph) found = c, found_id = in[*i];
  }
  if (!found && !p->n && n->role == HEARD_ROLE_text) found = n, found_id = id;
  if (!found) return 0;
  long start = p->n ? p->start + p->units + 1 : 0;
  const char *text = heard_text(found, HEARD_TEXT, &bytes);
  int last = 1;
  for (uint32_t k = *i; k < many && last; k++) {
    const heard_node *c = heard_get(t, in[k]);
    last = !c || c->role != HEARD_ROLE_paragraph;
  }
  *p = (para){.n = found, .id = found_id, .start = start, .units = (long)heard_units(text, bytes), .last = last};
  return 1;
}
// The one that `at` is in or right behind. What lies beyond counts as the end.
static int para_at(const heard_tree *t, int64_t id, long at, para *p) {
  uint32_t i = 0;
  *p = (para){0};
  while (next(t, id, &i, p)) {
    if (at <= p->start + p->units) return 1;
  }
  return p->n != NULL;
}

// Which of the starts `at` is in: the last that isn't after it; -1: none, or there are none.
static long which(const int32_t *starts, uint32_t many, long at) {
  long low = 0, high = many;
  while (low < high) {
    long middle = (low + high) / 2;
    if (starts[middle] <= at) low = middle + 1;
    else high = middle;
  }
  return low - 1;
}
// The part of a paragraph that `at` is in, by the starts of its parts. All of it when it has none.
static heard_range part_at(const para *p, uint32_t part, long at) {
  uint32_t many;
  const int32_t *starts = heard_list(p->n, part, &many);
  long i = which(starts, many, at);
  return (heard_range){i < 0 ? 0 : starts[i], i + 1 < (long)many ? starts[i + 1] : p->units};
}

long heard_length(const heard_tree *t, int64_t id) {
  para p;
  return para_at(t, id, INT32_MAX, &p) ? p.start + p.units : 0;
}
static long inside(long at, long most) { return at < 0 ? 0 : at > most ? most : at; }

heard_range heard_unit_at(const heard_tree *t, int64_t id, long at, int unit) {
  para p;
  if (at < 0) at = 0;
  if (!para_at(t, id, at, &p)) return (heard_range){0, 0};
  long here = inside(at - p.start, p.units);
  heard_range r = {0, p.units};
  if (unit == HEARD_LETTER || unit == HEARD_WORD) {
    // The end of a paragraph is a letter by itself, the \n, and a word too.
    r = here == p.units ? (heard_range){p.units, p.units + !p.last} : part_at(&p, unit == HEARD_LETTER ? HEARD_LETTERS : HEARD_WORDS, here);
  } else {
    if (unit == HEARD_LINE) r = part_at(&p, HEARD_LINES, here);
    if (r.to == p.units) r.to += !p.last; // so that lines follow each other without a gap
  }
  return (heard_range){p.start + r.from, p.start + r.to};
}

static long lines_of(const para *p) {
  uint32_t many;
  heard_list(p->n, HEARD_LINES, &many);
  return many ? many : 1;
}
long heard_line_number(const heard_tree *t, int64_t id, long at) {
  uint32_t i = 0, many;
  para p = {0};
  long before = 0;
  while (next(t, id, &i, &p)) {
    if (at <= p.start + p.units || p.last) {
      const int32_t *starts = heard_list(p.n, HEARD_LINES, &many);
      long line = which(starts, many, at - p.start);
      return before + (line < 0 ? 0 : line);
    }
    before += lines_of(&p);
  }
  return 0;
}
int heard_line_range(const heard_tree *t, int64_t id, long number, heard_range *r) {
  uint32_t i = 0, many;
  para p = {0};
  if (number < 0) return 0;
  while (next(t, id, &i, &p)) {
    long lines = lines_of(&p);
    if (number < lines) {
      const int32_t *starts = heard_list(p.n, HEARD_LINES, &many);
      *r = heard_unit_at(t, id, p.start + (starts ? starts[number] : 0), HEARD_LINE);
      return 1;
    }
    number -= lines;
  }
  return 0;
}

// Where the unit `at` begins in a piece of UTF-8. One in the middle of a letter of two gives the letter.
static size_t byte_of(const char *text, size_t bytes, long at) {
  long units = 0;
  for (size_t i = 0; i < bytes; i++) {
    unsigned char b = (unsigned char)text[i];
    if ((b & 0xC0) == 0x80) continue;
    long size = b >= 0xF0 ? 2 : 1;
    if (units + size > at) return i;
    units += size;
  }
  return bytes;
}
// Whether `at` is between the halves of a letter of two units.
static int cuts(const heard_tree *t, int64_t id, long at) {
  para p;
  uint32_t bytes;
  if (!para_at(t, id, at, &p)) return 0;
  const char *text = heard_text(p.n, HEARD_TEXT, &bytes);
  return text && (long)heard_units(text, byte_of(text, bytes, at - p.start)) != at - p.start;
}
int heard_may_replace(const heard_tree *t, int64_t id, long from, long to) {
  if (!heard_may(t, id, HEARD_REPLACE, 0)) return 0;
  if (from < 0 || from > to || to > heard_length(t, id)) return 0;
  return !cuts(t, id, from) && !cuts(t, id, to);
}
char *heard_text_in(const heard_tree *t, int64_t id, heard_range r) {
  if (r.to < r.from) r.to = r.from; // a reader may ask for anything
  heard_words out = {0};
  heard_write(&out, "");
  uint32_t i = 0, bytes;
  para p = {0};
  while (next(t, id, &i, &p) && p.start < r.to) {
    long from = inside(r.from - p.start, p.units), to = inside(r.to - p.start, p.units);
    if (r.from > p.start + p.units) continue;
    const char *text = heard_text(p.n, HEARD_TEXT, &bytes);
    size_t a = text ? byte_of(text, bytes, from) : 0, b = text ? byte_of(text, bytes, to) : 0;
    char *piece = malloc(b - a + 1);
    if (!piece) abort();
    if (text) memcpy(piece, text + a, b - a);
    piece[b - a] = 0;
    heard_write(&out, piece);
    free(piece);
    if (!p.last && r.to > p.start + p.units) heard_write(&out, "\n");
  }
  return out.text;
}

// Line `line` of a paragraph, in the window. Without its letters' places it is as wide as the paragraph.
static void line_box(const heard_tree *t, const para *p, long line, double box[4]) {
  uint32_t many;
  const float *tops = heard_list(p->n, HEARD_TOPS, &many);
  heard_box(t, p->id, box);
  if (2 * line + 1 >= (long)many) return;
  box[1] += tops[2 * line];
  box[3] = tops[2 * line + 1];
}
double *heard_range_boxes(const heard_tree *t, int64_t id, heard_range r, uint32_t *many) {
  double *boxes = NULL;
  uint32_t i = 0, count = 0;
  para p = {0};
  while (next(t, id, &i, &p) && p.start <= r.to) {
    // One that ends with a \n has nothing of the next paragraph.
    if (r.from > p.start + p.units || (r.from < r.to && p.start == r.to)) continue;
    uint32_t line_count, letter_count, place_count;
    const int32_t *lines = heard_list(p.n, HEARD_LINES, &line_count);
    const int32_t *letters = heard_list(p.n, HEARD_LETTERS, &letter_count);
    const float *places = heard_list(p.n, HEARD_PLACES, &place_count);
    long from = inside(r.from - p.start, p.units), to = inside(r.to - p.start, p.units);
    // A caret is on one line, a selection on each that it has something of.
    for (long line = which(lines, line_count, from) < 0 ? 0 : which(lines, line_count, from); line < lines_of(&p); line++) {
      long begins = lines ? lines[line] : 0, ends = line + 1 < lines_of(&p) ? lines[line + 1] : p.units;
      if (begins >= to && begins > from) break;
      double box[4], left = INFINITY, right = -INFINITY;
      line_box(t, &p, line, box);
      long a = from > begins ? from : begins, b = to < ends ? to : ends;
      for (uint32_t k = 0; k < letter_count && 2 * k + 1 < place_count; k++) {
        long at = letters[k];
        double x = places[2 * k], w = places[2 * k + 1];
        if (a < b ? at >= a && at < b : at == a && at < ends) left = fmin(left, x), right = fmax(right, a < b ? x + w : x);
        // Behind the last letter of a line.
        else if (a >= b && a == ends && at >= begins && at < ends && (k + 1 == letter_count || letters[k + 1] >= ends)) left = right = x + w;
      }
      if (left <= right) box[0] += left, box[2] = right - left;
      else if (a >= b) box[2] = 0;
      boxes = realloc(boxes, (count + 1) * 4 * sizeof *boxes);
      if (!boxes) abort();
      memcpy(boxes + 4 * count++, box, sizeof box);
    }
  }
  *many = count;
  return boxes;
}

long heard_letter_at(const heard_tree *t, int64_t id, double x, double y) {
  uint32_t i = 0, many, place_count;
  para p = {0}, best = {0};
  long line = 0;
  double box[4];
  // The last line that begins above it, or the first.
  while (next(t, id, &i, &p)) {
    for (long k = 0; k < lines_of(&p); k++) {
      line_box(t, &p, k, box);
      if (best.n && box[1] > y) break;
      best = p;
      line = k;
    }
  }
  if (!best.n) return 0;
  uint32_t line_count;
  const int32_t *lines = heard_list(best.n, HEARD_LINES, &line_count);
  long begins = lines ? lines[line] : 0, ends = line + 1 < (long)line_count ? lines[line + 1] : best.units;
  const int32_t *letters = heard_list(best.n, HEARD_LETTERS, &many);
  const float *places = heard_list(best.n, HEARD_PLACES, &place_count);
  heard_box(t, best.id, box);
  double nearest = INFINITY;
  long found = begins;
  for (uint32_t k = 0; k < many && 2 * k + 1 < place_count; k++) {
    if (letters[k] < begins || letters[k] >= ends) continue;
    double left = box[0] + places[2 * k], right = left + places[2 * k + 1];
    double away = x < left ? left - x : x >= right ? x - right : 0;
    if (away < nearest) nearest = away, found = letters[k];
  }
  return best.start + found;
}
