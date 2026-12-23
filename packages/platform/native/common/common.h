// What Linux and Windows share: all of a window that isn't an OS's. An OS brings a `vui_system`, does what that is
// told, and reports by the `vui_told_…` functions, on the first thread, what is so. (native/mac has its own.)
#ifndef VUI_COMMON_H
#define VUI_COMMON_H

#include <stdint.h>

#include "../vui.h"

// A window system. What it is told to do it may do later, or not at all: only what it reports counts.
typedef struct vui_system {
  // `w` is as asked for, and not shown. It may set `own`, and the place, size and scale if it
  // knows better. `x`, `y` are NAN where none was asked for: centred. What it leaves so becomes 0. 0: refused.
  int (*open)(vui_window *w);
  void (*close)(vui_window *w);
  void (*show)(vui_window *w, int visible);
  void (*focus)(vui_window *w); // after `show`
  void (*title)(vui_window *w);
  void (*size)(vui_window *w, double width, double height); // no smaller than the minimum
  void (*limits)(vui_window *w);                            // the minimum changed
  void (*place)(vui_window *w, double x, double y);
  void (*full)(vui_window *w, int on); // never while one is on its way: `vui_told_full` ends it, also when it failed
  void (*drag)(vui_window *w);         // the left button is down
  void (*cursor)(vui_window *w);       // `w->cursor`, one of CSS's names in vui.h's list
  void (*frame)(vui_window *w);        // asked for one; late ones come without it
  void (*lock)(vui_window *w, int on); // hides the pointer and parts it from the mouse, or gives it back
  void *(*surface)(vui_window *w);
  int (*has_bar)(vui_window *w); // whether it draws one now
  // What the program drew as its bar changed: `w->parts`. The system moves the window by the captions and does what
  // the buttons are for.
  void (*parts)(vui_window *w);
} vui_system;

enum { VUI_KEYS = 768, VUI_BUTTONS = 32 };
struct vui_window {
  const vui_system *on;
  void *own; // the system's part
  vui_window *next;
  char *title;
  const char *cursor;
  double x, y, width, height, scale, min_width, min_height;
  int title_bar, visible, minimised;
  int resizing; // the system sets it: the user drags its edge
  // Full screen: is it, should it be, is it on its way; `hide`: off the screen once it is out.
  int full, want_full, changing, hide;
  int frame_asked, watched; // window.c `late`
  double asked_at;
  // Down, as the program was told: keys by the OS's code, mouse buttons by number.
  uint8_t keys[VUI_KEYS], buttons[VUI_BUTTONS];
  // The system gives it the keyboard; something covers it, it is on a desktop that isn't shown; and all in all.
  int key, covered, away, focused;
  int locked, maximised;
  // `vui_window_set_title_parts`: three buttons, then captions, each x, y, width, height; NULL: never told.
  double *parts;
  int32_t captions;
  int64_t number; // no other window ever has it, though one may get its address
  double pointer_x, pointer_y; // over the content
  // Tests: how often it was dragged, sent to full screen or back, asked to take the keyboard.
  int dragged, changes, asked;
};
extern vui_window *vui_windows; // the one shown in front first

// --- What the OS brings, beside `vui_run`, `vui_stop`, `vui_wake`, `vui_wake_fn`, `vui_now` and
// `vui_window_set_text_input` of vui.h.

int32_t vui_os_begin(void);                  // an app begins; more than one may, one after another. 0: it can't
const vui_system *vui_os_system(void);       // what windows are opened on; NULL: there is none
void *vui_os_no_surface(void);               // the surface of a window nobody sees; not NULL
int32_t vui_os_less_motion(void);            // as vui.h's; a change is told by `vui_told_less_motion`
int32_t vui_key_of(int32_t code);            // a key code of vui.h's for the OS's, less than VUI_KEYS; -1: none
int32_t vui_code_of(int32_t key);            // the first that gives it; -1: none
void vui_os_pads_start(void);                // reports the pads there are, and what they do from now on
void vui_os_pads_stop(void);
int32_t vui_os_pad_rumble(int32_t pad, double strong, double weak, double seconds);

// --- app.c, for the OS's loop: it waits for input, a wake, or `vui_due` seconds; then it reads the input, calls
// `vui_run_due`, and after a wake `vui_turn_now`.

void vui_turn_begin(vui_turn turn, void *context); // at the start of `vui_run`; NULL at its end
void vui_turn_now(void);                           // nothing inside a turn: another follows it then
double vui_due(void);                              // seconds until something is due, 0 or more; -1: nothing
void vui_run_due(void);
// Calls `run` after so many seconds, once; not when `w` closed by then. (NULL: no window's.)
void vui_after(double seconds, vui_window *w, void (*run)(vui_window *w, int32_t n), int32_t n);
void vui_never(vui_window *w);

// --- window.c

vui_event vui_event_of(vui_window *w, int32_t kind);
// While `resizing` the program has drawn the new size when it returns.
void vui_told_size(vui_window *w, double width, double height, double scale);
void vui_told_size_again(vui_window *w); // the same one, as an event
void vui_told_place(vui_window *w, double x, double y);
void vui_told_full(vui_window *w, int on);
void vui_told_minimised(vui_window *w, int on);
void vui_told_frame(vui_window *w, double time, double interval);
void vui_told_close(vui_window *w);
void vui_told_maximised(vui_window *w, int on);
// Which of the title bar's parts is at x, y: a VUI_BUTTON_…, VUI_CAPTION, or VUI_BUTTON_NONE for the content.
enum { VUI_CAPTION = -1 };
int32_t vui_part_at(vui_window *w, double x, double y);

// --- wishes.c

void vui_wishes_begin(void);
void vui_told_less_motion(void); // it may have changed

// --- input.c. Codes are the OS's, buttons vui.h's.

void vui_told_keyboard(vui_window *w, int has);
// `text`: what it types by itself, in UTF-8, or NULL. It is left out with Control, Alt or Super in `mods`, as a shortcut's:
// where AltGr comes as Control and Alt, the OS side takes those two out of `mods` first.
void vui_told_key(vui_window *w, int32_t code, int32_t action, int32_t mods, const char *text);
void vui_told_text(vui_window *w, const char *text); // that no key of ours typed: an emoji panel's
void vui_told_button(vui_window *w, int32_t button, int32_t down, double x, double y, int32_t mods, int32_t clicks);
// `none_down`: no button is, as the system knows. While the pointer is locked it tells nothing.
void vui_told_pointer(vui_window *w, double x, double y, int32_t mods, int none_down);
void vui_told_pointer_left(vui_window *w);
void vui_told_delta(vui_window *w, double x, double y, double raw_x, double raw_y, int32_t mods);
void vui_told_scroll(vui_window *w, vui_event e); // all of a VUI_SCROLL but kind and window
void vui_keyboard(vui_window *w);                 // `covered` or `away` changed
vui_window *vui_keyed(void);                      // the window with the keyboard, or NULL
void vui_menu(int on);                            // a menu opens, which takes all input, or closes
void vui_input_begin(void);
void vui_input_closed(vui_window *w);

// --- pads.c

int32_t vui_told_pad(const char *name); // one came: its place, or -1 when all are taken
void vui_told_pad_part(int32_t pad, int32_t which, double value, int32_t down); // `which` as in vui.h
void vui_told_pad_gone(int32_t pad);
void vui_pads_greet(vui_window *w);
void vui_pads_tell(void);
void vui_pads_silent(void);
void vui_pads_stop(void); // the app's end

// --- ghost.c: the windows of tests, and what was done to the pointer they play with.

extern const vui_system vui_ghosts;
const vui_system *vui_system_now(void);
typedef struct {
  double x, y;
  int hidden, parted;
} vui_played;
extern vui_played vui_ghost_pointer;

#endif
