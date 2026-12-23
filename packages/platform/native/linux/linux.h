// The Linux layer's own declarations. A window has one part that is the same whichever window system shows
// it (window.c, input.c), and one that a `vui_system` does: Wayland, X11, or none (ghost.c: tests).
#ifndef VUI_LINUX_H
#define VUI_LINUX_H

#include <stdint.h>

#include "../vui.h"

// What `vui_window_surface` gives (packages/gpu/native/linux/handle.h is the same).
enum { VUI_HANDLE_NONE = 0, VUI_HANDLE_WAYLAND = 1, VUI_HANDLE_X11 = 2 };
typedef struct {
  int32_t kind;
  void *display;   // wl_display, or Xlib's Display
  void *surface;   // wl_surface
  uint64_t window; // X11's
} vui_handle;

// A window system. What it is told to do it may do later, or not at all: only what it reports by the `vui_told_…`
// functions is so.
typedef struct vui_system {
  // 1 when it is there. Once a process.
  int (*start)(void);
  int (*fd)(void);
  // Before the loop waits: sends what is to be sent. 1: there are events already, don't wait.
  int (*prepare)(void);
  // After it waited: takes the events in. `ready`: the fd has some.
  void (*read)(int ready);
  int (*open)(vui_window *w); // 0: refused
  void (*close)(vui_window *w);
  void (*show)(vui_window *w, int visible);
  void (*focus)(vui_window *w);
  void (*title)(vui_window *w);
  void (*size)(vui_window *w, double width, double height);
  void (*limits)(vui_window *w);
  void (*place)(vui_window *w, double x, double y);
  void (*full)(vui_window *w, int on);
  void (*drag)(vui_window *w);
  void (*cursor)(vui_window *w);
  void (*frame)(vui_window *w);
  // Hides the pointer and parts it from the mouse, or gives it back.
  void (*lock)(vui_window *w, int on);
} vui_system;
extern const vui_system vui_ghosts, vui_wayland, vui_x11;

enum { VUI_KEYS = 768, VUI_BUTTONS = 32 };
struct vui_window {
  const vui_system *on;
  void *own; // the system's part
  vui_handle handle;
  vui_window *next;
  char *title;
  const char *cursor;
  double x, y, width, height, scale, min_width, min_height;
  int title_bar, visible, minimised, resizing;
  // Full screen: is it, should it be, is it on its way; `hide`: off the screen once it is out.
  int full, want_full, changing, hide;
  int frame_asked, watched; // window.c `late`
  double asked_at;
  // Down, as the program was told: keys by evdev's code, mouse buttons by number.
  uint8_t keys[VUI_KEYS], buttons[VUI_BUTTONS];
  // The system gives it the keyboard; a sheet covers it, its workspace isn't shown (tests); and all in all.
  int key, covered, away, focused;
  int locked;
  double pointer_x, pointer_y; // over the content
  // Tests: how often it was dragged, sent to full screen or back, asked to take the keyboard.
  int dragged, changes, asked;
};
extern vui_window *vui_windows; // the one shown in front first

// app.c
double vui_now(void); // seconds
void vui_turn_now(void);
// Calls `run` after so many seconds, once; not when `w` closed by then.
void vui_after(double seconds, vui_window *w, void (*run)(vui_window *w, int32_t n), int32_t n);
void vui_never(vui_window *w);

// window.c: what a system says of a window.
vui_event vui_event_of(vui_window *w, int32_t kind);
void vui_told_size(vui_window *w, double width, double height, double scale);
void vui_told_place(vui_window *w, double x, double y);
void vui_told_full(vui_window *w, int on);
void vui_told_frame(vui_window *w, double time, double interval);
void vui_told_close(vui_window *w);
void vui_settle(vui_window *w);
void vui_to_front(vui_window *w);

// input.c: the same of input. Codes are evdev's, buttons the package's.
void vui_told_keyboard(vui_window *w, int has);
void vui_told_key(vui_window *w, int32_t code, int32_t action, int32_t mods, const char *text);
void vui_told_button(vui_window *w, int32_t button, int32_t down, double x, double y, int32_t mods,
                     int32_t clicks);
void vui_told_pointer(vui_window *w, double x, double y, int32_t mods, int32_t none_down);
void vui_told_delta(vui_window *w, double x, double y, double raw_x, double raw_y, int32_t mods);
void vui_told_scroll(vui_window *w, vui_event e);
void vui_keyboard(vui_window *w);
void vui_input_closed(vui_window *w);
vui_window *vui_keyed(void);
void vui_menu(int on); // tests: a menu takes all input
void vui_no_menu(void);

// keys.c
int32_t vui_key_of(int32_t code);
int32_t vui_code_of(int32_t key); // the first that gives it; 0: none

// pads.c
void vui_pads_greet(vui_window *w);
void vui_pads_tell(void);
void vui_pads_silent(void);
void vui_pads_stop(void);

// ghost.c: what was done to the pointer that ghosts play with.
typedef struct {
  double x, y;
  int hidden, parted;
} vui_played;
extern vui_played vui_ghost_pointer;

#endif
