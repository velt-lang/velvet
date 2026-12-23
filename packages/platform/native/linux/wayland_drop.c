// Files dragged over a window on Wayland: wl_data_device's other half (wayland_clip.c has the clipboard's, and the
// device). Each place is answered with whether the window takes them there, which the compositor shows by the cursor.
#define _GNU_SOURCE
#include <fcntl.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "libs.h"
#include "linux.h"

static const char *const FILES = "text/uri-list";
static const double PATIENCE = 5; // seconds, for a program that never hands over what it promised

// What is over a window now.
static struct {
  struct wl_data_offer *offer;
  vui_window *w;
  uint32_t serial;
  double x, y;
  int takes, answered;
} drag;
// What was let go, until its paths are here.
static struct {
  struct wl_data_offer *offer;
  vui_window *w;
  double x, y;
  int32_t round;
} landed;
static void came(const char *uris);
static vui_pipe files = {.from = -1, .end = came};

static int kinds_of(struct wl_data_offer *o) { return (int)(intptr_t)wl_data_offer_get_user_data(o); }
static void note(struct wl_data_offer *o, int bit, int on) {
  wl_data_offer_set_user_data(o, (void *)(intptr_t)(on ? kinds_of(o) | bit : kinds_of(o) & ~bit));
}
void vui_wayland_offers(struct wl_data_offer *o, const char *kind) { if (!strcmp(kind, FILES)) note(o, VUI_OFFER_FILES, 1); }
void vui_wayland_offer_may(struct wl_data_offer *o, uint32_t actions) {
  note(o, VUI_OFFER_NO_COPY, !(actions & WL_DATA_DEVICE_MANAGER_DND_ACTION_COPY));
}
void vui_wayland_offer_agreed(struct wl_data_offer *o, uint32_t action) {
  note(o, VUI_OFFER_COPIES, action == WL_DATA_DEVICE_MANAGER_DND_ACTION_COPY);
}
// Older than 3 it has no actions: everything is a copy.
static int has_actions(struct wl_data_offer *o) { return wl_proxy_get_version((struct wl_proxy *)o) >= 3; }

static void answer(void) {
  if (!drag.offer) return;
  int kinds = kinds_of(drag.offer), some = kinds & VUI_OFFER_FILES && !(kinds & VUI_OFFER_NO_COPY);
  int takes = drag.w && some && vui_told_drop(drag.w, VUI_DROP_OVER, drag.x, drag.y, NULL);
  if (drag.answered && takes == drag.takes) return;
  drag.takes = takes;
  drag.answered = 1;
  wl_data_offer_accept(drag.offer, drag.serial, takes ? FILES : NULL);
  if (!has_actions(drag.offer)) return;
  uint32_t action = takes ? WL_DATA_DEVICE_MANAGER_DND_ACTION_COPY : WL_DATA_DEVICE_MANAGER_DND_ACTION_NONE;
  wl_data_offer_set_actions(drag.offer, action, action);
}
void vui_wayland_drag_in(uint32_t serial, struct wl_surface *s, double x, double y, struct wl_data_offer *o) {
  vui_wayland_drag_out();
  drag.offer = o; // NULL: it is only for the program that it comes from
  drag.w = vui_wayland_window(s);
  drag.serial = serial;
  vui_wayland_drag(x, y);
}
void vui_wayland_drag(double x, double y) {
  drag.x = x;
  drag.y = y;
  answer();
}
void vui_wayland_drag_out(void) {
  if (drag.offer) wl_data_offer_destroy(drag.offer);
  if (drag.w) vui_told_drop(drag.w, VUI_DROP_LEAVE, drag.x, drag.y, NULL);
  drag.offer = NULL;
  drag.w = NULL;
  drag.takes = drag.answered = 0;
}
void vui_wayland_drop_changed(vui_window *w) { if (drag.w == w) answer(); }

static void came(const char *uris) {
  char *paths = uris ? vui_paths_of(uris) : NULL;
  int took = landed.w && vui_told_drop(landed.w, VUI_DROP_FILES, landed.x, landed.y, paths);
  free(paths);
  // Said without a copy agreed on, it would end the connection. Unsaid, the other program hears that nobody took them.
  if (took && has_actions(landed.offer) && kinds_of(landed.offer) & VUI_OFFER_COPIES) wl_data_offer_finish(landed.offer);
  wl_data_offer_destroy(landed.offer);
  landed.offer = NULL;
  landed.w = NULL;
  landed.round++;
}
static void give_up(void) {
  if (!landed.offer) return;
  vui_pipe_stop(&files);
  came(NULL);
}
static void late(vui_window *w, int32_t round) {
  (void)w;
  if (round == landed.round) give_up();
}
void vui_wayland_dropped(void) {
  int ends[2];
  give_up(); // one before, which nobody finished
  if (!drag.takes || pipe2(ends, O_CLOEXEC)) {
    vui_wayland_drag_out();
    return;
  }
  landed.offer = drag.offer;
  landed.w = drag.w;
  landed.x = drag.x;
  landed.y = drag.y;
  // The compositor says that the drag left, too: that is no end of what was let go.
  drag.offer = NULL;
  drag.w = NULL;
  drag.takes = drag.answered = 0;
  wl_data_offer_receive(landed.offer, FILES, ends[1]);
  close(ends[1]); // the message has its own copy
  vui_pipe_take(&files, ends[0]);
  vui_after(PATIENCE, landed.w, late, landed.round);
}
void vui_wayland_drop_closed(vui_window *w) {
  if (drag.w == w) drag.w = NULL, answer();
  if (landed.w == w) landed.w = NULL, give_up();
}
int vui_drop_fd(void) { return files.from; }
void vui_drop_read(void) { vui_pipe_read(&files); }
