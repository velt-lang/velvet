// system.h on Windows: glyphs and marks, the smallest that shows a text. A character is one glyph of its run's face, as wide
// as the font says.
// Not yet (epic E13, task 3): what IDWriteTextAnalyzer gives (kerning, ligatures, other scripts and directions, Unicode's
// breaks), fallback fonts, and graphemes and words other than the plainest.
#include <stdlib.h>

#include "../common.h"
#include "fonts.h"

// Nothing has to be made ready yet.
struct vtext_text {
  const vtext_source *source;
};

vtext_text *vtext_open(const vtext_source *source) {
  vtext_text *t = malloc(sizeof *t);
  t->source = source;
  return t;
}

void vtext_close(vtext_text *t) { free(t); }

static bool low(uint16_t c) { return c >= 0xDC00 && c <= 0xDFFF; }

// The character at i, whose units are two when it is above U+FFFF.
static uint32_t character(const uint16_t *u, int32_t length, int32_t i) {
  bool pair = u[i] >= 0xD800 && u[i] <= 0xDBFF && i + 1 < length && low(u[i + 1]);
  return pair ? 0x10000 + ((uint32_t)(u[i] - 0xD800) << 10) + (u[i + 1] - 0xDC00u) : u[i];
}

void vtext_shape(vtext_text *t, int32_t start, int32_t end, uint16_t mark, int32_t like, vtext_glyphs *into) {
  const vtext_source *s = t->source;
  double x = 0;
  int32_t run = vtext_run_at(s, start < s->length ? start : s->length - 1);
  size_t room = (size_t)(end - start) + 1;
  uint32_t *characters = malloc(room * sizeof *characters);
  uint16_t *glyphs = malloc(room * sizeof *glyphs);
  float *advances = malloc(room * sizeof *advances);
  for (int32_t from = start, to; from < end; from = to) {
    while (run + 1 < s->run_count && s->run_starts[run + 1] <= from) run++;
    to = run + 1 < s->run_count && s->run_starts[run + 1] < end ? s->run_starts[run + 1] : end;
    const vtext_run *r = &s->runs[run];
    for (int32_t i = from; i < to; i++) characters[i - from] = character(s->units, s->length, i);
    vtext_face_glyphs(r->face, r->size, characters, to - from, glyphs, advances);
    for (int32_t i = from; i < to; i++) {
      uint16_t c = s->units[i];
      if (low(c) || (c != '\t' && (vtext_is_control(c) || vtext_ends_line(c)))) continue;
      float wide = advances[i - from] + r->spacing;
      if (c == '\t') wide = (float)(((double)(int64_t)(x / s->tab) + 1) * s->tab - x);
      *vtext_more(into, 1) = (vtext_shaped){.face = r->face, .size = r->size, .glyph = glyphs[i - from],
                                            .cluster = i, .advance = wide};
      x += (double)wide;
    }
  }
  free(characters);
  free(glyphs);
  free(advances);
  if (!mark) return;
  const vtext_run *r = &s->runs[vtext_run_at(s, like)];
  uint32_t sign = mark;
  uint16_t glyph;
  float wide;
  vtext_face_glyphs(r->face, r->size, &sign, 1, &glyph, &wide);
  *vtext_more(into, 1) = (vtext_shaped){.face = r->face, .size = r->size, .glyph = glyph, .cluster = like,
                                        .advance = wide, .flags = VTEXT_ADDED};
}

bool vtext_reads_rtl(const uint16_t *units, int32_t length) {
  (void)units;
  (void)length;
  return false;
}

bool vtext_is_letter(uint16_t c) {
  return ((c | 32) >= 'a' && (c | 32) <= 'z') || (c >= 0xC0 && c != 0xD7 && c != 0xF7 && c < 0x2000);
}

void vtext_marks(const uint16_t *u, int32_t length, const char *language, int32_t which, uint8_t *into) {
  (void)language;
  bool before = false;
  for (int32_t i = 0; i < length; i++) {
    bool word = vtext_is_letter(u[i]) || (u[i] >= '0' && u[i] <= '9') || u[i] >= 0x3041;
    int32_t found = VTEXT_GRAPHEME;
    if (!i || !word || !before) found |= VTEXT_SEGMENT | (word ? VTEXT_WORD : 0);
    if (i && (vtext_is_space(u[i - 1]) || u[i - 1] == '-' || u[i - 1] == 0xAD)) found |= VTEXT_BREAK;
    if (!low(u[i])) into[i] |= (uint8_t)(found & which);
    before = word;
  }
}

int32_t vtext_hyphenates(const char *language) {
  (void)language;
  return 0;
}
