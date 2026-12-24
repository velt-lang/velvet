// text.h's layouts, whatever the OS: a text with all that is known of it (`vtext_kept`), kept for the next
// question or made for one, and the lines that lines.c makes of it.
#include "breaker.h"

bool vb_anew;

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
  if (work == vb_break_lines) {
    vb_add_line(l, 0, (vtext_line){.cut = -1, .flags = o.direction == VTEXT_RIGHT_TO_LEFT ? VTEXT_RTL : 0});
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
  ask(&k, l, o, vb_break_lines);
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
  double width = ask(&k, &l, o, vb_min_width);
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
  ask_again(k, l, o, vb_break_lines);
  return l;
}

double vtext_kept_narrowest(vtext_kept *k, vtext_options o) {
  vtext_layout l = {0};
  double width = ask_again(k, &l, o, vb_min_width);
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
  vb_anew = on;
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
