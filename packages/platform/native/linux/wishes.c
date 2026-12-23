// What the user wants of all programs, and who draws a title bar. Stand-ins, but for the test's: neither the desktop's
// settings nor a window system are asked yet.
#include <stddef.h>

#include "linux.h"

static int32_t played = -1; // by a test; -1: it isn't

int32_t vui_less_motion(void) { return played > 0; }
void vui_test_less_motion(int32_t on) {
  int32_t was = vui_less_motion();
  played = on;
  if (vui_less_motion() == was) return;
  for (vui_window *w = vui_windows; w; w = w->next) {
    vui_event e = vui_event_of(w, VUI_LESS_MOTION);
    e.a = vui_less_motion();
    vui_push(e);
  }
  vui_wake(NULL);
}

int32_t vui_main_modifier(void) { return 2; } // Control
int32_t vui_draws_title_buttons(void) { return 0; }
int32_t vui_window_has_title_bar(vui_window *w) {
  (void)w;
  return 0;
}
void vui_window_set_title_parts(vui_window *w, const double *buttons, const double *captions, int32_t count) {
  (void)w, (void)buttons, (void)captions, (void)count; // with the window
}
