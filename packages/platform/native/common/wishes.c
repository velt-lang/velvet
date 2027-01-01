// What the user wants of all programs, and who draws a title bar.
#include <stddef.h>

#include "common.h"

// Each as it was told, and as a test plays it (REALLY: it doesn't).
enum { REALLY = -2 };
typedef struct {
  int32_t kind;
  int32_t (*ask)(void);
  int32_t played, told;
} wish;
static wish motion = {VUI_LESS_MOTION, vui_os_less_motion, REALLY, 0};
static wish dark = {VUI_DARK, vui_os_dark, REALLY, 0};
static wish accent = {VUI_ACCENT, vui_os_accent, REALLY, -1};

static int32_t now(const wish *of) { return of->played == REALLY ? of->ask() : of->played; }
static void look(wish *of) {
  int32_t is = now(of);
  if (is == of->told) return;
  of->told = is;
  for (vui_window *w = vui_windows; w; w = w->next) {
    vui_event e = vui_event_of(w, of->kind);
    e.a = is;
    vui_push(e);
  }
  vui_wake(NULL);
}
static void play(wish *of, int32_t as) {
  of->played = as;
  look(of);
}
void vui_wishes_begin(void) {
  wish *all[] = {&motion, &dark, &accent};
  for (int i = 0; i < 3; i++) {
    all[i]->played = REALLY;
    all[i]->told = now(all[i]);
  }
}
void vui_told_wishes(void) {
  look(&motion);
  look(&dark);
  look(&accent);
}

int32_t vui_less_motion(void) { return now(&motion); }
int32_t vui_dark(void) { return now(&dark); }
int32_t vui_accent(void) { return now(&accent); }
void vui_test_less_motion(int32_t on) { play(&motion, on < 0 ? REALLY : on); }
void vui_test_dark(int32_t on) { play(&dark, on < 0 ? REALLY : on); }
void vui_test_accent(int32_t rgb) { play(&accent, rgb); }

#ifdef __APPLE__ // iOS: the keyboards of an iPad
int32_t vui_main_modifier(void) { return 8; } // Command
#else
int32_t vui_main_modifier(void) { return 2; } // Control
#endif
int32_t vui_draws_title_buttons(void) { return 0; }
void vui_window_title_buttons(vui_window *w, double room[3]) { (void)w, room[0] = room[1] = room[2] = 0; }
int32_t vui_window_has_title_bar(vui_window *w) { return w->title_bar != 2 && w->on->has_bar(w); }
