// The Linux layer's own declarations. native/common has all of a window that isn't Linux's.
#ifndef VUI_LINUX_H
#define VUI_LINUX_H

#include <stdint.h>

#include "../common/common.h"

// What `vui_window_surface` gives (packages/gpu/native/linux/handle.h is the same).
enum { VUI_HANDLE_WAYLAND = 1, VUI_HANDLE_X11 = 2 };
typedef struct {
  int32_t kind;
  void *display;   // wl_display, or Xlib's Display
  void *surface;   // wl_surface
  uint64_t window; // X11's
  int32_t shown;   // it is on the screen, so it may be drawn
} vui_handle;

// A window system as the loop needs it.
typedef struct {
  vui_system windows;
  int (*start)(void); // 1 when it is there. Once a process.
  int (*fd)(void);
  // Before the loop waits: sends what is to be sent, and tells of the events that are here already.
  void (*prepare)(void);
  // After it waited: takes the events in. `ready`: the fd has some.
  void (*read)(int ready);
} linux_system;
extern const linux_system vui_wayland, vui_x11;

// x11_screens.c: `vui_system`'s, in pixels; `area` is cut out of each: the part without panels, x, y, width, height.
int32_t vui_x11_screens(vui_screen *all, int32_t most, const long area[4]);
// x11.c: where a window's content is on the screen, in points.
void vui_x11_corner(vui_window *w, double *x, double *y);

// pads.c: what the loop waits on for the gamepads (-1: nobody uses them), and what it calls when there is something.
int vui_pads_fd(void);
void vui_pads_read(void);

// wayland_text.c
struct wl_registry;
struct wl_seat;
struct wl_surface;
vui_window *vui_wayland_window(struct wl_surface *s); // wayland.c's; NULL: it is no window's, or no more
void vui_wayland_text_start(struct wl_registry *r, uint32_t name); // the compositor has a text-input-v3
void vui_wayland_text_seat(struct wl_seat *seat);                  // and a seat, after it
void vui_wayland_text(vui_window *w);
void vui_wayland_text_closed(vui_window *w);

// clip.c: the clipboard's text while it is this program's (NULL: it isn't), and the pipes that carry it on Wayland.
const char *vui_clip_mine(void);
void vui_clip_keep(const char *text);
int vui_clip_answer_mine(vui_window *w);              // 1: it is ours, and `w` was told
void vui_clip_give(int fd);                           // writes ours to it, and closes it
void vui_clip_take(int fd, const vui_system *on);     // tells what comes from it, and closes it
int vui_clip_fd(void);                                // what the loop waits on; -1: nothing
void vui_clip_read(void);
void vui_clip_over(void);
// A pipe that the loop reads to its end: `end` hears all of it once (NULL: it broke, or was too much), and it is closed.
typedef struct {
  int from; // -1: none
  void (*end)(const char *text);
  char *got;
  size_t length, room;
} vui_pipe;
void vui_pipe_take(vui_pipe *p, int fd);
void vui_pipe_read(vui_pipe *p);
void vui_pipe_stop(vui_pipe *p); // `end` hears nothing
// drop.c: the paths of the files in a `text/uri-list`, as VUI_DROP has them; from malloc.
char *vui_paths_of(const char *uris);
// wayland_touch.c
void vui_wayland_pressed(uint32_t serial); // wayland.c's: the user pressed something, which asks for what comes of it
void vui_wayland_touch(struct wl_seat *seat); // a seat with a touch screen; NULL: without one
void vui_wayland_touch_closed(vui_window *w);
// wayland_pinch.c
struct wl_pointer;
int32_t vui_wayland_mods(void); // wayland.c's
// keys.c: `vui_key_prints` for a press. `sym` gives the key's symbol with these of X's modifiers, which xkbcommon numbers as X.
void vui_key_symbols(int32_t code, uint32_t modifiers, uint32_t (*sym)(uint32_t modifiers, void *context), void *context);
// The same where a compositor tells the layout (or NULL) and what is held; `code` is pressed now.
struct xkb_keymap;
void vui_xkb_layout(struct xkb_keymap *layout);
void vui_xkb_held(uint32_t modifiers, uint32_t group);
void vui_xkb_prints(uint32_t code);
struct xkb_state;
int32_t vui_xkb_mods(struct xkb_state *state); // those of `Mods` in it; NULL: none
void vui_wayland_pinch_start(struct wl_registry *r, uint32_t name);
void vui_wayland_pinch(struct wl_pointer *pointer); // the seat's; NULL: it has none any more
// wayland_clip.c
void vui_wayland_clip_start(struct wl_registry *r, uint32_t name, uint32_t version);
void vui_wayland_clip_seat(struct wl_seat *seat);
void vui_wayland_clip_input(uint32_t serial); // of a key or button pressed
void vui_wayland_clip_set(const char *text);
void vui_wayland_clip_ask(vui_window *w);
// wayland_drop.c. An offer's own data, which wayland_clip.c keeps: 1 + the best kind of text it has (0: none), and these.
enum { VUI_OFFER_TEXT = 15, VUI_OFFER_FILES = 16, VUI_OFFER_NO_COPY = 32 /* only moves */, VUI_OFFER_COPIES = 64 /* agreed */ };
struct wl_data_offer;
void vui_wayland_offers(struct wl_data_offer *o, const char *kind);
void vui_wayland_offer_may(struct wl_data_offer *o, uint32_t actions);
void vui_wayland_offer_agreed(struct wl_data_offer *o, uint32_t action);
void vui_wayland_drag_in(uint32_t serial, struct wl_surface *s, double x, double y, struct wl_data_offer *o); // takes `o`
void vui_wayland_drag(double x, double y);
void vui_wayland_drag_out(void);
void vui_wayland_dropped(void);
void vui_wayland_drop_changed(vui_window *w); // whether it takes files
void vui_wayland_drop_closed(vui_window *w);
int vui_drop_fd(void); // what the loop waits on for the paths; -1: nothing
void vui_drop_read(void);

// portal.c: the desktop's settings, as the loop needs them.
int vui_portal_fd(void);
void vui_portal_read(void);
// The session's bus. NULL: there is none, or, with `later` set to 1 (it may be NULL), it is still being opened.
struct DBusConnection;
struct DBusMessage;
struct DBusConnection *vui_portal_bus(int *later);
uint32_t vui_portal_send(struct DBusMessage *m); // on it; gives the message's number, 0: it can't be sent
// choose.c: what portal.c tells it: a message, whoever's it is; and that there is a bus now, or none (any more).
void vui_choose_take(struct DBusMessage *m);
void vui_choose_bus(void);
// `vui_system`'s, and with the portal's name for the window that the dialog is over.
int vui_choose(vui_window *w, int32_t flags, const char *title, const char *from);
int vui_choose_over(vui_window *w, int32_t flags, const char *title, const char *from, const char *parent);
void vui_choose_closed(vui_window *w);

// bar.c: the mouse over the title bar that the program drew. 1: the event was the bar's, and the program isn't told.
int vui_bar_pointer(vui_window *w, double x, double y);
int vui_bar_button(vui_window *w, int32_t button, int down, double x, double y, int32_t clicks);
void vui_bar_left(vui_window *w);
int vui_bar_touch(vui_window *w, int32_t finger, int32_t what, double x, double y); // `finger`: 0 or more, while it is down
void vui_bar_closed(vui_window *w);

#endif
