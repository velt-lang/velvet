// The glyphs of a line, whatever the OS, and how wide they are.
//
// A text is shaped once, up to each newline (`whole`), and its lines are cut out of that where their ends change no letter
// (`vb_slice`): after white space, and between ideographs. Only the others are shaped by themselves: letters join, ligatures
// are parted, and what has two directions is in another order.
#include "breaker.h"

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

void vb_replace(vtext_layout *l, int32_t before, int32_t from) {
  vtext_glyphs *g = &l->glyphs;
  memmove(g->all + before, g->all + from, (size_t)(g->count - from) * sizeof *g->all);
  g->count -= from - before;
}

void vb_add_line(vtext_layout *l, int32_t before, vtext_line r) {
  r.glyphs = l->glyphs.count - before;
  if (l->line_count == l->line_room) {
    l->line_room = l->line_room ? l->line_room * 2 : 4;
    l->lines = realloc(l->lines, (size_t)l->line_room * sizeof *l->lines);
  }
  l->lines[l->line_count++] = r;
}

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

bool vb_is_apart(const breaker *b, int32_t i) {
  if (i == b->line || i == b->after) return true;
  // (Without a glyph of its own it may be the rest of a ligature.)
  return begins(b, i) && b->at[i] >= 0 && parts_letters(b->u, i);
}

bool vb_slice(breaker *b, int32_t start, int32_t end) {
  if (vb_anew || start >= end || !is_whole(b) || !vb_is_apart(b, start) || !vb_is_apart(b, end)) return false;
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

void vb_shape(breaker *b, int32_t start, int32_t end, uint16_t mark, int32_t like) {
  if (!b->text) b->text = vtext_open(b->source);
  vtext_shape(b->text, start, end, mark, like, &b->layout->glyphs);
}

double vb_width_to(const breaker *b, int32_t before, int32_t seen) {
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

// `vb_width_to` without the white space that the text from `start` to `seen` ends with.
static double width_of(const breaker *b, int32_t before, int32_t start, int32_t seen) {
  while (seen > start && vtext_is_space(b->u[seen - 1])) seen--;
  return vb_width_to(b, before, seen);
}

double vb_put(breaker *b, int32_t start, int32_t end, uint16_t mark, int32_t like, int32_t seen) {
  int32_t before = b->layout->glyphs.count;
  if (mark || !vb_slice(b, start, end)) vb_shape(b, start, end, mark, like);
  return width_of(b, before, start, seen);
}

double vb_measure(breaker *b, int32_t start, int32_t after, int32_t least) {
  bool all = !vb_anew && start == b->line &&
             (after - start <= LITTLE || (!b->sparing && has_places(b->u, start, after)));
  int32_t size = all ? after - start : most_of(b->stretch, least);
  if (!all) b->stretch = least_of(b->stretch * 2, STRETCH);
  int32_t to = after - start > size ? start + size : after, before = b->layout->glyphs.count;
  while (to < after && !begins(b, to)) to++;
  double width = vb_put(b, start, to, 0, 0, to);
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

double vb_put_all(breaker *b, int32_t start, int32_t after) {
  return vb_anew || measured(b, start) ? vb_put(b, start, after, 0, 0, after) : vb_measure(b, start, after, 0);
}
