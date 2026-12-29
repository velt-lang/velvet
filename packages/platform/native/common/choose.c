// The system's dialog in which the user chooses files or a folder: that a window has one at a time, and that each is answered once.
#include "common.h"

#include "../chosen.h"

int32_t vui_window_choose(vui_window *w, int32_t flags, const char *title, const char *from) {
  if (w->choosing) {
    if (w->on->choose_front) w->on->choose_front(w);
    return 0;
  }
  w->choosing = 1;
  if (!w->on->choose || !w->on->choose(w, flags, title, from)) vui_told_chosen(w, VUI_CHOSEN_CANNOT, NULL, 0);
  return 1;
}
void vui_told_chosen(vui_window *w, int32_t chosen, const char *const *paths, int64_t count) {
  if (!w->choosing) return;
  w->choosing = 0;
  vui_push_chosen(w, chosen, paths, count);
}

int32_t vui_test_choose(vui_window *w, int32_t chosen, const char *marked) {
  if (w->on != &vui_ghosts || !w->choosing) return 0;
  w->choosing = 0;
  vui_push_chosen_marked(w, chosen, marked);
  return 1;
}
