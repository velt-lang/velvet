// text (internal): what native/linux promises and no test in Velt can see. linux.test.velt builds and runs it, once as it
// is, and once with "without", where the system has no ICU. Prints what doesn't hold, and gives 1.
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../native/text.h"

static bool without;
static void *open_library(const char *file, int how) { return without && strstr(file, "libicu") ? NULL : dlopen(file, how); }
#define dlopen open_library
#include "../../native/linux/marks.c"
#undef dlopen

static int wrong;
static int32_t length_of(const char *text) {
  int32_t n = 0;
  for (; *text; text++) n += (uint8_t)*text >= 0xF0 ? 2 : ((uint8_t)*text & 0xC0) != 0x80;
  return n;
}
// The clusters of a text in one line as they are seen, and its marks: with and without ICU the same, in simple texts (`marks` NULL: they differ).
static void check(const char *text, const char *order, const char *marks) {
  int32_t n = length_of(text);
  vtext_run run = {.length = n, .face = vtext_face("", 400, 0), .size = 16};
  vtext_layout *l = vtext_layout_new(text, (int64_t)strlen(text), &run, 1, "", (vtext_options){.tab = 50, .wrap = 1});
  vtext_info i = vtext_layout_info(l);
  vtext_glyph *g = malloc(sizeof *g * (size_t)(i.glyphs + 1));
  vtext_place *p = malloc(sizeof *p * (size_t)(i.glyphs + 1));
  vtext_line *lines = malloc(sizeof *lines * (size_t)(i.lines + 1));
  vtext_layout_copy(l, g, p, lines);
  char seen[256] = "", found[64] = "";
  for (int32_t k = 0; k < i.glyphs; k++) sprintf(seen + strlen(seen), "%d ", g[k].cluster);
  uint8_t into[64] = {0};
  vtext_breaks(text, (int64_t)strlen(text), into);
  for (int32_t k = 0; k <= n; k++) found[k] = (char)('0' + into[k]);
  if (strcmp(seen, order) || (marks && strcmp(found, marks))) {
    wrong = 1;
    printf("%s: %s %s, not %s %s\n", text, seen, found, order, marks ? marks : "");
  }
  vtext_layout_free(l);
  free(g);
  free(p);
  free(lines);
}

// A picture is clear all round, and in colour no more than its alpha.
static void check_picture(const char *text, double size, bool color) {
  int32_t n = length_of(text);
  vtext_run run = {.length = n, .face = vtext_face("", 400, 0), .size = (float)size};
  vtext_layout *l = vtext_layout_new(text, (int64_t)strlen(text), &run, 1, "", (vtext_options){.tab = 50});
  vtext_glyph g[8];
  vtext_place p[8];
  vtext_line line[2];
  if (vtext_layout_info(l).glyphs > 8) return;
  vtext_layout_copy(l, g, p, line);
  for (int32_t quarter = 0; quarter < 4; quarter++) {
    vtext_image i = vtext_picture(g[0].face, size, g[0].glyph, 1.5, quarter);
    size_t bytes = i.color ? 4 : 1, row = (size_t)i.width * bytes, all = row * (size_t)i.height;
    uint8_t *pixels = calloc(all + 1, 1);
    long edge = 0, inside = 0, over = 0;
    int32_t drawn = vtext_pixels(g[0].face, size, g[0].glyph, 1.5, quarter, i, pixels);
    for (size_t k = 0; k < all; k++) {
      size_t x = k % row / bytes, y = k / row;
      if (!x || !y || x + 1 == (size_t)i.width || y + 1 == (size_t)i.height) edge += pixels[k];
      inside += pixels[k];
      if (i.color) over += pixels[k] > pixels[k / 4 * 4 + 3];
    }
    if (!drawn || edge || !inside || over || i.color != color) {
      wrong = 1;
      printf("%s at %g: drawn %d, at its edge %ld, in it %ld, over its alpha %ld, color %d\n", text, size, drawn, edge, inside,
             over, i.color);
    }
    free(pixels);
  }
  vtext_layout_free(l);
}

int main(int count, char **words) {
  without = count > 1 && !strcmp(words[1], "without");
  check("abc אבג def", "0 1 2 3 6 5 4 7 8 9 10 ", "711371137113");
  check("אב 12 גד", "7 6 5 3 4 2 1 0 ", "713713713");
  check("שלום! abc", "6 7 8 5 4 3 2 1 0 ", "7111337113");
  check("שלום 12-34 x", "11 10 5 6 7 8 9 4 3 2 1 0 ", "7111371371373");
  check("مرحبا 12-34 3.5", "12 13 14 11 9 10 8 6 7 5 4 3 2 1 0 ", NULL);
  if (icu() == without) wrong = 1, puts("ICU: this machine has none, or it was found all the same");
  static const double sizes[] = {0.7, 9, 16, 300};
  for (int i = 0; i < 4; i++) {
    check_picture("g", sizes[i], false);
    check_picture("🎉", sizes[i], true);
  }
  return wrong;
}
