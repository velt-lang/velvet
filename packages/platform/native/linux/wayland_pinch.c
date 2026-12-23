// Two fingers apart or together on a trackpad, by Wayland's pointer-gestures. (X11 tells of none that way.)
#include "libs.h"
#include "linux.h"
#include "protocols/pointer-gestures-client.h"

static struct zwp_pointer_gestures_v1 *gestures;
static struct zwp_pointer_gesture_pinch_v1 *pinch;
static struct wl_surface *under; // where it began; its window may close meanwhile
static double size;              // as last told, against the beginning's

static void tell(int32_t phase, double larger) {
  vui_window *w = vui_wayland_window(under);
  if (!w) return;
  vui_event e = {.b = phase, .x = larger, .z = vui_now(), .c = vui_wayland_mods(), .at_x = w->pointer_x, .at_y = w->pointer_y};
  vui_told_pinch(w, e);
}
static void began(void *data, struct zwp_pointer_gesture_pinch_v1 *p, uint32_t serial, uint32_t time, struct wl_surface *s,
                  uint32_t fingers) {
  (void)data; (void)p; (void)serial; (void)time; (void)fingers;
  under = s;
  size = 1;
  tell(VUI_PHASE_BEGIN, 0);
}
static void moved(void *data, struct zwp_pointer_gesture_pinch_v1 *p, uint32_t time, wl_fixed_t dx, wl_fixed_t dy,
                  wl_fixed_t scale, wl_fixed_t turned) {
  (void)data; (void)p; (void)time; (void)dx; (void)dy; (void)turned;
  double now = wl_fixed_to_double(scale);
  if (now <= 0 || now == size) return; // only turned, or carried along
  tell(VUI_PHASE_MOVE, now / size - 1);
  size = now;
}
static void ended(void *data, struct zwp_pointer_gesture_pinch_v1 *p, uint32_t serial, uint32_t time, int32_t cancelled) {
  (void)data; (void)p; (void)serial; (void)time;
  // Cancelled, it is to be as before.
  tell(VUI_PHASE_END, cancelled ? 1 / size - 1 : 0);
  under = NULL;
}
static const struct zwp_pointer_gesture_pinch_v1_listener on_pinch = {.begin = began, .update = moved, .end = ended};

void vui_wayland_pinch_start(struct wl_registry *r, uint32_t name) {
  gestures = wl_registry_bind(r, name, &zwp_pointer_gestures_v1_interface, 1);
}
void vui_wayland_pinch(struct wl_pointer *pointer) {
  if (pinch) zwp_pointer_gesture_pinch_v1_destroy(pinch);
  pinch = NULL;
  under = NULL;
  if (!gestures || !pointer) return;
  pinch = zwp_pointer_gestures_v1_get_pinch_gesture(gestures, pointer);
  zwp_pointer_gesture_pinch_v1_add_listener(pinch, &on_pinch, NULL);
}
