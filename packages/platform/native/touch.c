// Fingers on a touch screen: which number each has, and that every one that began ends.
#include "touch.h"

#include <stddef.h>

enum { FINGERS = 16 }; // more than anybody has; the seventeenth isn't told
typedef struct {
  vui_window *w; // NULL: this number is free
  int64_t id;
  double x, y, width;
  int32_t mods;
} finger;
static finger fingers[FINGERS];

static void push(int32_t n, int32_t what, double time) {
  const finger *f = &fingers[n];
  vui_push((vui_event){.kind = VUI_TOUCH, .a = n, .b = what, .c = f->mods, .x = f->x, .y = f->y, .z = time,
                       .w = f->width, .window = f->w});
  vui_wake(NULL);
}

void vui_told_touch(vui_window *w, int64_t id, int32_t what, double x, double y, double width, int32_t mods) {
  vui_told_touch_at(w, id, what, x, y, width, mods, vui_now());
}
void vui_told_touch_at(vui_window *w, int64_t id, int32_t what, double x, double y, double width, int32_t mods, double time) {
  int32_t n = 0;
  while (n < FINGERS && !(fingers[n].w && fingers[n].id == id)) n++;
  if (what == VUI_TOUCH_BEGIN) {
    // Down again without having been up: the system forgot to say.
    if (n < FINGERS) {
      push(n, VUI_TOUCH_CANCEL, time);
      fingers[n].w = NULL;
    }
    if (!vui_has_input(w)) return;
    for (n = 0; n < FINGERS && fingers[n].w; n++) {
    }
    if (n == FINGERS) return;
    fingers[n] = (finger){.w = w, .id = id};
  }
  if (n == FINGERS) return;
  finger *f = &fingers[n];
  if (what == VUI_TOUCH_MOVE && f->x == x && f->y == y) return;
  *f = (finger){.w = f->w, .id = id, .x = x, .y = y, .width = width, .mods = mods};
  push(n, what, time);
  if (what == VUI_TOUCH_END || what == VUI_TOUCH_CANCEL) f->w = NULL;
}

void vui_touch_cancel(vui_window *w) {
  for (int32_t n = 0; n < FINGERS; n++) {
    if (!fingers[n].w || (w && fingers[n].w != w)) continue;
    push(n, VUI_TOUCH_CANCEL, vui_now());
    fingers[n].w = NULL;
  }
}
void vui_touch_forget(vui_window *w) {
  for (int32_t n = 0; n < FINGERS; n++) if (fingers[n].w == w) fingers[n].w = NULL;
}
int vui_touching(const vui_window *w) {
  for (int32_t n = 0; n < FINGERS; n++) if (fingers[n].w == w) return 1;
  return 0;
}

void vui_test_touch(vui_window *w, int32_t id, int32_t what, double x, double y) {
  vui_told_touch(w, id, what, x, y, 0, 0);
}
