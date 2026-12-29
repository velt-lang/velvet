// The dialog in which the user chooses, without a system: which paths are told (native/chosen.c), and that each asking is answered once
// (native/common/choose.c). It says nothing when all is well. tests/chosen.test.velt builds it, with the compiler's checks of addresses
// where it has them.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../native/chosen.h"
#include "../native/common/common.h"

const vui_system vui_ghosts = {0};
static int told, wakes, fronts, begun;
static vui_event last;
void vui_push(vui_event e) {
  free(last.text);
  last = e;
  told++;
}
void vui_wake(void *context) {
  (void)context;
  wakes++;
}

static int failed;
static void is(const char *what, int32_t chosen, const char *text) {
  if (told == 1 && wakes == 1 && last.kind == VUI_CHOSEN && last.a == chosen &&
      (text ? last.text && !strcmp(last.text, text) : !last.text)) {
    told = wakes = 0;
    return;
  }
  printf("FAILED %s: %d told, %d wakes, %d %s\n", what, told, wakes, last.a, last.text ? last.text : "no text");
  failed = 1;
  told = wakes = 0;
}

static int begin(vui_window *w, int32_t flags, const char *title, const char *from) {
  (void)w, (void)title, (void)from;
  begun++;
  return !(flags & VUI_CHOOSE_MANY); // it can't do several
}
static void front(vui_window *w) {
  (void)w;
  fronts++;
}

int main(void) {
  static vui_window w;
  // Each alone, and none of them is UTF-8: cut, too long for what it says, a surrogate, beyond the last letter.
  static const char *const BAD[] = {"\x80", "/\xC3", "\xC0\xAF", "\xC1\xBF", "\xE0\x9F\xBF", "\xED\xA0\x80", "\xE2\x82",
                                    "\xE2\x82/", "\xF0\x8F\xBF\xBF", "\xF4\x90\x80\x80", "\xF5\x80\x80\x80", "\xFF", "", "a\nb"};
  for (size_t i = 0; i < sizeof BAD / sizeof *BAD; i++) {
    char what[32];
    snprintf(what, sizeof what, "bad path %d", (int)i);
    vui_push_chosen(&w, VUI_CHOSEN_PATHS, &BAD[i], 1);
    is(what, VUI_CHOSEN_CANNOT, NULL);
  }
  static const char *const SOME[] = {"/\xC2\x80", BAD[1], "/\xE0\xA0\x80\xED\x9F\xBF\xEF\xBF\xBF", NULL, "/\xF0\x90\x80\x80\xF4\x8F\xBF\xBF"};
  vui_push_chosen(&w, VUI_CHOSEN_PATHS, SOME, 5);
  is("good ones", VUI_CHOSEN_PATHS, "/\xC2\x80\n/\xE0\xA0\x80\xED\x9F\xBF\xEF\xBF\xBF\n/\xF0\x90\x80\x80\xF4\x8F\xBF\xBF\n");

  vui_system system = {0};
  w.on = &system;
  if (!vui_window_choose(&w, 0, "", "")) failed = printf("FAILED no dialog: 0\n");
  is("no dialog", VUI_CHOSEN_CANNOT, NULL);
  system.choose = begin;
  if (!vui_window_choose(&w, VUI_CHOOSE_MANY, "", "")) failed = printf("FAILED refused: 0\n");
  is("refused", VUI_CHOSEN_CANNOT, NULL);
  if (!vui_window_choose(&w, 0, "", "") || told) failed = printf("FAILED asked\n");
  if (vui_window_choose(&w, 0, "", "") || begun != 2) failed = printf("FAILED asked twice\n");
  system.choose_front = front;
  if (vui_window_choose(&w, 0, "", "") || fronts != 1 || told) failed = printf("FAILED to the front\n");
  if (vui_test_choose(&w, VUI_CHOSEN_NONE, "")) failed = printf("FAILED a test answers for a system\n");
  vui_told_chosen(&w, VUI_CHOSEN_NONE, NULL, 0);
  is("nothing chosen", VUI_CHOSEN_NONE, NULL);
  vui_told_chosen(&w, VUI_CHOSEN_NONE, NULL, 0);
  if (told) failed = printf("FAILED told twice\n");
  free(last.text);
  return failed != 0;
}
