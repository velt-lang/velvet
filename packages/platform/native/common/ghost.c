// The windows of tests, which nobody sees: no window system, all of it is played in memory. They need no
// display, so they work wherever a test runs.
#include <stdlib.h>
#include <string.h>

#include "common.h"

vui_played vui_ghost_pointer = {.x = 7, .y = 9};
static const double BAR = 28; // the height of the title bar it plays having
static vui_played before;

static int open(vui_window *w) {
  (void)w;
  return 1;
}
static void *surface(vui_window *w) {
  (void)w;
  return vui_os_no_surface();
}
static void nothing(vui_window *w) { (void)w; }
static int has_bar(vui_window *w) { return !w->parts; }
static void show(vui_window *w, int visible) { (void)w; (void)visible; }
static void close(vui_window *w) { w->key = 0; }
static void focus(vui_window *w) {
  if (w->key) return;
  for (vui_window *o = vui_windows; o; o = o->next) if (o->key && o->on == &vui_ghosts) vui_told_keyboard(o, 0);
  vui_told_keyboard(w, 1);
}
static void size(vui_window *w, double width, double height) { vui_told_size(w, width, height, w->scale); }
static void place(vui_window *w, double x, double y) { vui_told_place(w, x, y); }
static void went_full(vui_window *w, int32_t on) { vui_told_full(w, on); }
static void full(vui_window *w, int on) { vui_after(0.005, w, went_full, on); }
// A display's speed, while it is shown.
static void framed(vui_window *w, int32_t n) {
  (void)n;
  vui_told_frame(w, vui_now(), 1 / 60.0);
}
static void frame(vui_window *w) { if (vui_window_visible(w)) vui_after(1 / 60.0, w, framed, 0); }
static void lock(vui_window *w, int on) {
  if (on) {
    before = vui_ghost_pointer;
    vui_ghost_pointer = (vui_played){.x = w->x + w->width / 2,
                                     .y = w->y + (w->title_bar ? 0 : BAR) + w->height / 2, .hidden = 1, .parted = 1};
  } else {
    vui_ghost_pointer = before;
  }
}

// A clipboard of their own, never the user's.
static char *clip;
static void set_clipboard(const char *text) {
  free(clip);
  clip = text ? strcpy(malloc(strlen(text) + 1), text) : NULL;
}
static void told(vui_window *w, int32_t n) {
  (void)w; (void)n;
  vui_told_clipboard(&vui_ghosts, clip);
}
static void ask_clipboard(vui_window *w) { vui_after(0, w, told, 0); }

const vui_system vui_ghosts = {.open = open, .close = close, .show = show, .focus = focus, .title = nothing,
                               .size = size, .limits = nothing, .place = place, .full = full, .drag = nothing,
                               .cursor = nothing, .frame = frame, .lock = lock, .surface = surface,
                               .has_bar = has_bar, .parts = nothing, .text = nothing,
                               .set_clipboard = set_clipboard, .ask_clipboard = ask_clipboard};

static int ghosts;
void vui_test_ghosts(int32_t on) {
  if (on && !ghosts) {
    vui_ghost_pointer = (vui_played){.x = 7, .y = 9};
    set_clipboard(NULL);
  }
  ghosts = on;
}
const vui_system *vui_system_now(void) { return ghosts ? &vui_ghosts : vui_os_system(); }
