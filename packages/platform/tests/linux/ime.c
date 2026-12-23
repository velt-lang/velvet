// platform (internal): native/common/ime.c where an input method or another program is at fault: bytes that are no UTF-8,
// a hundred answers to one key, a selection between the halves of a character. linux.test.velt builds and runs it with all
// of native/common and native/linux.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../native/common/common.h"

static int wrong;
#define HOLDS(what) ((what) ? (void)0 : (void)(wrong = 1, printf("line %d: not %s\n", __LINE__, #what)))
#define X "\xEF\xBF\xBD"

static void becomes(int line, const char *text, const char *valid) {
  char *is = vui_valid(text);
  if (strcmp(is, valid)) wrong = 1, printf("line %d: \"%s\", not \"%s\"\n", line, is, valid);
  free(is);
}
#define BECOMES(text, valid) becomes(__LINE__, text, valid)

static const vui_span NONE = {-1, -1};
static int many(vui_window *w) {
  char text[8];
  for (int i = 0; i < 100; i++) snprintf(text, sizeof text, "%d", i), vui_told_insert(w, text, NONE);
  return 0;
}

int main(void) {
  // What is UTF-8 stays, from each length's first to its last.
  BECOMES("a\x7F\xC2\x80\xDF\xBF\xE0\xA0\x80\xED\x9F\xBF\xEE\x80\x80\xF0\x90\x80\x80\xF4\x8F\xBF\xBF",
          "a\x7F\xC2\x80\xDF\xBF\xE0\xA0\x80\xED\x9F\xBF\xEE\x80\x80\xF0\x90\x80\x80\xF4\x8F\xBF\xBF");
  // A byte that begins nothing never ends the text, nor becomes another letter.
  BECOMES("a\x80\x80" "bcd", "a" X X "bcd");
  BECOMES("\xA0\xA9 rest", X X " rest");
  BECOMES("caf\xE9 na\xEFve", "caf" X " na" X "ve");
  // Longer ways to write a character, halves of a pair, and beyond the last character.
  BECOMES("x\xC0\x80y\xE0\x80\xAFz\xF0\x80\x80\xAF", "x" X X "y" X X X "z" X X X X);
  BECOMES("\xED\xA0\x80|\xF4\x90\x80\x80|\xF5|\xFF", X X X "|" X X X X "|" X "|" X);
  // Cut off: one for what was there.
  BECOMES("\xE6\x97|\xF0\x9F\x8E", X "|" X);

  vui_begin();
  vui_test_ghosts(1);
  vui_window *w = vui_window_open("", 0, 0, 100, 100, 0, 0);
  vui_window_set_text_input(w, 1, 0, 0, 1, 10, "", 0, 0, 0);
  while (vui_next_event().kind) {
  }
  // One key, and what comes of it in its order.
  vui_key_through(w, 30, 1, 0, many);
  int next = 0;
  for (vui_event e; (e = vui_next_event()).kind;) if (e.kind == VUI_COMMIT && atoi(e.text) == next) next++;
  HOLDS(next == 100);

  // A long text of pairs, with every selection's ends in it, also between two halves.
  enum { PAIRS = 1000 };
  char *text = malloc(PAIRS * 4 + 1);
  for (int i = 0; i < PAIRS; i++) strcpy(text + 4 * i, "\xF0\x9F\x8E\x89");
  for (int from = 0; from < 2 * PAIRS; from += 7) {
    for (int long_ = 0; long_ < 1300 && from + long_ <= 2 * PAIRS; long_ += 11) { // 649 among them, the longest that is told
      vui_window_set_text_input(w, 1, 0, 0, 1, 10, text, 0, from, from + long_);
      vui_span s = NONE;
      char *around = vui_ime_around(w, 3900, &s);
      if (!around) continue;
      int64_t n = (int64_t)strlen(around);
      if (n > 3900 || s.from < 0 || s.from > s.to || s.to > n) wrong = 1, printf("%d+%d: %d to %d of %d\n", from, long_, (int)s.from, (int)s.to, (int)n);
      // No half where it was cut.
      if (strstr(around, X)) wrong = 1, printf("%d+%d: cut inside a character\n", from, long_), from = 2 * PAIRS;
      free(around);
    }
  }
  free(text);
  vui_window_close(w);
  vui_end();
  return wrong;
}
