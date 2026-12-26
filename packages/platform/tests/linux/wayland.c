// platform (internal): native/linux/wayland.c on a compositor of the test's own (Weston, without a screen).
// linux.test.velt builds and runs it with the rest of native/common and native/linux.
#define _GNU_SOURCE
#include "../../native/linux/libs.h"
#include "../../native/linux/protocols/pointer-constraints-client.h"
#include "../../native/linux/protocols/xdg-shell-client.h"
// A configure of the test's own (0) has no number that the compositor knows.
static void acknowledge(struct xdg_surface *s, uint32_t serial) { if (serial) xdg_surface_ack_configure(s, serial); }
#define xdg_surface_ack_configure acknowledge
// Nor is there a mouse where there is no screen: this one is the test's, and the compositor hears nothing of it.
#define wl_pointer_set_cursor(...) ((void)0)
#define wl_pointer_destroy(it) ((void)(it))
#define zwp_pointer_constraints_v1_lock_pointer(...) NULL
// What a window says of its parts.
static char parts_said[256];
#define SAY(...) snprintf(parts_said + strlen(parts_said), sizeof parts_said - strlen(parts_said), __VA_ARGS__)
#define wl_region_add(region, x, y, wide, high) (SAY("%d,%d %dx%d; ", x, y, wide, high), (wl_region_add)(region, x, y, wide, high))
#define wl_surface_set_input_region(s, region) (SAY((region) ? "these" : "all"), (wl_surface_set_input_region)(s, region))
// How many windows it made of its own.
static int made;
#define xdg_surface_get_toplevel(s) (made++, (xdg_surface_get_toplevel)(s))
#include "../../native/linux/wayland.c"

#include "weston.h"

// What the program does in its next turn.
static vui_window *closes;
static int ends;
static void synced(void *data, struct wl_callback *c, uint32_t n) {
  (void)data; (void)n;
  wl_callback_destroy(c);
  vui_turn_now();
}
static const struct wl_callback_listener on_sync = {.done = synced};
static void turn(void *context) {
  (void)context;
  // `ends`: 3 is a turn whose own wake is still to come, 2 leaves an event that `prepare` tells of, and 1 is its turn.
  if (ends == 1) vui_stop();
  if (ends == 2) {
    wl_callback_add_listener(wl_display_sync(display), &on_sync, NULL);
    while (wl_display_prepare_read(display)) wl_display_dispatch_pending(display);
    wl_display_flush(display);
    poll(&(struct pollfd){.fd = wl_display_get_fd(display), .events = POLLIN}, 1, 5000);
    wl_display_read_events(display);
  }
  if (ends) {
    ends--;
    return;
  }
  if (closes) vui_window_close(closes);
  closes = NULL;
  take_told();
  if (strstr(told, "close") || strstr(told, "lost")) vui_stop();
}

int main(void) {
  alarm(30);
  start_weston();
  vui_begin();
  vui_window *w = vui_window_open("one", 0, 0, 200, 100, 0, 0), *other = vui_window_open("two", 0, 0, 200, 100, 0, 0);
  if (!w || !other) return puts("no window"), 1;
  vui_window_set_visible(w, 1);
  vui_window_set_visible(other, 1);
  take_told();
  told[0] = 0;
  vui_turn_begin(turn, NULL);

  // The user drags an edge, and the program closes the window in the turn that draws the new size.
  land *l = of(other);
  l->asks_resize = 1;
  l->wide = 300;
  l->high = 150;
  closes = other;
  configure(other, l->shell, 0);
  HOLDS(vui_windows == w && !w->next);
  // Another scale makes no turn of its own.
  w->resizing = 1;
  closes = w;
  fraction(w, of(w)->fraction, 240);
  HOLDS(vui_windows == w && w->scale == 2 && w->resizing);
  closes = NULL;
  w->resizing = 0;
  take_told();
  told[0] = 0;

  // The mouse is pulled out while a button is down and the pointer is locked.
  vui_told_keyboard(w, 1);
  static int mouse;
  pointer = (struct wl_pointer *)(void *)&mouse;
  over = w;
  vui_told_button(w, 0, 1, 9, 8, 0, 1);
  vui_told_button(w, 3, 1, 9, 8, 0, 1);
  vui_window_lock_pointer(w, 1);
  TOLD("button 0 down; button 3 down; lock 1; ");
  seat_can(NULL, seat, 0);
  TOLD("lock 0; button 0 up; button 3 up; left; ");
  HOLDS(!over && !pointer);

  // A title of more than a message holds: cut, and between two characters.
  char title_of_it[6001] = "a";
  for (int i = 1; i + 2 < 6000; i += 2) memcpy(title_of_it + i, "\xc3\xa9", 3);
  vui_window_set_title(w, title_of_it);
  HOLDS(wl_display_roundtrip(display) >= 0);

  // The parts that take the pointer, by their edges in whole points.
  vui_window *clear = vui_window_open("clear", 0, 0, 200, 100, 2, VUI_WINDOW_CLEAR);
  HOLDS(vui_window_flags(clear) == VUI_WINDOW_CLEAR && !vui_window_flags(w));
  vui_window_set_visible(clear, 1);
  vui_window_set_solid(clear, (double[]){0, 0, 10.4, 20, 10.4, 0, 10.4, 20}, 2);
  HOLDS(!strcmp(parts_said, "0,0 10x20; 10,0 11x20; these"));
  parts_said[0] = 0;
  vui_window_set_solid(clear, NULL, 0);
  HOLDS(!strcmp(parts_said, "these"));
  parts_said[0] = 0;
  vui_window_set_solid(clear, NULL, -1);
  HOLDS(!strcmp(parts_said, "all") && wl_display_roundtrip(display) >= 0);
  vui_window_close(clear);

  // Minimised: away when it is asked for, back when it is the active one again. Shown by the program it is a new one.
  vui_window *small = vui_window_open("small", 0, 0, 200, 100, 0, 0);
  vui_window_minimise(small); // hidden: nothing
  vui_window_set_visible(small, 1);
  HOLDS(vui_window_visible(small));
  land *s = of(small);
  uint32_t activated = XDG_TOPLEVEL_STATE_ACTIVATED;
  struct wl_array active = {.size = sizeof activated, .alloc = sizeof activated, .data = &activated}, nothing = {0};
#define NOW(states) (top_configure(small, s->top, 0, 0, &(states)), configure(small, s->shell, 0), vui_window_visible(small))
  HOLDS(NOW(active));
  vui_window_minimise(small);
  HOLDS(!vui_window_visible(small));
  HOLDS(!NOW(active)); // said before the compositor heard of it
  HOLDS(!NOW(nothing));
  HOLDS(NOW(active) && NOW(nothing));
  vui_window_minimise(small); // it wasn't the active one
  HOLDS(!vui_window_visible(small) && NOW(active));
  vui_window_minimise(small);
  made = 0;
  vui_window_set_visible(small, 1);
  HOLDS(vui_window_visible(small) && s->handle.shown && made == 1);
  vui_window_set_visible(small, 1);
  HOLDS(made == 1);
  // Where there is no such place it stays.
  uint32_t can = XDG_TOPLEVEL_WM_CAPABILITIES_FULLSCREEN;
  struct wl_array one = {.size = sizeof can, .alloc = sizeof can, .data = &can};
  top_can(small, s->top, &one);
  vui_window_minimise(small);
  HOLDS(vui_window_visible(small));
  can = XDG_TOPLEVEL_WM_CAPABILITIES_MINIMIZE;
  top_can(small, s->top, &one);
  vui_window_minimise(small);
  HOLDS(!vui_window_visible(small) && wl_display_roundtrip(display) >= 0);
  vui_window_close(small);

  // The app ends in a turn that telling of an event ran: the loop waits for nothing more.
  double began = vui_now();
  ends = 3;
  vui_wake(NULL);
  vui_after(5, NULL, stop_loop, 0);
  vui_run(turn, NULL);
  HOLDS(!ends && vui_now() - began < 2);
  vui_never(NULL);

  // The compositor stands still: a window that shows waits for it a moment only, and is drawn once it answers.
  vui_window *late_one = vui_window_open("late", 0, 0, 200, 100, 0, 0);
  send_to(server, SIGSTOP);
  began = vui_now();
  vui_window_set_visible(late_one, 1);
  HOLDS(vui_now() - began > 0.9 && vui_now() - began < 3 && !of(late_one)->handle.shown);
  send_to(server, SIGCONT);
  wait_for(&of(late_one)->configured, 5);
  HOLDS(of(late_one)->handle.shown);
  vui_window_close(late_one);
  take_told();
  told[0] = 0;

  // The compositor goes: the window is told, and the loop goes on.
  send_to(server, SIGKILL);
  vui_after(5, NULL, stop_loop, 0);
  vui_run(turn, NULL);
  TOLD("lost; ");
  vui_window_close(w);
  vui_end();
  return wrong;
}
