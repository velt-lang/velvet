// What a text is made of, whatever the OS: its UTF-16 units, what kind each is, its runs, paragraphs and graphemes.
#include "common.h"

#include <stdlib.h>

uint16_t *vtext_utf16(const char *text, int64_t bytes, int32_t *length) {
  const uint8_t *s = (const uint8_t *)text;
  // Never more units than bytes.
  uint16_t *u = malloc(((size_t)bytes + 1) * sizeof *u);
  int32_t n = 0;
  for (int64_t i = 0; i < bytes;) {
    uint32_t c = s[i];
    int more = c < 0x80 ? 0 : c < 0xE0 ? 1 : c < 0xF0 ? 2 : 3;
    if (more) c &= 0x3Fu >> more;
    if (i + more >= bytes) more = (int)(bytes - i - 1);
    for (int k = 1; k <= more; k++) c = c << 6 | (s[i + k] & 0x3F);
    i += more + 1;
    if (c >= 0x10000) {
      u[n++] = (uint16_t)(0xD7C0 + (c >> 10));
      u[n++] = (uint16_t)(0xDC00 | (c & 0x3FF));
    } else {
      u[n++] = (uint16_t)c;
    }
  }
  *length = n;
  return u;
}

bool vtext_is_space(uint16_t c) {
  return c == 0x20 || (c >= 0x09 && c <= 0x0D) || c == 0x85 || c == 0xA0 || c == 0x1680 ||
         (c >= 0x2000 && c <= 0x200A) || c == 0x2028 || c == 0x2029 || c == 0x202F || c == 0x205F ||
         c == 0x3000;
}

bool vtext_ends_line(uint16_t c) {
  return (c >= 0x0A && c <= 0x0D) || c == 0x85 || c == 0x2028 || c == 0x2029;
}

bool vtext_ends_paragraph(uint16_t c) {
  return vtext_ends_line(c) && c != 0x0B && c != 0x0C && c != 0x2028;
}

bool vtext_is_control(uint16_t c) {
  return c < 0x20 || (c >= 0x7F && c < 0xA0) || c == 0xAD || c == 0x61C || c == 0x180E || c == 0x200B ||
         c == 0x200E || c == 0x200F || (c >= 0x2028 && c <= 0x202E) || (c >= 0x2060 && c <= 0x206F) ||
         c == 0xFEFF;
}

int32_t vtext_run_at(const vtext_source *s, int32_t at) {
  int32_t low = 0, high = s->run_count - 1;
  while (low < high) {
    int32_t middle = (low + high + 1) / 2;
    if (s->run_starts[middle] <= at) low = middle;
    else high = middle - 1;
  }
  return low;
}

const vtext_paragraph *vtext_paragraph_at(const vtext_source *s, int32_t at) {
  int32_t low = 0, high = s->paragraph_count - 1;
  while (low < high) {
    int32_t middle = (low + high + 1) / 2;
    if (s->paragraphs[middle].start <= at) low = middle;
    else high = middle - 1;
  }
  return &s->paragraphs[low];
}

// Thai's and Lao's AM, which some systems part from its letter.
static bool is_am(uint16_t c) { return c == 0xE33 || c == 0xEB3; }

uint8_t *vtext_marked(const uint16_t *u, int32_t length, int32_t which) {
  uint8_t *marks = calloc((size_t)length + 1, 1);
  if (length) vtext_marks(u, length, "", which, marks);
  for (int32_t i = 1; i < length; i++) {
    bool alone = vtext_is_control(u[i]) || vtext_is_control(u[i - 1]);
    if (u[i - 1] == '\r' && u[i] == '\n') marks[i] &= (uint8_t)~VTEXT_GRAPHEME;
    else if (alone) marks[i] |= VTEXT_GRAPHEME;
    else if (is_am(u[i])) marks[i] &= (uint8_t)~VTEXT_GRAPHEME;
  }
  // The text's two ends.
  marks[0] |= which & (VTEXT_GRAPHEME | VTEXT_SEGMENT);
  marks[length] |= which & (VTEXT_GRAPHEME | VTEXT_SEGMENT);
  return marks;
}
