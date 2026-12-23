// The windows of tests, which nobody sees: no window system, all of it is played in memory. They need no
// display, so they work wherever a test runs.
#include <math.h>

#include "linux.h"

vui_played vui_ghost_pointer = {.x = 7, .y = 9};
static const double BAR = 28; // the height of the title bar it plays having
static vui_played before;

static int yes(void) { return 1; }
static int none(void) { return -1; }
static int no_events(void) { return 0; }
static void nothing_read(int ready) { (void)ready; }
static int open(vui_window *w) { return w->handle.kind = VUI_HANDLE_NONE, 1; }
static void nothing(vui_window *w) { (void)w; }
static void show(vui_window *w, int visible) { (void)w; (void)visible; }
static void close(vui_window *w) { if (w->key) w->key = 0; }
static void focus(vui_window *w) {
  if (w->key) return;
  for (vui_window *o = vui_windows; o; o = o->next) if (o->key && o->on == &vui_ghosts) vui_told_keyboard(o, 0);
  vui_told_keyboard(w, 1);
}
static void size(vui_window *w, double width, double height) { vui_told_size(w, width, height, w->scale); }
static void place(vui_window *w, double x, double y) { vui_told_place(w, x, y); }
static void went_full(vui_window *w, int32_t on) { vui_told_full(w, on); }
static void full(vui_window *w, int on) { vui_after(0.005, w, went_full, on); }
static void lock(vui_window *w, int on) {
  if (on) {
    before = vui_ghost_pointer;
    vui_ghost_pointer = (vui_played){.x = w->x + w->width / 2,
                                     .y = w->y + (w->title_bar ? 0 : BAR) + w->height / 2, .hidden = 1, .parted = 1};
  } else {
    vui_ghost_pointer = before;
  }
}

const vui_system vui_ghosts = {.start = yes, .fd = none, .prepare = no_events, .read = nothing_read, .open = open,
                               .close = close, .show = show, .focus = focus, .title = nothing, .size = size,
                               .limits = nothing, .place = place, .full = full, .drag = nothing, .cursor = nothing,
                               .frame = nothing, .lock = lock};
