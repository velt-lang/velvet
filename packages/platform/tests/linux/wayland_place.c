// platform (internal): a window that is maximised on Wayland, and that nobody says where it is. On a compositor of the test's own
// (Weston, without a screen). linux.test.velt builds and runs it with the rest of native/common and native/linux.
#define _GNU_SOURCE
#include "../../native/linux/libs.h"
#include "../../native/linux/protocols/xdg-shell-client.h"
// A configure of the test's own (0) has no number that the compositor knows.
static void acknowledge(struct xdg_surface *s, uint32_t serial) { if (serial) xdg_surface_ack_configure(s, serial); }
#define xdg_surface_ack_configure acknowledge
static int asked_on, asked_off;
#define xdg_toplevel_set_maximized(t) (asked_on++, (xdg_toplevel_set_maximized)(t))
#define xdg_toplevel_unset_maximized(t) (asked_off++, (xdg_toplevel_unset_maximized)(t))
#include "../../native/linux/wayland.c"

#include "weston.h"

// The last size told, whether it is the window's own, and how often it was said that it is maximised or no longer.
static double wide, high;
static int is_own, said;
static void hear(vui_window *w, int on) {
  double until_then = vui_now() + 5;
  for (;;) {
    for (vui_event e; (e = vui_next_event()).kind;) {
      if (e.kind == VUI_RESIZE) wide = e.x, high = e.y, is_own = e.a;
      if (e.kind == VUI_MAXIMISED) said++;
    }
    if (w->maximised == on || vui_now() > until_then) return;
    wl_display_roundtrip(display);
  }
}

int main(void) {
  alarm(30);
  start_weston();
  vui_begin();
  HOLDS(vui_screens(NULL, 0) == 0);
  vui_window *w = vui_window_open("one", 5, 6, 200, 100, 0, 0);
  if (!w) return puts("no window"), 1;
  HOLDS(!vui_window_x(w) && !vui_window_y(w));
  // It opens so, and keeps its own size for when it doesn't any more.
  vui_window_set_maximised(w, 1);
  vui_window_set_visible(w, 1);
  hear(w, 1);
  HOLDS(w->maximised && said == 1 && wide > 200 && high > 100 && !is_own);
  // From here on the test answers: Weston waits for a picture first, and nobody draws here.
  land *l = of(w);
  uint32_t maximised = XDG_TOPLEVEL_STATE_MAXIMIZED, filled = XDG_TOPLEVEL_STATE_FULLSCREEN;
  struct wl_array none = {0}, as_large = {.size = sizeof maximised, .alloc = sizeof maximised, .data = &maximised};
  struct wl_array all_of_it = {.size = sizeof filled, .alloc = sizeof filled, .data = &filled};
#define SAYS(x, y, states) (top_configure(w, l->top, x, y, &(states)), configure(w, l->shell, 0), hear(w, w->maximised))
  vui_window_set_maximised(w, 0);
  HOLDS(asked_on == 1 && asked_off == 1 && w->maximised);
  SAYS(0, 0, none);
  HOLDS(!w->maximised && said == 2 && wide == 200 && high == 100 && is_own);
  vui_window_set_maximised(w, 1);
  HOLDS(asked_on == 2);
  SAYS(1000, 700, as_large);
  HOLDS(w->maximised && said == 3 && wide == 1000 && !is_own);
  // The user takes it to full screen and back, by the desktop's own key.
  SAYS(0, 0, none);
  SAYS(1024, 768, all_of_it);
  HOLDS(wide == 1024 && !is_own);
  SAYS(0, 0, none);
  HOLDS(wide == 200 && high == 100 && !w->full); // it was on its way: src/window.velt takes what it has once it is back
  vui_window_close(w);
  vui_end();
  return wrong;
}
