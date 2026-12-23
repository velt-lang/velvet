// The clipboard on Wayland: wl_data_device. The compositor tells what is on it to the window with the keyboard only, and
// takes only what a key or a button of the user's asked for.
#define _GNU_SOURCE
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "libs.h"
#include "linux.h"

static struct wl_data_device_manager *manager;
static struct wl_data_device *device;
static struct wl_data_source *source; // ours, while it is on the clipboard
static struct wl_data_offer *offer;   // another's
static uint32_t serial;               // of the last key or button
void vui_wayland_clip_input(uint32_t s) { serial = s; }

// The best first. All of them are UTF-8 between programs of today.
static const char *const kinds[] = {"text/plain;charset=utf-8", "UTF8_STRING", "text/plain", "TEXT", "STRING"};
enum { KINDS = sizeof kinds / sizeof *kinds };
// An offer's own data (linux.h says what is in it), and its 1 + the best kind of text; 0: none.
static int about(struct wl_data_offer *o) { return (int)(intptr_t)wl_data_offer_get_user_data(o); }
static int best_of(struct wl_data_offer *o) { return about(o) & VUI_OFFER_TEXT; }
static void note(struct wl_data_offer *o, int about_it) { wl_data_offer_set_user_data(o, (void *)(intptr_t)about_it); }

static void has_kind(void *data, struct wl_data_offer *o, const char *kind) {
  (void)data;
  vui_wayland_offers(o, kind);
  for (int i = 0; i < KINDS; i++) {
    if (!strcmp(kind, kinds[i]) && (!best_of(o) || i + 1 < best_of(o))) note(o, (about(o) & ~VUI_OFFER_TEXT) | (i + 1));
  }
}
static void actions(void *data, struct wl_data_offer *o, uint32_t a) {
  (void)data;
  vui_wayland_offer_may(o, a);
}
static void agreed(void *data, struct wl_data_offer *o, uint32_t a) {
  (void)data;
  vui_wayland_offer_agreed(o, a);
}
static const struct wl_data_offer_listener on_offer = {.offer = has_kind, .source_actions = actions, .action = agreed};

static void offered(void *data, struct wl_data_device *d, struct wl_data_offer *o) {
  (void)data; (void)d;
  wl_data_offer_add_listener(o, &on_offer, NULL);
}
static void selected(void *data, struct wl_data_device *d, struct wl_data_offer *o) {
  (void)data; (void)d;
  if (offer) wl_data_offer_destroy(offer);
  offer = o;
}
static void dragged_in(void *data, struct wl_data_device *d, uint32_t s, struct wl_surface *f, wl_fixed_t x, wl_fixed_t y,
                       struct wl_data_offer *o) {
  (void)data; (void)d;
  vui_wayland_drag_in(s, f, wl_fixed_to_double(x), wl_fixed_to_double(y), o);
}
static void dragged_out(void *data, struct wl_data_device *d) {
  (void)data; (void)d;
  vui_wayland_drag_out();
}
static void dragged(void *data, struct wl_data_device *d, uint32_t t, wl_fixed_t x, wl_fixed_t y) {
  (void)data; (void)d; (void)t;
  vui_wayland_drag(wl_fixed_to_double(x), wl_fixed_to_double(y));
}
static void let_go(void *data, struct wl_data_device *d) {
  (void)data; (void)d;
  vui_wayland_dropped();
}
static const struct wl_data_device_listener on_device = {.data_offer = offered, .enter = dragged_in, .leave = dragged_out,
                                                         .motion = dragged, .drop = let_go, .selection = selected};

static void wanted(void *data, struct wl_data_source *s, const char *kind) { (void)data; (void)s; (void)kind; }
static void send_it(void *data, struct wl_data_source *s, const char *kind, int32_t fd) {
  (void)data; (void)kind;
  if (s == source) vui_clip_give(fd);
  else close(fd);
}
static void cancelled(void *data, struct wl_data_source *s) {
  (void)data;
  wl_data_source_destroy(s);
  if (s != source) return;
  source = NULL;
  vui_clip_keep(NULL);
}
static void nothing(void *data, struct wl_data_source *s) { (void)data; (void)s; }
static void action(void *data, struct wl_data_source *s, uint32_t a) { (void)data; (void)s; (void)a; }
static const struct wl_data_source_listener on_source = {.target = wanted, .send = send_it, .cancelled = cancelled,
                                                         .dnd_drop_performed = nothing, .dnd_finished = nothing,
                                                         .action = action};

void vui_wayland_clip_start(struct wl_registry *r, uint32_t name, uint32_t version) {
  manager = wl_registry_bind(r, name, &wl_data_device_manager_interface, version < 3 ? version : 3);
}
void vui_wayland_clip_seat(struct wl_seat *seat) {
  if (!manager) return;
  device = wl_data_device_manager_get_data_device(manager, seat);
  wl_data_device_add_listener(device, &on_device, NULL);
}
void vui_wayland_clip_set(const char *text) {
  if (!device) return;
  vui_clip_keep(text);
  // The one before is told that it is over, and goes then.
  source = wl_data_device_manager_create_data_source(manager);
  wl_data_source_add_listener(source, &on_source, NULL);
  for (int i = 0; i < KINDS; i++) wl_data_source_offer(source, kinds[i]);
  wl_data_device_set_selection(device, source, serial);
}
void vui_wayland_clip_ask(vui_window *w) {
  if (vui_clip_answer_mine(w)) return;
  int ends[2], best = offer ? best_of(offer) : 0;
  if (!best || pipe2(ends, O_CLOEXEC)) {
    vui_told_clipboard(w->on, NULL);
    return;
  }
  wl_data_offer_receive(offer, kinds[best - 1], ends[1]);
  close(ends[1]); // the message has its own copy
  vui_clip_take(ends[0], w->on);
}
