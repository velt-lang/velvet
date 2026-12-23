// system.h on Linux, not yet (epic E14, task 3): a stand-in that lets everything around text be tested. Every character is
// half as wide as the font is large and draws nothing. No other scripts, directions, fallback fonts or hyphens.
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../common.h"

static pthread_mutex_t one = PTHREAD_MUTEX_INITIALIZER;
void vtext_lock(void) { pthread_mutex_lock(&one); }
void vtext_unlock(void) { pthread_mutex_unlock(&one); }

// One face stands for all.
int32_t vtext_find(const char *family, int32_t weight, int32_t italic) {
  (void)weight;
  (void)italic;
  return family[0] ? -1 : 0;
}

int32_t vtext_add(const char *path) {
  FILE *f = fopen(path, "rb");
  uint8_t head[4] = {0};
  bool font = f && fread(head, 1, 4, f) == 4 && (!memcmp(head, "\0\1\0\0", 4) || !memcmp(head, "OTTO", 4) || !memcmp(head, "ttcf", 4));
  if (f) fclose(f);
  return font;
}

vtext_metrics vtext_face_metrics(int32_t face, double size) {
  (void)face;
  return (vtext_metrics){.ascent = size * 0.95, .descent = size * 0.25, .underline = size * 0.1,
                         .thickness = size / 15, .x_height = size / 2, .space = size / 2};
}

// Nothing has to be made ready.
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

void vtext_shape(vtext_text *t, int32_t start, int32_t end, uint16_t mark, int32_t like, vtext_glyphs *into) {
  const vtext_source *s = t->source;
  double x = 0;
  for (int32_t i = start; i < end; i++) {
    uint16_t c = s->units[i];
    if (low(c) || (c != '\t' && (vtext_is_control(c) || vtext_ends_line(c)))) continue;
    const vtext_run *r = &s->runs[vtext_run_at(s, i)];
    float wide = r->size / 2 + r->spacing;
    if (c == '\t') wide = (float)(((double)(int64_t)(x / s->tab) + 1) * s->tab - x);
    *vtext_more(into, 1) = (vtext_shaped){.face = r->face, .size = r->size, .glyph = c, .cluster = i, .advance = wide};
    x += (double)wide;
  }
  if (!mark) return;
  const vtext_run *r = &s->runs[vtext_run_at(s, like)];
  *vtext_more(into, 1) = (vtext_shaped){.face = r->face, .size = r->size, .glyph = mark, .cluster = like,
                                        .advance = r->size / 2, .flags = VTEXT_ADDED};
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

vtext_image vtext_glyph_box(int32_t face, double size, int32_t glyph, double scale, int32_t quarter) {
  (void)face, (void)size, (void)glyph, (void)scale, (void)quarter;
  static bool said;
  if (!said) fputs("velvet: text isn't drawn on Linux yet\n", stderr);
  said = true;
  return (vtext_image){0};
}

int32_t vtext_draw(int32_t face, double size, int32_t glyph, double scale, int32_t quarter, vtext_image image,
                   uint8_t *into, int64_t row) {
  (void)face, (void)size, (void)glyph, (void)scale, (void)quarter, (void)image, (void)into, (void)row;
  return 0;
}
