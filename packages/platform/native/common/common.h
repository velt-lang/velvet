// What Linux and Windows share: all of a window that isn't an OS's. An OS brings a `vui_system`, does what that is
// told, and reports by the `vui_told_…` functions, on the first thread, what is so. (native/mac has its own.)
#ifndef VUI_COMMON_H
#define VUI_COMMON_H

#include <stddef.h>
#include <stdint.h>

#include "../vui.h"

typedef struct vui_ime vui_ime;

// A window system. What it is told to do it may do later, or not at all: only what it reports counts.
typedef struct vui_system {
  // `w` is as asked for, and not shown. It may set `own`, and the place, size and scale if it
  // knows better. `x`, `y` are NAN where none was asked for: centred. What it leaves so becomes 0. 0: refused.
  int (*open)(vui_window *w);
  void (*close)(vui_window *w);
  void (*show)(vui_window *w, int visible);
  void (*focus)(vui_window *w); // after `show`
  void (*minimise)(vui_window *w); // it is shown; it reports by `vui_told_minimised`. NULL: it can't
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
  // `w->want_max` changed, of a window that is shown; `show` sees to it for one that isn't. NULL: it can't.
  void (*maximise)(vui_window *w, int on);
  int32_t (*screens)(vui_screen *all, int32_t most);       // as `vui_screens`. NULL: it doesn't say
  void (*around)(int32_t title_bar, double sides[4]);      // as `vui_frame_around`. NULL: it doesn't say
  // What the program drew as its bar changed: `w->parts`. The system moves the window by the captions and does what
  // the buttons are for.
  void (*parts)(vui_window *w);
  // Keeps it above other programs' windows, or no longer; gives whether it is now. NULL: no program may.
  int (*top)(vui_window *w, int on);
  // `w->solid` changed, of a window that is VUI_WINDOW_CLEAR. NULL: the system asks `vui_solid_at` instead.
  void (*solid)(vui_window *w);
  void (*files)(vui_window *w); // `w->takes_files` changed; it reports by `vui_told_drop`. NULL: it can't
  // Its text input changed: on or off, `caret`, or the text around it (ime.c). Off: what was composed is over.
  void (*text)(vui_window *w);
  // The clipboard. Asked for it, it tells what is there by `vui_told_clipboard`, now or later; asked again before
  // that, once is enough.
  void (*set_clipboard)(const char *text);
  void (*ask_clipboard)(vui_window *w);
  void (*clipboard_over)(void); // nobody waits for it any more: what still comes is let be. NULL: nothing would
  // As `vui_window_choose`; it tells by `vui_told_chosen`, later, on the first thread. `title` and `from` are to be copied. 0, or NULL:
  // it can't. When it is told to `close` the window its dialog goes too, and it tells nothing more. The second one: asked again
  // while it is open.
  int (*choose)(vui_window *w, int32_t flags, const char *title, const char *from);
  void (*choose_front)(vui_window *w);
  int paced; // it draws only when it asks for a picture itself: none comes late without it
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
  int wanted, flags; // VUI_WINDOW_…: as asked for when it was opened, and what holds: `open` and `top` say so
  int resizing; // the system sets it: the user drags its edge
  // Full screen: is it, should it be, is it on its way; `hide`: off the screen once it is out.
  int full, want_full, changing, hide;
  int frame_asked, watched; // window.c `late`
  int unseen; // its last frame came without the display: the display's next one is given, asked for or not
  double asked_at;
  // Down, as the program was told: keys by the OS's code, mouse buttons by number.
  uint8_t keys[VUI_KEYS], buttons[VUI_BUTTONS];
  // The system gives it the keyboard; something covers it, it is on a desktop that isn't shown; and all in all.
  int key, covered, away, focused;
  int locked, maximised, want_max;
  // The system sets it before it tells a size or a place that isn't the window's own, and takes it back after.
  int elsewhere;
  // `vui_window_set_title_parts`: three buttons, then captions, each x, y, width, height; NULL: never told.
  double *parts;
  int32_t captions;
  // `vui_window_set_solid`; `solids` below 0: all of it.
  double *solid;
  int32_t solids;
  int takes_files, dropping; // `vui_window_take_files`; the program was told that some are over it
  double drop_x, drop_y;
  int64_t number; // no other window ever has it, though one may get its address
  double pointer_x, pointer_y; // over the content
  vui_ime *ime;                // ime.c's; NULL: it never had a text input
  double caret[4];             // x, y, width, height in the content, while it has one
  int clip_asked, clip_round; // clipboard.c: askings without an answer
  int choosing;                // it has a dialog open (choose.c)
  void *heard; // what the OS keeps of it for a screen reader; NULL: nobody listens
  // Tests: how often it was dragged, sent to full screen or back, asked to take the keyboard.
  int dragged, changes, asked;
};
extern vui_window *vui_windows; // the one shown in front first

// --- What the OS brings, beside `vui_run`, `vui_stop`, `vui_wake`, `vui_wake_fn` and `vui_now` of
// vui.h.

int32_t vui_os_begin(void);                  // an app begins; more than one may, one after another. 0: it can't
const vui_system *vui_os_system(void);       // what windows are opened on; NULL: there is none
int32_t vui_os_less_motion(void);            // as vui.h's, like the four after it; `vui_told_wishes` tells a change
int32_t vui_os_less_transparency(void);
int32_t vui_os_more_contrast(void);
int32_t vui_os_dark(void);
int32_t vui_os_accent(void);
// As vui.h's `vui_text_scale`, as the system has it: whatever it says, also nonsense, which `vui_text_scale_held` puts right.
double vui_os_text_scale(void);
static inline double vui_text_scale_held(double times) {
  if (!(times > 0)) return 1; // also what is no number
  return times < 0.5 ? 0.5 : times > 3.5 ? 3.5 : times;
}
int32_t vui_key_of(int32_t code);            // a key code of vui.h's for the OS's, less than VUI_KEYS; -1: none
int32_t vui_code_of(int32_t key);            // the first that gives it; -1: none
// What a screen reader has to know of a window's life, told on the first thread once it is so, of ghosts too. CLOSED comes
// first of all that a closing window does: then the OS gives back what it has in `heard`.
enum {
  VUI_HEARD_OPENED,
  VUI_HEARD_CLOSED,
  VUI_HEARD_TITLE,
  VUI_HEARD_PLACE, // or its size or scale
  VUI_HEARD_SHOWN, // or hidden
  VUI_HEARD_FOCUS  // it has the keyboard, or lost it: `focused`
};
void vui_os_heard(vui_window *w, int32_t what);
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
// The display has gone, and the window with it.
void vui_told_lost(vui_window *w);
void vui_told_maximised(vui_window *w, int on);
// Which of the title bar's parts is at x, y: a VUI_BUTTON_…, VUI_CAPTION, or VUI_BUTTON_NONE for the content.
enum { VUI_CAPTION = -1 };
int32_t vui_part_at(vui_window *w, double x, double y);
int vui_solid_at(vui_window *w, double x, double y); // whether the window takes a press there
// `what`: a VUI_DROP_…, `paths` as its text says (FILES only). Gives whether the window takes them there, for the system to
// show: ask it with OVER as often as they move.
int vui_told_drop(vui_window *w, int32_t what, double x, double y, const char *paths);
void vui_told_flags(vui_window *w, int32_t flags); // what holds now, without the program's doing

// --- wishes.c

void vui_wishes_begin(void);
void vui_told_wishes(void); // less motion, dark colours or the accent may have changed

// --- input.c. Codes are the OS's, buttons vui.h's.

enum { VUI_SHORTCUT = 2 + 4 + 8 }; // Control, Alt, Super: with one of them a key types nothing
void vui_told_keyboard(vui_window *w, int has);
// `text`: what it types by itself, in UTF-8, or NULL. It is left out with Control, Alt or Super in `mods`, as a shortcut's:
// where AltGr comes as Control and Alt, the OS side takes those two out of `mods` first.
void vui_told_key(vui_window *w, int32_t code, int32_t action, int32_t mods, const char *text);
// The key alone, for a system whose input method says by itself what it types and what it means to an editor. Gives the modifiers that
// its event has, or -1: it was told up already, and nobody hears of it.
int32_t vui_told_key_only(vui_window *w, int32_t code, int32_t action, int32_t mods);
// Before it, for a press: `x` and `y` of its VUI_KEY, until the next press of that key. 0 and 0 as long as nobody says it.
void vui_key_prints(int32_t code, uint32_t alone, uint32_t shifted);
void vui_told_text(vui_window *w, const char *text); // that no key of ours typed: an emoji panel's
void vui_told_button(vui_window *w, int32_t button, int32_t down, double x, double y, int32_t mods, int32_t clicks);
// `none_down`: no button is, as the system knows. While the pointer is locked it tells nothing.
void vui_told_pointer(vui_window *w, double x, double y, int32_t mods, int none_down);
void vui_told_pointer_left(vui_window *w);
void vui_told_delta(vui_window *w, double x, double y, double raw_x, double raw_y, int32_t mods);
void vui_told_scroll(vui_window *w, vui_event e); // all of a VUI_SCROLL but kind and window
void vui_told_pinch(vui_window *w, vui_event e);  // the same of a VUI_PINCH
void vui_keyboard(vui_window *w);                 // `covered` or `away` changed
vui_window *vui_keyed(void);                      // the window with the keyboard, or NULL
void vui_menu(int on);                            // a menu opens, which takes all input, or closes
void vui_input_begin(void);
void vui_input_closed(vui_window *w);

// --- ime.c: what an input method says of the window's text. Without a text input nothing comes of it. Places are UTF-16
// units of the program's text with what is composed in the selection's place; from -1: none.

typedef struct {
  int64_t from, to;
} vui_span;
int vui_ime_on(vui_window *w);
int vui_ime_composes(vui_window *w);
// Composed is now `text`, with `selected` and `clause` (being converted) counted in it. `replace` gives way to it.
void vui_told_mark(vui_window *w, const char *text, vui_span selected, vui_span clause, vui_span replace);
void vui_told_insert(vui_window *w, const char *text, vui_span replace); // typed, in place of what is composed
void vui_told_unmark(vui_window *w);                                     // what is composed counts as typed
// The caret goes to `to`, and `from` to `to` is selected: places of the input method's text. Nothing where the program told nothing
// of its text. What is composed counts as typed first.
void vui_told_select(vui_window *w, vui_span r);
// So much goes before and after what is selected: UTF-16 units, or with `points` whole code points. For who has no text to count
// in: the places are found here, in what the program told of its text, and half a letter is never left. What is composed counts as
// typed first. Where the program told nothing of its text, a VUI_EDIT_DELETE_BACK or _FORWARD for each, 64 at most.
void vui_told_delete(vui_window *w, int64_t before, int64_t after, int points);
// The program's text around the caret, from malloc, in at most so many bytes of UTF-8, and where in it the selection
// is, in bytes. Without what is composed. NULL: the program told nothing of it, or too much is selected.
char *vui_ime_around(vui_window *w, int64_t room, vui_span *selected);
vui_span vui_ime_selection(vui_window *w);       // in the program's text
char *vui_valid(const char *text); // from malloc: the same, with U+FFFD for what is no UTF-8
int64_t vui_units_in(const char *text, int64_t bytes); // UTF-16 units of the first so many bytes
// For a system that asks: the text of `r`, from malloc, and what of it there is; what is composed; what is selected.
char *vui_ime_text(vui_window *w, vui_span r, vui_span *got);
vui_span vui_ime_marked(vui_window *w);
vui_span vui_ime_selected(vui_window *w);
// A key for an input method that answers at once: `ask` gives it the key, and 1 when it has no use for it. The program
// is told of the key only if it is not the input method's, before the text it types. Gives 1 then.
int vui_key_through(vui_window *w, int32_t code, int32_t action, int32_t mods, int (*ask)(vui_window *w));
void vui_ime_closed(vui_window *w);
// Whether the program said another text, caret or field since the last call than what the input method knows by what it typed itself.
int vui_ime_wrote(vui_window *w);

// --- edit.c, clipboard.c

// What a key means to an editor: a VUI_EDIT_…, or 0. `text`: what it types, as for `vui_told_key`.
int32_t vui_edit_of(int32_t key, int32_t mods, const char *text);
void vui_clipboard_closed(vui_window *w);
void vui_told_clipboard(const vui_system *on, const char *text); // UTF-8; NULL: there is no text on it

// --- choose.c

void vui_told_chosen(vui_window *w, int32_t chosen, const char *const *paths, int64_t count); // as `vui_push_chosen`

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
