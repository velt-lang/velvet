// The Windows layer's own declarations. native/common has all of a window that isn't Windows'. All of it runs on the
// first thread but `vui_wake`, the frames' clocks (frames.c), the look at the gamepads (pads.c),
// the asking for the clipboard (clip.c) and the dialogs for files (choose.c).
#ifndef VUI_WIN_H
#define VUI_WIN_H

#ifndef UNICODE
#define UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>

#include "../common/common.h"

// Keys by their place: the scan code, with VUI_EXTENDED for those that come with E0.
enum { VUI_EXTENDED = 0x100, VUI_CODES = 0x200 };
enum { VUI_MOUSE_BUTTONS = 5 };

// What the hidden window that belongs to the loop is told (app.c).
enum {
  VUI_WAKE = WM_APP,       // a turn
  VUI_TICK = WM_APP + 1,   // a display is ready for a frame
  VUI_PADS_NEW = WM_APP + 2, // a gamepad came, went or changed
  VUI_CLIP = WM_APP + 3,     // what is on the clipboard
  VUI_CHOICE = WM_APP + 4,   // how a dialog for files ended
  VUI_WISHES = WM_APP + 5    // the user wants something else of all programs (text_size.c)
};

typedef struct vui_clock vui_clock; // a screen's, of frames.c
typedef struct vui_choice vui_choice; // an open dialog for files, of choose.c

// Windows' part of a window (`own`).
typedef struct {
  HWND hwnd;
  LONG_PTR style; // when it isn't full screen
  int bare;       // the program draws its title bar: Windows' is gone
  int over, down; // the title bar's button the pointer is on, and whether it is pressed
  // The last press, to count clicks.
  int click, clicks, click_x, click_y;
  DWORD click_at;
  int inside, last_x, last_y; // the pointer; WM_MOUSELEAVE is on its way
  POINT pointer;              // where it was locked
  int placed;                 // `mouse_x` and `mouse_y` are where the mouse said it was last, if it tells that
  LONG mouse_x, mouse_y;
  HANDLE mouse;               // which one said it
  int menu;                   // its menu is open
  int pinching;               // two fingers on a touchpad, and where
  double pinch_x, pinch_y;
  int asking, due;            // for a frame; it gets one of this tick
  vui_clock *clock;           // of the screen it was on when it asked
  WINDOWPLACEMENT before;     // full screen
  uint16_t high;              // the first half of a character typed in two
  int composes;               // the input method is on
  vui_span again;             // what the input method converts once more; from -1: nothing
  int through, looking;       // the pointer goes through it, over a hole; `vui_holes` is on its way
  void *target;               // OLE's, while it takes files
  vui_choice *choice;         // NULL: it has no dialog open
  int closes;                 // no screen reader begins with it any more
} win_window;

// app.c
extern HWND vui_hub;
extern int vui_ours; // Windows' messages come of what we do ourselves: no turn inside them
void vui_windows_loop(int on); // Windows runs a loop of its own (a dragged edge, a menu), or is done with it
// window.c
extern const vui_system vui_win;
win_window *vui_win_of(vui_window *w); // NULL: a ghost's
vui_window *vui_win_from(HWND hwnd);   // NULL: closed, or never one of ours
double vui_main_scale(void);
wchar_t *vui_wide(const char *text);          // from malloc
char *vui_narrow(const wchar_t *text, int n); // from malloc
// frames.c
void vui_frame_ask(vui_window *w);
void vui_tick(vui_clock *c, double time, double interval);
void vui_screens_changed(void); // one came, went, or shows more or fewer pictures a second
void vui_frames_again(void); // more can be seen than before
// unseen.c
void vui_unseen_start(void);
void vui_unseen_message(UINT m, WPARAM wp, LPARAM lp); // WM_WTSSESSION_CHANGE and WM_POWERBROADCAST
int vui_seen(vui_window *w); // it is shown, and somebody may be looking
// place.c
RECT vui_outer(vui_window *w, double width, double height); // the window's size around such a content
void vui_place(vui_window *w, double x, double y);
void vui_moved(vui_window *w);
int32_t vui_win_screens(vui_screen *all, int32_t most);
void vui_win_around(int32_t title_bar, double sides[4]);
void vui_win_maximise(vui_window *w, int on);
void vui_full(vui_window *w, int on);
// title.c
int vui_no_bar(vui_window *w); // the content goes up to the window's top
void vui_parts(vui_window *w);
int vui_title_message(vui_window *w, UINT m, WPARAM wp, LPARAM lp, LRESULT *result);
// input.c
int32_t vui_mods_now(vui_window *w);
void vui_let_go(vui_window *w); // tells of the buttons that went up where we weren't told
void vui_lock(vui_window *w, int on);
int vui_input_message(vui_window *w, UINT m, WPARAM wp, LPARAM lp, LRESULT *result);
void vui_pointer_gone(vui_window *w); // tells that it left, once
// touch.c
int vui_touch_message(vui_window *w, UINT m, WPARAM wp);
// clear.c
void vui_holes(vui_window *w);             // looks where the pointer is: over a hole it goes to what is behind
int vui_hole_at(vui_window *w, POINT at);  // `at`: pixels of the content
LRESULT vui_clear_part(vui_window *w, LPARAM at); // the answer to WM_NCHITTEST
// drop.c
void vui_files(vui_window *w);
void vui_no_files(win_window *o); // before its window goes
// choose.c
int vui_choose(vui_window *w, int32_t flags, const char *title, const char *from);
void vui_choose_front(vui_window *w);
void vui_choose_closed(win_window *o); // before its window goes
void vui_choose_ended(vui_choice *c); // it is freed
// text.c
void vui_text(vui_window *w);
int vui_text_message(vui_window *w, UINT m, WPARAM wp, LPARAM lp, LRESULT *result);
// uia.c: a screen reader asks for the window. 0: it isn't that
int uia_message(vui_window *w, HWND hwnd, WPARAM wp, LPARAM lp, LRESULT *result);
// cursor.c
HCURSOR vui_cursor_of(const char *name);
void vui_cursor(vui_window *w);
// pads.c
void vui_pads_look(void);
// clip.c
void vui_clip_set(const char *text);
void vui_clip_ask(vui_window *w);
void vui_clip_told(char *text, DWORD change); // from malloc, or NULL; it frees it. `change`: the clipboard's number then
// text_size.c
// As if Windows had told that the user wants text so many times larger, on whatever thread: the first thread tells the windows.
void vui_win_text_size_told(double times);
int32_t vui_win_text_size_known(void); // Windows has answered for the size of text

#endif
