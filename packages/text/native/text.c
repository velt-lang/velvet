// text.h but for its layouts (kept.c): faces, the marks in a text, and pictures of glyphs.
#include "text.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "brought.h"
#include "common.h"

// The faces asked for: a table with open places, never more than half full.
typedef struct asked {
  char *families;  // NULL: free
  int32_t weight, italic, face;
} asked;

static asked *table;
static uint32_t table_size, table_count;

static uint32_t hash_of(const char *families, int32_t weight, int32_t italic) {
  uint32_t h = 2166136261u ^ (uint32_t)(weight * 2 + (italic ? 1 : 0));
  for (const char *c = families; *c; c++) h = (h ^ (uint8_t)*c) * 16777619u;
  return h ^ h >> 15;
}

// The place these arguments have, or would have.
static asked *place_of(const char *families, int32_t weight, int32_t italic) {
  uint32_t i = hash_of(families, weight, italic) & (table_size - 1);
  for (;; i = (i + 1) & (table_size - 1)) {
    asked *a = &table[i];
    if (!a->families || (a->weight == weight && a->italic == italic && !strcmp(a->families, families))) return a;
  }
}

static void make_room(void) {
  if (table_count * 2 < table_size) return;
  asked *old = table;
  uint32_t size = table_size;
  table_size = size ? size * 2 : 64;
  table = calloc(table_size, sizeof *table);
  for (uint32_t i = 0; i < size; i++) {
    if (old[i].families) *place_of(old[i].families, old[i].weight, old[i].italic) = old[i];
  }
  free(old);
}

static char *copy_of(const char *s) {
  size_t n = strlen(s) + 1;
  return memcpy(malloc(n), s, n);
}

static bool is_blank(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; }

static int32_t first_of(const char *families, int32_t weight, int32_t italic) {
  char name[256];
  for (const char *at = families; *at;) {
    const char *end = strchr(at, ','), *next;
    if (!end) end = at + strlen(at);
    next = *end ? end + 1 : end;
    while (at < end && is_blank(*at)) at++;
    while (end > at && is_blank(end[-1])) end--;
    if (end - at >= 2 && (*at == '"' || *at == '\'') && end[-1] == *at) at++, end--;
    size_t n = (size_t)(end - at);
    if (n > 0 && n < sizeof name) {
      memcpy(name, at, n);
      name[n] = 0;
      int32_t face = vtext_brought(name, weight, italic);
      if (face < 0) face = vtext_find(name, weight, italic);
      if (face >= 0) return face;
    }
    at = next;
  }
  return vtext_find("", weight, italic);
}

int32_t vtext_face(const char *families, int32_t weight, int32_t italic) {
  weight = weight < 1 ? 1 : weight > 1000 ? 1000 : weight;
  italic = italic ? 1 : 0;
  vtext_lock();
  make_room();
  asked *a = place_of(families, weight, italic);
  if (!a->families) {
    *a = (asked){copy_of(families), weight, italic, first_of(families, weight, italic)};
    table_count++;
  }
  int32_t face = a->face;
  vtext_unlock();
  return face;
}

// A family that wasn't there may be now.
static void ask_again(void) {
  for (uint32_t i = 0; i < table_size; i++) {
    free(table[i].families);
    table[i].families = NULL;
  }
  table_count = 0;
}

int32_t vtext_add_font(const char *path) {
  vtext_lock();
  int32_t added = vtext_add(path);
  if (added) ask_again();
  vtext_unlock();
  return added;
}

int32_t vtext_add_font_bytes(const uint8_t *bytes, int64_t size, int32_t index, const char *family, int32_t weight, int32_t least, int32_t most,
                             int32_t italic) {
  vtext_lock();
  int32_t added = vtext_bring(bytes, size, index, family, weight, least, most, italic != 0);
  if (added == 1) ask_again();
  vtext_unlock();
  return added;
}

int32_t vtext_can_hyphenate(const char *language) {
  vtext_lock();
  int32_t can = language[0] && vtext_hyphenates(language);
  vtext_unlock();
  return can;
}

double vtext_sane(double size) { return !isfinite(size) ? 14 : size < 0.01 ? 0.01 : size > 1e6 ? 1e6 : size; }

vtext_metrics vtext_metrics_of(int32_t face, double size) {
  vtext_lock();
  vtext_metrics m = vtext_face_metrics(face, vtext_sane(size));
  vtext_unlock();
  return m;
}

void vtext_breaks(const char *text, int64_t bytes, uint8_t *into) {
  int32_t length;
  uint16_t *u = vtext_utf16(text, bytes, &length);
  vtext_lock();
  uint8_t *marks = vtext_marked(u, length, VTEXT_GRAPHEME | VTEXT_SEGMENT | VTEXT_WORD);
  vtext_unlock();
  memcpy(into, marks, (size_t)length + 1);
  free(marks);
  free(u);
}

vtext_image vtext_picture(int32_t face, double size, int32_t glyph, double scale, int32_t quarter) {
  if (!isfinite(size) || !isfinite(scale) || size <= 0 || scale <= 0) return (vtext_image){0};
  vtext_lock();
  vtext_image i = vtext_glyph_box(face, vtext_sane(size), glyph, scale, quarter);
  vtext_unlock();
  return i;
}

int32_t vtext_pixels(int32_t face, double size, int32_t glyph, double scale, int32_t quarter, vtext_image image,
                     uint8_t *into) {
  int64_t row = (int64_t)image.width * (image.color ? 4 : 1);
  vtext_lock();
  int32_t drawn = vtext_draw(face, vtext_sane(size), glyph, scale, quarter, image, into, row);
  vtext_unlock();
  return drawn;
}
