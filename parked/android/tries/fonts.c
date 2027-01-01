// parked/android (not part of the product): what Android says of its fonts to C, in place of fontconfig: every font with its file, weight, languages and
// axes (ASystemFontIterator), and the one it takes for a text (AFontMatcher). The list runs by itself in a shell. The matcher ends such a process (seen on Android 11: a null in
// the system's minikin), as its fonts are set up by an app's Java: so with -DIN_APP this is a library's `try_fonts`, called from an app, and writes into
// the log.
#include <android/font.h>
#include <android/font_matcher.h>
#include <android/system_fonts.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#ifdef IN_APP
#include <android/log.h>
#define printf(...) __android_log_print(ANDROID_LOG_INFO, "velvet", __VA_ARGS__)
#endif

static double ms(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return (double)t.tv_sec * 1e3 + (double)t.tv_nsec / 1e6;
}
static void match(const char *family, const char *languages, const char *what, const uint16_t *text, uint32_t length, uint16_t weight) {
  AFontMatcher *m = AFontMatcher_create();
  AFontMatcher_setStyle(m, weight, false);
  AFontMatcher_setLocales(m, languages);
  uint32_t run = 0;
  double began = ms();
  AFont *f = AFontMatcher_match(m, family, text, length, &run);
  double took = ms() - began;
  printf("%-10s %-6s %-8s %3d: %s #%zu, weight %d, %u of %u units, %.2f ms\n", family, languages, what, weight, AFont_getFontFilePath(f),
         AFont_getCollectionIndex(f), AFont_getWeight(f), run, length, took);
  AFont_close(f);
  AFontMatcher_destroy(m);
}
static void list(void) {
  double began = ms();
  ASystemFontIterator *all = ASystemFontIterator_open();
  int fonts = 0, with_axes = 0;
  for (AFont *f; (f = ASystemFontIterator_next(all)); AFont_close(f), fonts++) {
    size_t axes = AFont_getAxisCount(f);
    with_axes += axes > 0;
    if (!strstr(AFont_getFontFilePath(f), "Roboto") && !strstr(AFont_getFontFilePath(f), "CJK")) continue;
    const char *languages = AFont_getLocale(f);
    printf("%s #%zu, weight %d%s, %s, %zu axes\n", AFont_getFontFilePath(f), AFont_getCollectionIndex(f), AFont_getWeight(f),
           AFont_isItalic(f) ? " italic" : "", languages ? languages : "-", axes);
  }
  ASystemFontIterator_close(all);
  printf("%d fonts, %d with axes, %.1f ms\n", fonts, with_axes, ms() - began);
}
void try_fonts(void);
void try_fonts(void) {
  list();
  static const uint16_t latin[] = {'A', 'b'}, han[] = {0x76F4}, arabic[] = {0x0633}, emoji[] = {0xD83D, 0xDE00}, both[] = {'A', 0x76F4};
  match("sans-serif", "en", "Ab", latin, 2, 400);
  match("sans-serif", "en", "Ab", latin, 2, 700);
  match("serif", "en", "Ab", latin, 2, 400);
  match("monospace", "en", "Ab", latin, 2, 400);
  match("sans-serif", "ja", "U+76F4", han, 1, 400);
  match("sans-serif", "zh-Hans", "U+76F4", han, 1, 400);
  match("sans-serif", "ar", "U+0633", arabic, 1, 400);
  match("sans-serif", "en", "emoji", emoji, 2, 400);
  match("sans-serif", "en", "A+U+76F4", both, 2, 400);
}
#ifndef IN_APP
int main(void) {
  list();
  return 0;
}
#endif
