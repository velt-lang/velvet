// text.h on Windows: lines, the smallest that shows one. A character is one glyph of its run's font, as wide as the
// font says; lines break at spaces, and inside a word that is too wide.
// Not yet (epic E13, task 3): what IDWriteTextAnalyzer gives (kerning, ligatures, other scripts and directions,
// Unicode's breaks), fallback fonts, hyphens, "…", and graphemes and words other than the plainest.
#include <math.h>
#include <stdlib.h>

#include "../common.h"
#include "../text.h"
#include "fonts.h"

struct vtext_layout {
  vtext_glyph *glyphs;
  vtext_place *places;
  vtext_line *lines;
  vtext_info info;
};

typedef struct {
  uint16_t *u;
  int32_t length;
  float *advance;
  int32_t *font;
  uint16_t *glyph;
} letters;

static bool low(uint16_t c) { return c >= 0xDC00 && c <= 0xDFFF; }

// The character at i, whose units are two when it is above U+FFFF.
static uint32_t character(const uint16_t *u, int32_t length, int32_t i) {
  bool pair = u[i] >= 0xD800 && u[i] <= 0xDBFF && i + 1 < length && low(u[i + 1]);
  return pair ? 0x10000 + ((uint32_t)(u[i] - 0xD800) << 10) + (u[i + 1] - 0xDC00u) : u[i];
}

static letters letters_of(const char *text, int64_t bytes, const vtext_run *runs, int32_t count) {
  letters l;
  l.u = vtext_utf16(text, bytes, &l.length);
  l.advance = calloc((size_t)l.length + 1, sizeof *l.advance);
  l.font = calloc((size_t)l.length + 1, sizeof *l.font);
  l.glyph = calloc((size_t)l.length + 1, sizeof *l.glyph);
  uint32_t *characters = calloc((size_t)l.length + 1, sizeof *characters);
  for (int32_t i = 0; i < l.length; i++) characters[i] = character(l.u, l.length, i);
  for (int32_t r = 0, i = 0; r < count; r++) {
    int32_t end = i + runs[r].length < l.length ? i + runs[r].length : l.length;
    vtext_font_glyphs(runs[r].font, characters + i, end - i, l.glyph + i, l.advance + i);
    for (; i < end; i++) {
      l.font[i] = runs[r].font;
      bool none = low(l.u[i]) || vtext_is_control(l.u[i]) || vtext_ends_line(l.u[i]);
      l.advance[i] = none ? 0 : l.advance[i] + runs[r].spacing;
    }
  }
  free(characters);
  return l;
}
static void letters_free(letters *l) {
  free(l->u);
  free(l->advance);
  free(l->font);
  free(l->glyph);
}

// Where the line from `from` ends: after a newline, at the text's end, or where it is wrapped.
static int32_t line_end(const letters *l, int32_t from, double width) {
  int32_t space = -1; // after the last one
  double x = 0;
  for (int32_t i = from; i < l->length; i++) {
    if (vtext_ends_line(l->u[i])) return i + (l->u[i] == '\r' && i + 1 < l->length && l->u[i + 1] == '\n' ? 2 : 1);
    x += l->advance[i];
    if (vtext_is_space(l->u[i])) space = i + 1;
    else if (width > 0 && x > width && i > from) return space > 0 ? space : i;
  }
  return l->length;
}

vtext_layout *vtext_layout_new(const char *text, int64_t bytes, const vtext_run *runs, int32_t count,
                               const char *language, vtext_options options) {
  (void)language;
  letters l = letters_of(text, bytes, runs, count);
  vtext_layout *out = calloc(1, sizeof *out);
  out->glyphs = calloc((size_t)l.length + 1, sizeof *out->glyphs);
  out->places = calloc((size_t)l.length + 1, sizeof *out->places);
  out->lines = calloc((size_t)l.length + 2, sizeof *out->lines);
  int32_t from = 0;
  bool again = false;
  do {
    int32_t next = line_end(&l, from, options.wrap ? options.width : 0), end = next;
    if (options.max_lines && out->info.lines == options.max_lines - 1) end = next = l.length;
    while (end > from && vtext_ends_line(l.u[end - 1])) end--;
    vtext_line *line = &out->lines[out->info.lines++];
    *line = (vtext_line){.start = from, .end = end, .next = next, .cut = -1};
    float x = 0;
    for (int32_t i = from; i < end; i++) {
      if (l.advance[i] <= 0) continue;
      out->glyphs[out->info.glyphs] = (vtext_glyph){.font = l.font[i], .glyph = l.glyph[i], .cluster = i, .x = x};
      out->places[out->info.glyphs++].advance = l.advance[i];
      line->glyphs++;
      x += l.advance[i];
    }
    again = options.last_line && next == l.length && next > end && next > from;
    from = next;
  } while (from < l.length || again);
  letters_free(&l);
  return out;
}

double vtext_min_width(const char *text, int64_t bytes, const vtext_run *runs, int32_t count,
                       const char *language, vtext_options options) {
  (void)language;
  letters l = letters_of(text, bytes, runs, count);
  double most = 0, x = 0, seen = 0;
  for (int32_t i = 0; i < l.length; i++) {
    bool space = vtext_is_space(l.u[i]);
    if (vtext_ends_line(l.u[i]) || (space && options.wrap)) {
      x = seen = 0;
      continue;
    }
    x += l.advance[i];
    if (!space) seen = x;
    most = fmax(most, seen);
  }
  letters_free(&l);
  return most;
}

vtext_info vtext_layout_info(vtext_layout *l) { return l->info; }
void vtext_layout_copy(vtext_layout *l, vtext_glyph *glyphs, vtext_place *places, vtext_line *lines) {
  for (int32_t i = 0; i < l->info.glyphs; i++) {
    glyphs[i] = l->glyphs[i];
    places[i] = l->places[i];
  }
  for (int32_t i = 0; i < l->info.lines; i++) lines[i] = l->lines[i];
}
void vtext_layout_free(vtext_layout *l) {
  free(l->glyphs);
  free(l->places);
  free(l->lines);
  free(l);
}

void vtext_breaks(const char *text, int64_t bytes, uint8_t *into) {
  int32_t length;
  uint16_t *u = vtext_utf16(text, bytes, &length);
  bool before = false;
  for (int32_t i = 0; i < length; i++) {
    bool word = !vtext_is_space(u[i]) && !vtext_is_control(u[i]) && (u[i] >= 0x80 || (u[i] >= '0' && u[i] <= '9') ||
                                                                     ((u[i] | 32) >= 'a' && (u[i] | 32) <= 'z'));
    bool joined = low(u[i]) || (u[i] == '\n' && i && u[i - 1] == '\r');
    into[i] = joined ? 0 : VTEXT_GRAPHEME;
    if (!joined && (!i || !word || !before)) into[i] |= (uint8_t)(VTEXT_SEGMENT | (word ? VTEXT_WORD : 0));
    before = word;
  }
  into[length] = VTEXT_GRAPHEME | VTEXT_SEGMENT;
  free(u);
}
