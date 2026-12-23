// Tests: input told as the window systems tell it, and what a window is. Nothing here reaches another app.
#include <stdio.h>
#include <string.h>

#include "linux.h"

void vui_test_key(vui_window *w, int32_t key, const char *text, int32_t down, int32_t mods) {
  vui_told_key(w, vui_code_of(key), !!down, mods, text);
}
// What the tests hold down of the modifiers, in whichever window: Shift, Control, Alt, Super; left, right.
static int down_now[4][2];
void vui_test_modifier(vui_window *w, int32_t key, int32_t mods) {
  int right = key >= 344, kind = key - (right ? 344 : 340);
  if (kind < 0 || kind > 3) return;
  int32_t code = vui_code_of(key);
  for (int i = 0; i < 4; i++) {
    for (int k = 0; k < 2; k++) down_now[i][k] = (mods >> i & 1) && down_now[i][k] != (i == kind && k == right);
  }
  vui_told_key(w, code, down_now[kind][right], mods, "");
}
void vui_test_mouse(vui_window *w, int32_t button, int32_t down, double x, double y) {
  vui_test_click(w, button, down, x, y, 0, 1);
}
void vui_test_click(vui_window *w, int32_t button, int32_t down, double x, double y, int32_t mods, int32_t clicks) {
  vui_told_button(w, button, down, x, y, mods, clicks);
}
void vui_test_scroll(vui_window *w, double x, double y, double dx, double dy, int32_t phase) {
  int wheel = phase == VUI_PHASE_NONE;
  vui_told_scroll(w, (vui_event){.a = !wheel, .b = phase, .x = wheel ? dx * 16 : dx, .y = wheel ? dy * 16 : dy,
                                 .z = vui_now(), .at_x = x, .at_y = y});
}
const char *vui_test_cursor(vui_window *w) { return w->cursor; }
void vui_test_mouse_move(vui_window *w, double x, double y) { vui_told_pointer(w, x, y, 0, 1); }
void vui_test_mouse_delta(vui_window *w, double x, double y, double raw_x, double raw_y) {
  vui_told_delta(w, x, y, raw_x, raw_y, 0);
}
void vui_test_close(vui_window *w) { vui_told_close(w); }
// What asks every window to close: the session's end.
void vui_test_quit(void) {
  for (vui_window *w = vui_windows; w; w = w->next) vui_told_close(w);
}
void vui_test_minimise(vui_window *w, int32_t on) {
  w->minimised = on;
  vui_settle(w);
}
void vui_test_interrupt(vui_window *w, int32_t which, int32_t on) {
  if (which == 0) {
    vui_menu(on);
  } else if (which == 1 || which == 2) {
    *(which == 1 ? &w->covered : &w->away) = on;
    vui_keyboard(w);
  } // 3: a ghost listens to no one
}

static char words[512];
const char *vui_test_state(vui_window *w) {
  static const char *const looks[] = {"title and buttons", "buttons", "nothing"};
  int behind = 0;
  for (vui_window *o = w->next; o; o = o->next) behind += o->visible;
  snprintf(words, sizeof words,
           "minimum %gx%g; %s; in front of %d; dragged %d; changes %d; asked %d; pointer %s, %s, at %g,%g; frames %s",
           w->min_width, w->min_height, looks[w->title_bar], behind, w->dragged, w->changes, w->asked,
           vui_ghost_pointer.hidden ? "hidden" : "shown", vui_ghost_pointer.parted ? "parted" : "with the mouse",
           vui_ghost_pointer.x, vui_ghost_pointer.y, w->resizing ? "with the resize" : "on their own");
  return words;
}

// A live resize, played: the sizes come one after another outside the program's turn.
static struct {
  double from_w, from_h, to_w, to_h, interval;
  int32_t steps;
} live;
static char times[4096];
static void resize_step(vui_window *w, int32_t i) {
  w->resizing = 1;
  double part = (double)i / live.steps, began = vui_now();
  vui_told_size(w, live.from_w + (live.to_w - live.from_w) * part, live.from_h + (live.to_h - live.from_h) * part,
                w->scale);
  size_t n = strlen(times);
  snprintf(times + n, sizeof times - n, "%.3f ", (vui_now() - began) * 1000);
  // The program may have closed it in the step: then nothing of `w` is left.
  for (vui_window *o = vui_windows; o != w; o = o->next) if (!o) return;
  if (i < live.steps) {
    if (live.interval > 0) vui_after(live.interval, w, resize_step, i + 1);
    else resize_step(w, i + 1);
    return;
  }
  w->resizing = 0;
  vui_event e = vui_event_of(w, VUI_RESIZE);
  e.x = w->width;
  e.y = w->height;
  e.z = w->scale;
  vui_push(e);
  vui_wake(NULL);
}
void vui_test_live_resize(vui_window *w, double width, double height, int32_t steps, double interval) {
  times[0] = 0;
  live.from_w = w->width;
  live.from_h = w->height;
  live.to_w = width;
  live.to_h = height;
  live.steps = steps;
  live.interval = interval;
  vui_after(0, w, resize_step, 1);
}
const char *vui_test_resize_times(void) { return times; }

// Input methods, not yet (epic E14, task 4).
void vui_test_ime(vui_window *w, int32_t call, const char *text, int64_t from, int64_t to, int64_t replace_from,
                  int64_t replace_to, int64_t clause_from, int64_t clause_to) {
  (void)w; (void)call; (void)text; (void)from; (void)to;
  (void)replace_from; (void)replace_to; (void)clause_from; (void)clause_to;
}
void vui_test_ime_run(vui_window *w) { (void)w; }
const char *vui_test_ime_state(vui_window *w, int64_t from, int64_t to) {
  (void)w; (void)from; (void)to;
  return "not yet";
}
const char *vui_test_ime_rect(vui_window *w) { (void)w; return "not yet"; }
