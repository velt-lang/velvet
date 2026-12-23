// Fingers on a touch screen on Wayland: wl_touch. The compositor makes no mouse of them.
#include "libs.h"
#include "linux.h"

#include "../touch.h"

static struct wl_touch *touch;
// How wide each finger lies, which comes apart from where it is, and whose title bar it is on.
enum { FINGERS = 16 };
static struct {
  int32_t id;
  vui_window *w; // NULL: this place is free
  double x, y, width;
  int bar;
} fingers[FINGERS];

static int find(int32_t id) {
  for (int i = 0; i < FINGERS; i++) if (fingers[i].w && fingers[i].id == id) return i;
  return -1;
}
static void tell(int i, int32_t what) {
  if (fingers[i].bar) vui_bar_touch(fingers[i].w, i, what, fingers[i].x, fingers[i].y);
  else vui_told_touch(fingers[i].w, fingers[i].id, what, fingers[i].x, fingers[i].y, fingers[i].width, vui_wayland_mods());
}
static void lands(void *data, struct wl_touch *t, uint32_t serial, uint32_t time, struct wl_surface *s, int32_t id, wl_fixed_t x,
                  wl_fixed_t y) {
  (void)data; (void)t; (void)time;
  vui_window *w = vui_wayland_window(s);
  int i = find(id);
  for (int k = 0; i < 0 && k < FINGERS; k++) if (!fingers[k].w) i = k;
  if (!w || i < 0) return;
  // To move the window by, or to copy with.
  vui_wayland_pressed(serial);
  fingers[i].id = id;
  fingers[i].w = w;
  fingers[i].x = wl_fixed_to_double(x);
  fingers[i].y = wl_fixed_to_double(y);
  fingers[i].width = 0;
  fingers[i].bar = vui_bar_touch(w, i, VUI_TOUCH_BEGIN, fingers[i].x, fingers[i].y);
  if (!fingers[i].bar) tell(i, VUI_TOUCH_BEGIN);
}
static void lifts(void *data, struct wl_touch *t, uint32_t serial, uint32_t time, int32_t id) {
  (void)data; (void)t; (void)serial; (void)time;
  int i = find(id);
  if (i < 0) return;
  tell(i, VUI_TOUCH_END);
  fingers[i].w = NULL;
}
static void moves(void *data, struct wl_touch *t, uint32_t time, int32_t id, wl_fixed_t x, wl_fixed_t y) {
  (void)data; (void)t; (void)time;
  int i = find(id);
  if (i < 0) return;
  fingers[i].x = wl_fixed_to_double(x);
  fingers[i].y = wl_fixed_to_double(y);
  tell(i, VUI_TOUCH_MOVE);
}
static void frame(void *data, struct wl_touch *t) { (void)data; (void)t; }
static void cancel(void *data, struct wl_touch *t) {
  (void)data; (void)t;
  for (int i = 0; i < FINGERS; i++) {
    if (fingers[i].w) tell(i, VUI_TOUCH_CANCEL);
    fingers[i].w = NULL;
  }
}
static void shape(void *data, struct wl_touch *t, int32_t id, wl_fixed_t major, wl_fixed_t minor) {
  (void)data; (void)t; (void)minor;
  int i = find(id);
  if (i >= 0) fingers[i].width = wl_fixed_to_double(major);
}
static void orientation(void *data, struct wl_touch *t, int32_t id, wl_fixed_t angle) { (void)data; (void)t; (void)id; (void)angle; }
static const struct wl_touch_listener on_touch = {.down = lands, .up = lifts, .motion = moves, .frame = frame, .cancel = cancel,
                                                  .shape = shape, .orientation = orientation};

void vui_wayland_touch(struct wl_seat *seat) {
  if (!seat == !touch) return;
  if (seat) {
    touch = wl_seat_get_touch(seat);
    wl_touch_add_listener(touch, &on_touch, NULL);
    return;
  }
  cancel(NULL, touch);
  wl_touch_destroy(touch);
  touch = NULL;
}
void vui_wayland_touch_closed(vui_window *w) {
  for (int i = 0; i < FINGERS; i++) if (fingers[i].w == w) fingers[i].w = NULL;
}
