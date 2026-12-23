// What the user wants of all programs, and who draws a title bar.
#include <stddef.h>

#include "common.h"

static int32_t played = -1; // by a test; -1: it isn't

int32_t vui_less_motion(void) { return played < 0 ? vui_os_less_motion() : played; }
static int32_t told;
void vui_wishes_begin(void) {
  played = -1;
  told = vui_less_motion();
}
void vui_told_less_motion(void) {
  if (vui_less_motion() == told) return;
  told = !told;
  for (vui_window *w = vui_windows; w; w = w->next) {
    vui_event e = vui_event_of(w, VUI_LESS_MOTION);
    e.a = told;
    vui_push(e);
  }
  vui_wake(NULL);
}

void vui_test_less_motion(int32_t on) {
  played = on;
  vui_told_less_motion();
}

int32_t vui_main_modifier(void) { return 2; } // Control
int32_t vui_draws_title_buttons(void) { return 0; }
int32_t vui_window_has_title_bar(vui_window *w) { return w->title_bar != 2 && w->on->has_bar(w); }
