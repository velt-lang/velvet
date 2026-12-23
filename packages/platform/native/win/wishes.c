// Windows: what the user wants of all programs. Less motion is its setting "Animation effects", turned off.
#include "win.h"

static int32_t played = -1; // by a test; -1: it isn't
static int32_t told = -1;   // what windows know; -1: nobody asked yet

int32_t vui_less_motion(void) {
  if (played >= 0) return played;
  BOOL animate = TRUE;
  SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &animate, 0);
  return !animate;
}

void vui_wishes_look(void) {
  int32_t now = vui_less_motion();
  if (now == told) return;
  int first = told < 0;
  told = now;
  if (first) return;
  for (vui_window *w = vui_front; w; w = w->next) {
    vui_event e = vui_event_of(w, VUI_LESS_MOTION);
    e.a = now;
    vui_push(e);
  }
  vui_wake(NULL);
}
void vui_test_less_motion(int32_t on) {
  vui_wishes_look(); // what it is before
  played = on;
  vui_wishes_look();
}

int32_t vui_main_modifier(void) { return 2; } // Control
