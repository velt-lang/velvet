// The Windows layer's own declarations. All of it runs on the first thread but `vui_wake` and the frames'
// clock (frames.c).
#ifndef VUI_WIN_H
#define VUI_WIN_H

#ifndef UNICODE
#define UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>

#include "../vui.h"

// These are vui.h's as agreed; they go from here when it has them.
enum { VUI_TITLE_PART = 120, VUI_MAXIMISED = 121 };
enum { VUI_BUTTON_NONE = 0, VUI_BUTTON_MINIMISE = 1, VUI_BUTTON_MAXIMISE = 2, VUI_BUTTON_CLOSE = 3 };
int32_t vui_draws_title_buttons(void);
void vui_window_set_title_parts(vui_window *w, const double *buttons, const double *captions, int32_t count);

// Keys by their place: the scan code, with VUI_EXTENDED for those that come with E0.
enum { VUI_BUTTONS = 5, VUI_EXTENDED = 0x100, VUI_CODES = 0x200 };

// What the hidden window that belongs to the loop is told (app.c).
enum {
  VUI_WAKE = WM_APP,     // a turn
  VUI_TICK = WM_APP + 1, // the display is ready for a frame
  VUI_STEPS = WM_APP + 2 // tests: a live resize begins
};
enum { VUI_TIMER_LATE = 1, VUI_TIMER_STEP = 2 };

struct vui_window {
  HWND hwnd;
  vui_window *next; // the one behind it (`vui_front`)
  double scale;     // pixels per point, of the display it is on
  int title_bar;
  // The program draws its title bar: where, in points; the button the pointer is over, and whether it is down.
  int parted, caption_count, title_over, title_down, maximised;
  double title_buttons[12], *captions;
  double min_width, min_height;
  // It may show, and should; what a ghost only plays.
  int shown, minimised, ghost;
  int asking;      // for a frame, since `asked_at`
  double asked_at;
  int resizing;
  // Down, as the program was told.
  uint8_t keys[VUI_CODES], buttons[VUI_BUTTONS];
  // The last press, to count clicks.
  int click, clicks, click_x, click_y;
  DWORD click_at;
  int inside;      // the pointer; WM_MOUSELEAVE is on its way
  int last_x, last_y;
  const char *cursor; // CSS's name, one of cursor.c's
  int locked, warped;
  POINT pointer;
  // The OS gives it the keyboard; a dialog covers it; tests: it is on a desktop that isn't shown; and all in
  // all: the program was told that it has the keyboard.
  int key, covered, away, focused;
  // Its place as last told to the program, in pixels; `placed`: from now on a change is told.
  int x, y, placed;
  int full, want_full;
  WINDOWPLACEMENT before; // full screen
  int input;       // text input is on
  uint16_t high;   // the first half of a character typed in two
  int dragged, changes, asked; // tests, as in native/mac
};

// app.c
extern HWND vui_hub;
void vui_turn_now(void);
// window.c. The windows, the one in front first.
extern vui_window *vui_front;
vui_event vui_event_of(vui_window *w, int32_t kind);
double vui_now(void); // s, the clock of all events
void vui_push_size(vui_window *w);
double vui_main_scale(void);
// frames.c
void vui_tick(double time, double interval);
void vui_late(void);
void vui_frames_closed(vui_window *w);
// place.c
void vui_moved(vui_window *w);
void vui_settle(vui_window *w);
RECT vui_outer(vui_window *w, int width, int height); // the window's size around a content of so many pixels
int vui_on_screen(vui_window *w);
// title.c
int vui_no_bar(vui_window *w); // the content goes up to the window's top
int vui_title_message(vui_window *w, UINT m, WPARAM wp, LPARAM lp, LRESULT *result);
void vui_title_sized(vui_window *w);
void vui_title_closed(vui_window *w);
// input.c
vui_window *vui_keyed(void);
void vui_keyboard(vui_window *w);
void vui_input_closed(vui_window *w);
void vui_no_menu(void);
void vui_menu(int more);
void vui_buttons_up(vui_window *w, unsigned still);
int32_t vui_mods_now(vui_window *w);
int vui_input_message(vui_window *w, UINT m, WPARAM wp, LPARAM lp, LRESULT *result);
void vui_mouse_delta(vui_window *w, double x, double y, double raw_x, double raw_y);
extern int32_t vui_test_mods; // tests: held instead of the keyboard's own; -1: no
extern int vui_test_clicks;   // tests: this many-th click; 0: count
// The one pointer there is; tests play with one of their own.
typedef struct {
  void (*where)(POINT *at);
  void (*warp)(POINT to);
  void (*part)(vui_window *w, int from_the_mouse); // hides and holds it
} vui_pointer;
extern vui_pointer vui_the_pointer;
extern const vui_pointer vui_real_pointer;
// keys.c, cursor.c
int32_t vui_key_of(int code);
HCURSOR vui_cursor_of(const char *name);
// later.c
void vui_pads_greet(vui_window *w);
void vui_pads_stop(void);
// test.c
void vui_test_step(void);
int vui_ghosts(void);
void vui_ghost_focus(vui_window *w);
void vui_ghost_closed(vui_window *w);

#endif
