// text.h on Linux, not yet (epic E14, task 3): a stand-in that lets everything around text be tested. Every
// character is half as wide as the font is large and draws nothing; lines break at spaces, and inside a word
// that is too wide. No other scripts, fallback fonts, hyphens or "…".
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "../common.h"
#include "../text.h"

static double *sizes; // by font number
static int32_t font_count;

int32_t vtext_font(const char *family, double size, int32_t weight, int32_t italic) {
  (void)family; (void)weight; (void)italic;
  for (int32_t i = 0; i < font_count; i++) if (sizes[i] == size) return i;
  sizes = realloc(sizes, (size_t)(font_count + 1) * sizeof *sizes);
  sizes[font_count] = size;
  return font_count++;
}

static double size_of(int32_t font) { return font >= 0 && font < font_count ? sizes[font] : 14; }

vtext_metrics vtext_font_metrics(int32_t font) {
  double s = size_of(font);
  return (vtext_metrics){.ascent = s * 0.95, .descent = s * 0.25, .underline = s * 0.1, .strike = s * 0.25,
                         .thickness = fmax(1, s / 15), .space = s / 2};
}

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
} letters;

static bool low(uint16_t c) { return c >= 0xDC00 && c <= 0xDFFF; }

static letters letters_of(const char *text, int64_t bytes, const vtext_run *runs, int32_t count) {
  letters l;
  l.u = vtext_utf16(text, bytes, &l.length);
  l.advance = calloc((size_t)l.length + 1, sizeof *l.advance);
  l.font = calloc((size_t)l.length + 1, sizeof *l.font);
  for (int32_t r = 0, i = 0; r < count; r++) {
    for (int32_t end = i + runs[r].length; i < end && i < l.length; i++) {
      l.font[i] = runs[r].font;
      bool none = low(l.u[i]) || vtext_is_control(l.u[i]) || vtext_ends_line(l.u[i]);
      l.advance[i] = none ? 0 : (float)size_of(runs[r].font) / 2 + runs[r].spacing;
    }
  }
  return l;
}
static void letters_free(letters *l) {
  free(l->u);
  free(l->advance);
  free(l->font);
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
      out->glyphs[out->info.glyphs] = (vtext_glyph){.font = l.font[i], .glyph = l.u[i], .cluster = i, .x = x};
      out->places[out->info.glyphs++].advance = l.advance[i];
      line->glyphs++;
      x += l.advance[i];
    }
    again = options.last_line && out->info.lines != options.max_lines && next == l.length && next > end && next > from;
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

vtext_image vtext_raster(int32_t font, int32_t glyph, double scale, int32_t quarter, int32_t most) {
  (void)font; (void)glyph; (void)scale; (void)quarter; (void)most;
  static bool said;
  if (!said) fputs("velvet: text isn't drawn on Linux yet\n", stderr);
  said = true;
  return (vtext_image){0};
}
void vtext_raster_copy(uint8_t *into, int64_t bytes) { (void)into; (void)bytes; }
