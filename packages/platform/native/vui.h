// The platform layer's C API: the same functions on every OS (native/mac today). Input is queued
// here by the OS's callbacks and read by the Velt side, so no Velt code runs inside them except
// the turn (`vui_run`'s callback), which runs the executor and the program's handlers.
//
// Every function belongs to the process's first thread, except `vui_wake`, `vui_swapped`, `vui_swaps` and
// those of files (`vui_file_…`).
#ifndef VUI_H
#define VUI_H

#include <stdint.h>

typedef struct vui_window vui_window;

// What an event is (`kind`), and what its fields hold. Positions and sizes are in points, from
// the content's top left corner.
enum {
  VUI_NONE = 0,
  // a: key (GLFW's codes), b: 0 up, 1 down, 2 repeat, c: mods, d: OS key code; x, y: what it types in the user's layout alone
  // and with Shift, whatever else is held, as code points: a dead key its sign, 0 for none or not known. While it types a
  // character by AltGr both are that, and Control and Alt aren't in mods; a Mac's Option is Alt, and changes neither. (On a
  // release they mean nothing.)
  VUI_KEY = 1,
  VUI_TEXT = 2,         // a: a code point typed
  VUI_MOUSE_MOVE = 3,   // x, y; c: mods; z: when, as `vui_now`
  // a: button, b: 0 up, 1 down, c: mods, d: click count; x, y: where; z: when, as `vui_now`
  VUI_MOUSE_BUTTON = 4,
  // x, y: the offsets in points; z: when, in seconds; a: 1 when precise (a trackpad); b: a VUI_PHASE;
  // c: mods; at_x, at_y: where the pointer is.
  VUI_SCROLL = 5,
  // x, y: the new size; z: the scale (pixels per point); a: 1 it is the window's own, 0 it has it only while it is maximised or in
  // full screen, or on the way there or back
  VUI_RESIZE = 6,
  VUI_FOCUS = 7,        // a: 1 gained, 0 lost
  // The user closes the window, and the program decides. a: 1 the window is lost already and it can't be refused, as when the display
  // server has gone: it comes once for every window, nothing is drawn after it, and the program saves what it can and ends.
  VUI_CLOSE = 8,
  // The display is ready for a frame asked for; x: its time, y: the interval (s). One more comes, not asked for, when a
  // window that nobody saw comes into sight.
  VUI_FRAME = 9,
  VUI_MOUSE_LEAVE = 10, // the pointer left the content
  // The text being composed is now `text` (empty: none), a to b of it selected; the part x to y of
  // it is being converted, c to d of the program's text gives way to it (-1: no such part).
  VUI_COMPOSE = 11,
  VUI_COMMIT = 12,      // text: typed as one; c to d of the program's text gives way (-1: none)
  VUI_MOVE = 13,        // x, y: as `vui_window_x` and `_y`; a: as for VUI_RESIZE; none where the system doesn't tell
  VUI_FULL_SCREEN = 14, // a: 1 it is now, 0 no longer
  VUI_POINTER_LOCK = 15, // a: 1 the pointer is locked now, 0 no longer
  // The mouse moved while the pointer is locked. x, y: how far, as the pointer would have; z, w: as the
  // device measured it, without the OS's acceleration (the same where the OS has one only); c: mods. The
  // jump that locking itself makes is no movement.
  VUI_MOUSE_DELTA = 16,
  VUI_PAD = 17,        // a: the pad, b: 1 it was connected, 0 it is gone
  VUI_PAD_BUTTON = 18, // a: the pad, b: the button, c: 1 down, 0 up; x: how far, 0 to 1
  VUI_PAD_AXIS = 19,   // a: the pad, b: the axis; x: -1 (left, up) to 1 (right, down)
  VUI_LESS_MOTION = 20, // a: 1 the user wants less motion now, 0 no longer
  // For a title bar that the program draws (`vui_window_set_title_parts`): the mouse over its buttons is the
  // OS's, and makes no VUI_MOUSE_*. a: the button it is over (a VUI_BUTTON), b: 1 while that is pressed
  VUI_TITLE_PART = 21,
  VUI_MAXIMISED = 22, // a: 1 it is now, 0 no longer: its maximise button then shows "restore". Of every window
  // What a key means to whoever edits text, or an item of the Mac's menu Edit (whose shortcut makes no VUI_KEY then).
  // a: a VUI_EDIT_…; right after its VUI_KEY and before any text, only while text input is on. One key may make several (a binding of the user's own). Those the system knows but
  // that aren't here make none.
  VUI_EDIT = 23,
  // The answer to `vui_window_ask_clipboard`. a: 1 `text` is what is there, 0 there is none, or nobody gave it.
  // Lines end with \n, and it has no NUL.
  VUI_CLIPBOARD = 24,
  // Two fingers move apart or together on a trackpad. (On a touch screen they are two fingers: VUI_TOUCH.) x: how much larger since the last one (0.1: a
  // tenth, below 0: smaller); b: a VUI_PHASE, never REST, GLIDE or STOP; c: mods; z: when; at_x, at_y: between them.
  // One that the system takes back (it was another gesture) ends with the change that undoes it.
  VUI_PINCH = 25,
  VUI_DARK = 26,  // a: 1 the user wants dark colours now, 0 light ones
  VUI_ACCENT = 27, // a: the user's colour for what is chosen, as `vui_accent`
  // A finger on a touch screen. a: which: the lowest number that is free, its own until it is lifted; b: a VUI_TOUCH_…;
  // c: mods; x, y: where; z: when, as `vui_now`; w: how wide it lies there, in points, 0: not told. It stays the window's
  // that it began in, also outside of it, and the system makes no mouse of it. (A pen is no finger: it is a mouse.)
  VUI_TOUCH = 28,
  VUI_WINDOW_FLAGS = 29, // a: `vui_window_flags` now: the system took VUI_WINDOW_CLEAR away, or gave it back
  // Files that somebody drags from another program, over a window that takes them (`vui_window_take_files`). b: a VUI_DROP_…;
  // x, y: where. What is dragged from a browser or a mail and is no file yet makes none.
  VUI_DROP = 30,
  // Somebody listens to what is in the window, a screen reader or another program: a: 1 from now on, 0 no longer. After
  // the 1 the program gives the whole tree (`vui_window_heard`), and from then on what changed, until the 0. A window that
  // opens while somebody listens is told too.
  VUI_HEARD = 31,
  // They ask for something, of a node that `can` it. a: a VUI_ASK_…; c, d: its id, the lower and the upper half.
  // SHOW: b: 0 the node itself; or, of one that has a `count`, which of its rows, from 1: the one whose index is b - 1, also when
  // it has no node as it isn't there yet. More than there are is refused. STEP: b: 1 up, -1 down. SET_NUMBER: x. SET_TEXT: text. SCROLL: b: a VUI_EDIT_PAGE_UP, PAGE_DOWN, LEFT or RIGHT. NAMED: b: which
  // of its `actions`. SELECT: from x to y, where the caret then is: places in the field's text, as its paragraphs with a \n
  // between each two, in UTF-16. The node may be gone by the time the program reads this.
  // REPLACE: what is from x to y in that text, x <= y, becomes `text`; an empty one takes it out. It is no SET_TEXT, with which
  // what the user types meanwhile would be lost. Only of a node that can SET_TEXT and is neither disabled nor read-only.
  // The places are of the text as the reader heard it, and b says which that was: the number of the update that the adapter took
  // last, as it stood in the bytes (native/common/heard.h). The program counts them, one more for each that it sends, from 1 to
  // 2147483647 and then from 1 again; which of two is later is told by the shorter way round. It refuses when that field's own
  // text, and nothing else in the window counts, has changed since that update, sent or not, and never moves the places. It
  // looks too whether both are in the text and cut no letter of two units. If all is well it is as if the user had typed. Of a secret field the places are right, as there is a dot for each unit; `text` is what was really
  // typed: it goes into the field and nowhere else, into no log either.
  // With VUI_ASK_SELECT b says the same, for its places; 0: the adapter doesn't know.
  VUI_ASK = 32,
  // The answer to `vui_window_choose`. a: a VUI_CHOSEN_…; with PATHS `text` is what was chosen, each path followed by \n, as the system
  // writes them. One with a \n in it, or that isn't UTF-8, is left out; when none is left it is a CANNOT: the user did choose. Never
  // dropped, and nothing of it goes into a log.
  VUI_CHOSEN = 33,
  // --- What a phone tells. A desktop never does: it is never paused, nothing covers a window there, and no link opens an app yet.
  // a: 1 nothing of the window is seen any more, and the program may be ended without another word; 0 it is seen again. (Seen, but
  // without the user's input, as under a sheet of the system's or beside another app, is VUI_FOCUS.) The turn with the 1 runs inside
  // the system's call, and what must be kept is written in it: when it is over the program has drawn its last. While it is paused
  // `vui_window_visible` is 0 and no VUI_FRAME comes; after the 0 comes one, asked for or not.
  VUI_PAUSED = 34,
  VUI_MEMORY = 35, // the system is short of it: what can be made anew is to be let go. Also while paused
  // What of the window is covered: x: at its top, y: right, z: bottom, w: left, by a camera, round corners or bars; at_y: how high
  // the keyboard on the screen stands from the window's bottom edge, over what is covered there, 0: none. So a page ends at the
  // larger of z and at_y. Told once, as it will be, when the system begins to move it; at_x: how many seconds that takes, 0: none.
  // With another size it comes in the same turn, right after the VUI_RESIZE.
  VUI_COVERED = 36,
  // The user goes back, in a window that takes it (`vui_window_set_takes_back`). a: a VUI_TOUCH_…; x: how far the finger is, 0 to 1;
  // b: from which edge, 1 left, 2 right, 0: none, it was a button. Each BEGIN is followed by one END, it is done, or one CANCEL. An
  // END without a BEGIN is a whole one, and on many phones each is: who shows nothing on the way heeds the END alone.
  VUI_BACK = 37,
  // text: the address that opened the app, or that came while it ran. Each comes, in order, the first ones once there is a window.
  // It is from outside, from anybody: nothing of it is checked, and it goes into no log. At most VUI_LINK_MOST bytes.
  VUI_LINK = 38,
  // The system's input puts the caret, as a keyboard on the screen does when its own cursor is moved: c, d: the selection's two ends
  // in the program's text, UTF-16 units, counted as a VUI_COMMIT's. d is where the caret is drawn and typing goes on, which is all
  // a program may count on; c is the other end, c == d: nothing is selected. Only while text input is on and the program told its
  // text: both are in what it told, and cut no letter of two units. What was composed counted as typed before it. Never of a secret
  // field. The program sets its caret and tells its text again, as after a VUI_COMMIT.
  VUI_SELECT = 39,
  // --- Of every system again.
  VUI_TEXT_SCALE = 40, // x: how many times larger than usual the user wants text now, as `vui_text_scale`
  VUI_LESS_TRANSPARENCY = 41, // a: 1 the user wants less of it, 0 no longer, as `vui_less_transparency`
  VUI_MORE_CONTRAST = 42 // a: the same, as `vui_more_contrast`
};
// NONE: the user chose nothing. CANNOT: the system has no such dialog, or it failed: the program may ask in a way of its own.
enum { VUI_CHOSEN_PATHS = 1, VUI_CHOSEN_NONE = 2, VUI_CHOSEN_CANNOT = 3 };
// As the bits HEARD_CAN_… in native/common/heard.h, and two more.
enum {
  VUI_ASK_PRESS = 1, VUI_ASK_FOCUS = 2, VUI_ASK_STEP = 4, VUI_ASK_SET_NUMBER = 8, VUI_ASK_SET_TEXT = 16, VUI_ASK_SELECT = 32,
  VUI_ASK_OPEN = 64, VUI_ASK_CLOSE = 128, VUI_ASK_SHOW = 256, VUI_ASK_DISMISS = 512, VUI_ASK_MENU = 1024,
  VUI_ASK_SCROLL = 2048, VUI_ASK_NAMED = 4096, VUI_ASK_REPLACE = 8192
};
// OVER: they are over the window, or were moved there. Then LEAVE: they are over it no longer; or FILES: they were let go
// here, and `text` is their paths, each followed by \n, in the order given. One with a \n in it, or that isn't UTF-8,
// is left out; when none is left it is a LEAVE. The files stay whose they were: they are to be read, not moved.
enum { VUI_DROP_OVER = 1, VUI_DROP_LEAVE = 2, VUI_DROP_FILES = 3 };
// Every BEGIN is followed by one END, or by one CANCEL: the system took the finger, or the window lost the user's input
// (it was hidden or minimised, or a menu opened), and what the finger began is to be undone. None begins while a menu is
// open, a sheet covers the window or its space isn't shown.
enum { VUI_TOUCH_BEGIN = 1, VUI_TOUCH_MOVE = 2, VUI_TOUCH_END = 3, VUI_TOUCH_CANCEL = 4 };
// The caret goes there; with VUI_EDIT_SELECT added the selection's end does. Left and right are as seen, words and
// paragraphs as read. A line is one on the screen, a paragraph goes on to the next \n.
enum {
  VUI_EDIT_LEFT = 1, VUI_EDIT_RIGHT = 2, VUI_EDIT_UP = 3, VUI_EDIT_DOWN = 4,
  VUI_EDIT_WORD_LEFT = 5, VUI_EDIT_WORD_RIGHT = 6,
  VUI_EDIT_LINE_START = 7, VUI_EDIT_LINE_END = 8,
  VUI_EDIT_PARAGRAPH_START = 9, VUI_EDIT_PARAGRAPH_END = 10,
  VUI_EDIT_PAGE_UP = 11, VUI_EDIT_PAGE_DOWN = 12,
  VUI_EDIT_DOCUMENT_START = 13, VUI_EDIT_DOCUMENT_END = 14,
  VUI_EDIT_BACK = 15, VUI_EDIT_FORWARD = 16, // one letter, as read (macOS only)
  VUI_EDIT_SELECT = 32,
  // These take away the selection if there is one, or else from the caret to there.
  VUI_EDIT_DELETE_BACK = 64, VUI_EDIT_DELETE_FORWARD = 65,
  VUI_EDIT_DELETE_WORD_BACK = 66, VUI_EDIT_DELETE_WORD_FORWARD = 67,
  VUI_EDIT_DELETE_LINE_START = 68, VUI_EDIT_DELETE_LINE_END = 69,
  VUI_EDIT_DELETE_PARAGRAPH_START = 70, VUI_EDIT_DELETE_PARAGRAPH_END = 71,
  // Return, Tab, Shift and Tab, Escape. What a field makes of them is the program's: they come as no text.
  VUI_EDIT_NEWLINE = 80, VUI_EDIT_TAB = 81, VUI_EDIT_BACK_TAB = 82, VUI_EDIT_CANCEL = 83,
  // macOS only: the letters around the caret change places; what was last deleted to an end comes back.
  VUI_EDIT_TRANSPOSE = 84, VUI_EDIT_YANK = 85,
  VUI_EDIT_COPY = 96, VUI_EDIT_CUT = 97, VUI_EDIT_PASTE = 98, VUI_EDIT_UNDO = 99, VUI_EDIT_REDO = 100,
  VUI_EDIT_SELECT_ALL = 101
};
// A longer address is let go, with a line in the log that doesn't say it.
enum { VUI_LINK_MOST = 8 << 10 };
// What is typed into a field, and the rest that a keyboard on the screen goes by (`vui_window_set_text_kind`). Of GO, FIND, SEND, NEXT
// and DONE one at most: what its return key says.
// NUMBER: digits alone; DECIMAL: with the sign between whole and parts; CODE: one that was sent to the user, for this one time.
enum {
  VUI_KIND_TEXT = 0, VUI_KIND_MAIL = 1, VUI_KIND_ADDRESS = 2, VUI_KIND_NUMBER = 3, VUI_KIND_PHONE = 4, VUI_KIND_SEARCH = 5,
  VUI_KIND_DECIMAL = 6, VUI_KIND_CODE = 7
};
enum {
  // It is shown as dots: nothing of it is learnt, suggested or said, and the system's side keeps no copy of it.
  VUI_FIELD_SECRET = 1,
  VUI_FIELD_LINES = 2,  // it has several lines: return begins another
  VUI_FIELD_GO = 4, VUI_FIELD_FIND = 8, VUI_FIELD_SEND = 16, VUI_FIELD_NEXT = 32, VUI_FIELD_DONE = 64,
  // A secret that is made now, not one the user has: the system may offer one, where it does. Never without SECRET: who says FRESH
  // alone has said both.
  VUI_FIELD_FRESH = 128,
  // What is typed into has no text of its own, as a date's parts: each letter comes as it is typed, nothing is suggested, corrected
  // or held back as a word, and the system's side keeps no copy, as of a secret. It is shown, and may be learnt.
  VUI_FIELD_BARE = 256
};
// The buttons of a title bar.
enum { VUI_BUTTON_NONE = 0, VUI_BUTTON_MINIMISE = 1, VUI_BUTTON_MAXIMISE = 2, VUI_BUTTON_CLOSE = 3 };

// Where in a gesture a VUI_SCROLL is. A wheel with steps has none.
enum {
  VUI_PHASE_NONE = 0,
  VUI_PHASE_REST = 1,  // fingers lie on the pad: what glides stops
  VUI_PHASE_BEGIN = 2,
  VUI_PHASE_MOVE = 3,
  VUI_PHASE_END = 4,   // they are lifted (or were never moved)
  VUI_PHASE_GLIDE = 5, // the OS goes on by itself, slower and slower
  VUI_PHASE_STOP = 6   // that is over
};

typedef struct vui_event {
  int32_t kind;
  int32_t a;
  int32_t b;
  int32_t c;
  int32_t d;
  double x;
  double y;
  double z;
  double at_x;
  double at_y;
  double w;
  vui_window *window;
  // UTF-8 from malloc, or NULL. The queue's from `vui_push` on; what `vui_next_event` gave lives
  // until the next call of it.
  char *text;
} vui_event;

// The app: `vui_begin` gives 1 when one already runs (one per process), 2 when the OS can't (it is out of files, say).
int32_t vui_begin(void);
void vui_end(void);
// Runs the OS's loop until `vui_stop`. `turn(context)` is called whenever there is input or
// `vui_wake` was called, also while the OS tracks a live resize or an open menu.
typedef void (*vui_turn)(void *context);
void vui_run(vui_turn turn, void *context);
void vui_stop(void);
// The app's own code failed, and its loop is about to be stopped for it: `message` is the error as the app worded it, which is the
// app's to keep free of what a user typed. Where the loop is the system's and never comes back to the program, as on a phone, nobody
// would hear of the error after: there the line goes to the system's log and the process ends as one that failed. Elsewhere this does
// nothing, and the program says it itself.
void vui_failed(const char *message);
// Makes the loop call `turn` soon: safe on any thread (ForeignLoopWake.callback's shape). Before the first `vui_begin` it does
// nothing; `vui_run` begins with a turn anyway.
void vui_wake(void *context);
void *vui_wake_fn(void);
// `velt dev` has put new code into the program: counts it, and wakes the loop. Safe on any thread, never waits; also when no app runs.
void vui_swapped(void);
// How many times that was. On any thread.
int64_t vui_swaps(void);
// The clock of a frame's time and of input: seconds, from any moment.
double vui_now(void);
// 1 when the user has asked the OS for less motion. Each open window is told of a change (VUI_LESS_MOTION).
int32_t vui_less_motion(void);
// 1 when the user has asked the OS for less transparency: what is seen through is to be a plain surface. 0: they haven't, or the OS has
// no such setting. Each open window is told of a change (VUI_LESS_TRANSPARENCY).
int32_t vui_less_transparency(void);
// 1 when the user wants stronger contrast than usual; 0 as above. Each open window is told of a change (VUI_MORE_CONTRAST). (Windows'
// high contrast counts as it, and brings colours of the user's own, which nobody is told of.)
int32_t vui_more_contrast(void);
// 1 when the user wants dark colours, 0: light ones, or the OS doesn't say. Each open window is told of a change.
int32_t vui_dark(void);
// The colour the user has chosen for what is selected, 0xRRGGBB in sRGB; -1: none, or the OS doesn't say. As above.
int32_t vui_accent(void);
// How many times larger than usual the user wants text, by the system's setting for all programs: 1 as a rule, and 1 where the
// system has none or doesn't say; never less than 0.5 or more than 3.5. Each open window is told of a change (VUI_TEXT_SCALE).
// It is the factor for running text: how much less large text grows is the program's matter.
double vui_text_scale(void);
// The modifier of an app's own shortcuts, as a bit of mods: Command on macOS, Control elsewhere.
int32_t vui_main_modifier(void);
// The folder in which this user's programs keep their settings, a whole path in UTF-8 without a slash at its end. It may not
// be there yet. NULL: the system names none. The text is the platform's, and lives until the next call. On the first thread;
// also before `vui_begin`, without a window or an application: a program's modules ask for it as they are loaded.
const char *vui_settings_folder(void);
// Which copy of the app this is ("store", "staging" …), where the system's view was given that name with the packed app, as on a phone.
// "": none was given; a desktop's app reads it from the file beside the program instead. The one program is the same in every copy.
// Lives as long as the process, and is there before `vui_run`.
const char *vui_app_variant(void);
// 1: a name was given with the packed app and is none, so the app was packed wrongly: `vui_app_variant` is "" then, which must not be
// taken for "none was given": the program says so, and doesn't look for the name elsewhere.
int32_t vui_app_variant_wrong(void);
// What the app said yes to in its settings, where the system's view was given that with the packed app, as on a phone: names as "camera microphone",
// at most VUI_ALLOWS_MOST bytes. NULL: this system has no view that says so, as a desktop, whose app reads it from the file beside the program.
// "": nothing; also where a phone's view or a page was given nothing, as nobody may be asked then. "*": all, which no packer writes: only what starts an
// app for who works on it says so, as the page of `velt dev`. Who reads the list takes all of it or, where one name in it is none, nothing. Lives as long as the process.
enum { VUI_ALLOWS_MOST = 255 };
const char *vui_app_allows(void);
// 1: on this system one types on the screen, by a keyboard that comes up while text input is on, as on a phone; 0: by keys, as on a
// desktop. So what is typed into and has no text of its own (VUI_FIELD_BARE) turns text input on only where that brings its keyboard:
// elsewhere its keys come as they are, and no input method holds them back.
int32_t vui_types_on_screen(void);
// Which system the program was built for, a VUI_FOR_…, never 0: for looks that differ by it and for nothing else, as the program does the
// same on every system. An iPad is IOS, and a page is WEB, whatever its browser runs on. It stays as long as the process lives. On any
// thread, and before `vui_begin` too.
enum { VUI_FOR_MAC = 1, VUI_FOR_WINDOWS = 2, VUI_FOR_LINUX = 3, VUI_FOR_IOS = 4, VUI_FOR_ANDROID = 5, VUI_FOR_WEB = 6 };
int32_t vui_built_for(void);
// Whether `name` can be a variant's: 1 to 64 of the letters a to z and A to Z, the digits, "-" and "_". The one rule, for who packs
// and for who reads.
int32_t vui_is_variant_name(const char *name);

// Files that are kept whole. On any thread, and before `vui_begin` too. `path`: whole, in UTF-8. `error` and what comes back
// of `vui_file_replace`: 0, or the system's number for what went wrong, of which `vui_file_error` gives the text.
//
// A lock between programs, on a file of its own, which is made if it isn't there and stays. Never waits: NULL with an
// `error` of 0 means that another has it, in this program or in another. It is let go when the program ends in any way.
typedef struct vui_guard vui_guard;
vui_guard *vui_file_lock(const char *path, int32_t *error);
void vui_file_unlock(vui_guard *g);
// Puts these bytes in the place of the file, or makes it: they are written beside it, forced onto the disk, and given its
// name. Until then they are in a file that nobody had, `.velvet-<number of the program>-<n>.new`: no other is touched, and
// only a program that is ended meanwhile leaves it there. Who reads finds the old file or the new one, never half. When it
// fails the old one is as it was, and nothing is left beside it. One at a time for a `path`: who writes has the lock. In
// place of a link the file itself is put, and what the link led to stays as it was. It waits for the disk: not for the
// thread that draws.
int32_t vui_file_replace(const char *path, const void *data, uint64_t size);
// The system's text for `error`, cut to `size` bytes with the 0 at its end.
void vui_file_error(int32_t error, char *text, int32_t size);

// Whether the OS draws the buttons of `title_bar` 1. 0: the program draws them, and says where they are with
// `vui_window_set_title_parts`; until it did, the window has the OS's ordinary bar.
int32_t vui_draws_title_buttons(void);

// `flags` of `vui_window_open`. What can't be had is left out without an error: `vui_window_flags` tells.
enum {
  // What is behind the window is seen where nothing is drawn: no background, and no shadow round it. The colours of its
  // surface are multiplied by their alpha. For the window's whole life, and with a `title_bar` of 2 only. It is a window
  // like any other to the user: in the task bar or the Dock, and among those they switch between.
  VUI_WINDOW_CLEAR = 1,
  VUI_WINDOW_ON_TOP = 2 // it stays above the windows of other programs (`vui_window_set_on_top`)
};

// A window, not shown yet, with its top left corner at x, y from the main display's (NAN: centred).
// `title_bar`: 0 the OS's, 1 its buttons over the content, 2 none.
// Sizes are true points everywhere. Positions are of the frame that is seen (no invisible borders), and good for
// giving back to the same system only: with displays of several scales they aren't points of one plane. A system
// may neither tell them (0 then) nor take them (Wayland).
vui_window *vui_window_open(const char *title, double x, double y, double width, double height,
                            int32_t title_bar, int32_t flags);
// Which of the flags hold now. CLEAR is lost while X11 has no compositor: what isn't drawn is black then, so the program
// draws a background. VUI_WINDOW_FLAGS tells of that; the others are only to be asked for.
int32_t vui_window_flags(vui_window *w);
// Gives whether it is so now: 0 where the system lets no program do it (Wayland).
int32_t vui_window_set_on_top(vui_window *w, int32_t on);
// The parts of a CLEAR window that take the pointer, each x, y, width, height in points from the content's top left corner.
// A press beside them (of a mouse, a finger or a pen) and a scroll go to what is behind, another program's window too, and
// make no event here; VUI_MOUSE_LEAVE comes when the pointer goes there. What began inside stays the window's until it is
// up. `count` below 0: all of it, as at first; 0: none, and then only the program itself can bring the window back to the
// user. Copied. They stay where they are when the size changes: say them anew. No effect on a window that isn't CLEAR.
void vui_window_set_solid(vui_window *w, const double *parts, int32_t count);
// Whether files may be let go over the window; not at first, and the system shows that. Beside the solid parts of a CLEAR
// window it takes none.
void vui_window_take_files(vui_window *w, int32_t on);
void vui_window_close(vui_window *w);
void vui_window_set_title(vui_window *w, const char *title);
void vui_window_set_size(vui_window *w, double width, double height);
// The content is never smaller, for the user nor for `vui_window_set_size`.
void vui_window_set_min_size(vui_window *w, double width, double height);
double vui_window_x(vui_window *w);
double vui_window_y(vui_window *w);
void vui_window_set_position(vui_window *w, double x, double y);
// Makes it as large as its screen, or as it was. Before it is shown: it opens so, on the screen it is placed on. VUI_MAXIMISED
// tells. No effect where the system has no such thing.
void vui_window_set_maximised(vui_window *w, int32_t on);
// What the system puts around the content of a window with that title bar (as for `vui_window_open`): left, top, right, bottom,
// in points. All 0 where it isn't known before the window is there (X11, which then moves a window that was given a place onto
// its screen by itself, once the frame is known).
void vui_frame_around(int32_t title_bar, double sides[4]);
// The parts of the screens that windows may have (without task bars, docks and menus), the main one first. Each is x, y, width
// and height as positions are counted (`vui_window_x`), and how long a point of a window's size is there in that count: 1, but on
// Windows where screens have several scales. Gives how many there are, of which at most `most` are written; 0: the system
// doesn't say where windows are (Wayland, or no display). On the first thread, also before a window is open.
typedef struct {
  double x, y, width, height, point;
} vui_screen;
int32_t vui_screens(vui_screen *all, int32_t most);
// Shows it in front of the app's others, without the keyboard, or hides it.
void vui_window_set_visible(vui_window *w, int32_t visible);
// 0 while it is minimised too. Not when the user did that on Wayland, where nobody tells the program: it counts as
// visible, and only gets no frames.
int32_t vui_window_visible(vui_window *w);
// To the Dock or the task bar, as by its own button; showing it brings it back. Nothing happens while it is hidden, nor
// where the system has no such place or keeps a window in full screen where it is (macOS).
void vui_window_minimise(vui_window *w);
// Shows it, gives it the keyboard and brings the app forward; where an app may only ask for that, asks.
void vui_window_focus(vui_window *w);
// A hidden window goes there once it shows.
void vui_window_set_full_screen(vui_window *w, int32_t on);
// The window follows the pointer until the left button, which is down, is up.
void vui_window_drag(vui_window *w);
// The pointer's shape over the content, by CSS's name for it; one the OS lacks is its nearest, or its arrow.
void vui_window_set_cursor(vui_window *w, const char *name);
// How much of the content's top the OS's buttons take, in points: `room[0]` from its left edge, `room[1]` from its right edge,
// each with the same margin on both sides of them, and `room[2]`: how high the bar is that they stand in. All 0 while none of
// them lies over the content: with the OS's ordinary bar, with none, in full screen, and where the program draws its own. Another
// once the window goes to full screen or back (VUI_FULL_SCREEN), and at no other time.
void vui_window_title_buttons(vui_window *w, double room[3]);
// Whether the window has a bar, or its buttons, from the OS now. 0 for a `title_bar` of 0: the system gives none, the program draws it.
int32_t vui_window_has_title_bar(vui_window *w);
// What the program drew as its title bar, each part as x, y, width, height in points from the content's top left
// corner. `buttons`: three, minimise, maximise and close (a width of 0: no such button); `captions`: `count` of them.
// The OS side then moves the window by the captions, and does what the buttons are for (close gives VUI_CLOSE). A
// button wins where it lies over a caption; the mouse reaches the program nowhere in either, so a search field in
// the bar is a gap between two captions. Copied. No effect where the OS draws the buttons.
void vui_window_set_title_parts(vui_window *w, const double *buttons, const double *captions, int32_t count);
double vui_window_width(vui_window *w);
double vui_window_height(vui_window *w);
double vui_window_scale(vui_window *w);
// Asks for one VUI_FRAME event at the display's next refresh; asking again before it does nothing.
void vui_window_request_frame(vui_window *w);
// What a GPU surface is made from: the CAMetalLayer on macOS, a struct of its own on Linux (native/linux/linux.h), the
// HWND on Windows. An odd one is a ghost's (`vui_test_ghosts`; the Mac's have a layer): the address of an int32_t, plus 1,
// that isn't 0 while the ghost is shown. That number is never given back: it may be read after the window closed, and is
// 0 then. What is drawn goes into a texture (packages/gpu/native/gpu.h).
void *vui_window_surface(vui_window *w);
// Hides the pointer and keeps it in place while the mouse gives VUI_MOUSE_DELTA, or gives it back. Only
// for the window that has the keyboard, and only while it has it. Gives 1 when it is locked now. Each
// change makes a VUI_POINTER_LOCK, also one the program didn't ask for.
int32_t vui_window_lock_pointer(vui_window *w, int32_t on);
// Turns text input on, with the caret's place in the content (candidate windows appear there), or
// off. `text` is the program's text around the caret, which starts at `start` in the whole of it and
// has `from` to `to` selected (UTF-16 units); a negative `start`: unknown.
void vui_window_set_text_input(vui_window *w, int32_t on, double x, double y, double width,
                               double height, const char *text, int64_t start, int64_t from,
                               int64_t to);
// What is typed there: a VUI_KIND_…, and VUI_FIELD_… as bits. Said before text input is turned on, and it stays until it is said anew.
void vui_window_set_text_kind(vui_window *w, int32_t kind, int32_t flags);
// Brings a keyboard on the screen back that the user sent away ("back", its own key): the user tapped what they type into, also where that
// had the focus already, or went on to another field. No effect while text input is off, and where one doesn't type on the screen.
void vui_window_ask_keyboard(vui_window *w);
// What is covered now, as VUI_COVERED has it: top, right, bottom, left, the keyboard. For the first picture; then the events tell.
void vui_window_covered(vui_window *w, double all[5]);
// Whether the window would go back somewhere, as from a dialog or a second page; not at first. The system asks before the user has
// decided, as it shows where "back" leads while the finger moves: so it is said as soon as it is so, not when VUI_BACK comes. While
// it doesn't, "back" is the system's, and leaves the app. A desktop's host does nothing with it.
void vui_window_set_takes_back(vui_window *w, int32_t on);
// Whether the system has a way back of its own, a finger's or a button: 1 on a phone, which tells it as VUI_BACK, and in a browser, whose
// own "back" is told as a step of its history. 0: none, as on a desktop, and the program may find a finger that goes back itself. The
// same as long as the program runs; on any thread.
int32_t vui_leads_back(void);
// What a screen reader hears of the window: what changed since the last call, in the format of native/common/heard.h.
// Copied. The adapter keeps the tree and answers the system from it alone, also in the middle of a turn: it never calls the
// program for it. The system may ask from other threads (UI Automation, D-Bus): whether the adapter has itself asked on
// the first thread or guards its copy with a lock is its own affair, and what is an action goes by the queue (VUI_ASK) and
// `vui_wake`. Before the first call the window is empty. No effect while nobody listens.
void vui_window_heard(vui_window *w, const void *bytes, int64_t length);
// Has it said, though it isn't in the tree. `urgent`: 1 at once, 0 when what is being said is over.
void vui_window_announce(vui_window *w, const char *text, int32_t urgent);
// 1 while the user drags the window's edge: frames must then reach the screen with the resize.
int32_t vui_window_resizing(vui_window *w);

// Gamepads: from `vui_pads_start` to `vui_end`. Buttons and axes count as in a browser's standard gamepad
// (src/gamepad.velt); `which` is a button, or VUI_PAD_BUTTONS + an axis. What is read is the pad's state
// now, all at rest while none of our windows has the keyboard.
enum { VUI_PADS = 8, VUI_PAD_BUTTONS = 17, VUI_PAD_ALL = 21 };
void vui_pads_start(void);
int32_t vui_pad_connected(int32_t pad);
const char *vui_pad_name(int32_t pad);
double vui_pad_value(int32_t pad, int32_t which);
int32_t vui_pad_down(int32_t pad, int32_t button);
// Shakes its heavy and its light motor, each 0 to 1 strong, in place of what they do now. Gives 0 when
// it can't.
int32_t vui_pad_rumble(int32_t pad, double strong, double weak, double seconds);

// The clipboard, plain text only (UTF-8). Setting is done at once. Reading is asked for: another program may have
// to send it, which nobody waits for, so exactly one VUI_CLIPBOARD comes to `w` for each asking, within 2 seconds.
// Ghosts have a clipboard of their own, never the user's. What is on it goes into no message and no log.
// A text of more than VUI_PASTE_MOST bytes is as if nothing were there, never a part of it: another program decides how
// much it sends, and the size is looked at while it comes in. One that isn't there whole within 1.5 seconds is given up.
#ifndef VUI_PASTE_MOST // (a test has fewer)
#define VUI_PASTE_MOST (64 << 20)
#endif
void vui_clipboard_set(const char *text);
void vui_window_ask_clipboard(vui_window *w);

// Shows the system's dialog over `w`, in which the user chooses a folder (VUI_CHOOSE_FOLDER) or files to open, one or, with
// VUI_CHOOSE_MANY, several. Returns at once, and turns go on; exactly one VUI_CHOSEN comes for each call that gives 1. 0: `w` shows one
// already, which comes to the front, and nothing more comes. `title`: what it is for; empty: the system's own words. `from`: the folder
// in which it begins, a whole path; empty, as a rule: where the user chose last. The system may look that folder up at once, so a path
// on another computer is asked for there: give none that the user has said nothing of. A system may leave both unheeded. Meanwhile `w`
// may get keys and the pointer, or none. When `w` is closed the dialog goes soon after, and nothing comes.
enum { VUI_CHOOSE_FOLDER = 1, VUI_CHOOSE_MANY = 2 };
int32_t vui_window_choose(vui_window *w, int32_t flags, const char *title, const char *from);

// Opens the address in what the user has for it, their browser or mail program, and waits for neither. UTF-8, http, https or mailto: the caller has
// checked it (src/link.velt); one that begins otherwise is refused here too. It goes to the system as an address, never through a shell. 1: handed
// to the system, which doesn't promise that a page came up. 0: refused, or the system said at once that it can't. Ghosts open nothing. First thread.
int32_t vui_open_link(const char *url);

// The queue. The oldest event, taken off it (VUI_NONE: empty). A full queue drops new events
// (counted), except a close.
vui_event vui_next_event(void);
int64_t vui_dropped(void);
void vui_push(vui_event e);
// Takes a closed window's events off it: the next window may get its address.
void vui_forget(vui_window *w);
// The same for a text input that is over: takes off what was composed; what was typed stays, but its
// place to replace was in a text that is no longer the one. `vui_outdated` does it to one event, and
// gives 1 when nothing is left of it.
void vui_forget_text(vui_window *w);
int32_t vui_outdated(vui_event *e);

// Tests: input given to the window as the OS gives it (an NSEvent sent to the window). `key`: as in a VUI_KEY,
// GLFW's; the event has the OS's code for it.
void vui_test_key(vui_window *w, int32_t key, const char *text, int32_t down, int32_t mods);
// A modifier key: `mods` are those down once it changed.
void vui_test_modifier(vui_window *w, int32_t key, int32_t mods);
void vui_test_mouse(vui_window *w, int32_t button, int32_t down, double x, double y);
// Tests: with modifier keys, as the so many-th click at that place.
void vui_test_click(vui_window *w, int32_t button, int32_t down, double x, double y, int32_t mods,
                    int32_t clicks);
// Tests: a scroll with the pointer at x, y. `phase` as above.
void vui_test_scroll(vui_window *w, double x, double y, double dx, double dy, int32_t phase);
// Tests: two fingers around x, y make it larger by `by`. (On a Mac VUI_PHASE_STOP: the system takes it back.)
void vui_test_pinch(vui_window *w, double x, double y, double by, int32_t phase, int32_t mods);
// Tests: a finger; `id` is the test's own for it, not the number it gets.
void vui_test_touch(vui_window *w, int32_t id, int32_t what, double x, double y);
// Tests: the error that `vui_failed` was given while no phone's host listened, as a host that begins now would be told it; "" when
// there is none. It is forgotten with this.
const char *vui_test_failed(void);
// Tests: what a phone tells, as the events have it. `all`: top, right, bottom, left, the keyboard. `vui_test_back` gives 0 when the
// window doesn't take it, `vui_test_text_kind` the kind, and the flags 8 bits higher.
void vui_test_paused(vui_window *w, int32_t on);
void vui_test_memory(vui_window *w);
void vui_test_covered(vui_window *w, const double all[5], double seconds);
int32_t vui_test_back(vui_window *w, int32_t what, double how_far, int32_t edge);
void vui_test_link_in(vui_window *w, const char *url);
// Tests: the name that a phone's view was given with the packed app, as its host tells it: once in a process, before anything asks.
void vui_test_variant(const char *name);
// Tests: what the app said yes to, told beside it the same way.
void vui_test_allows(const char *names);
// Test support: the program begins on a system with a view that was given no such list (`vui_app_allows`).
void vui_test_no_allows(void);
// Tests: as if one typed on the screen here (1), or by keys (0).
void vui_test_types_on_screen(int32_t on);
// Tests: as if it were built for that one, a VUI_FOR_…; 0: as it is.
void vui_test_built_for(int32_t as);
int32_t vui_test_takes_back(vui_window *w);
int32_t vui_test_text_kind(vui_window *w);
int32_t vui_test_asked_keyboard(vui_window *w); // 1: asked for since the last call
// Tests: the shape the pointer would have over the content, by CSS's name.
const char *vui_test_cursor(vui_window *w);
// Whether the window takes a press at x, y in the content, as `vui_window_set_solid` was told.
int32_t vui_test_solid(vui_window *w, double x, double y);
// Files are dragged over the window, away from it, or let go there (`what`: a VUI_DROP_…); `paths` as VUI_DROP's text.
void vui_test_drop(vui_window *w, int32_t what, double x, double y, const char *paths);
// Tests: a ghost shows no dialog, it only waits, and this answers: a VUI_CHOSEN_…, and the paths, each followed by VUI_TEST_PATH_END, so
// that one may have a \n in it. 0: it wasn't asked for one.
enum { VUI_TEST_PATH_END = 0x1E };
int32_t vui_test_choose(vui_window *w, int32_t chosen, const char *paths);
// Tests: the address asked for last since ghosts were switched on, "" when none was: with ghosts on a link is noted, never opened. Valid until
// the next.
const char *vui_test_link(void);
// Tests: the mouse moved to there; or by so much, with `raw_x`, `raw_y` as the device measured it.
void vui_test_mouse_move(vui_window *w, double x, double y);
void vui_test_mouse_delta(vui_window *w, double x, double y, double raw_x, double raw_y);
// Tests: a pad that is none is connected (gives its place), changed, taken away. No real one is looked
// at from the first on, until the app ends.
int32_t vui_test_pad(void);
void vui_test_pad_set(int32_t pad, int32_t which, double value);
void vui_test_pad_leave(int32_t pad);
void vui_test_close(vui_window *w);
void vui_test_lose(vui_window *w);
void vui_test_quit(void);
// Tests: how many windows there are, opened and not yet destroyed.
int32_t vui_test_windows(void);
// Tests: as if the user had asked for less motion (1), or not (0), or as it really is (-1).
void vui_test_less_motion(int32_t on);
// Tests: the same for less transparency and for more contrast.
void vui_test_less_transparency(int32_t on);
void vui_test_more_contrast(int32_t on);
// Tests: the same for dark colours; and a colour for `vui_accent` (-1: none, -2: as it really is).
void vui_test_dark(int32_t on);
void vui_test_accent(int32_t rgb);
// Tests: as if the user wanted text so many times larger; 0: as it really is.
void vui_test_text_scale(double times);
// Tests: an event that only some systems make.
void vui_test_event(vui_window *w, int32_t kind, int32_t a, int32_t b);
// Tests: how often the user's own clipboard has changed, where the system counts it (else 0): ghosts leave it alone.
int64_t vui_test_clipboard_changes(void);
// Tests: windows opened from now on are ghosts: nobody sees them, they never activate the app, and they
// only play having the keyboard, full screen, dragging and the pointer lock. Off again when an app begins.
void vui_test_ghosts(int32_t on);
// Tests: minimises a ghost, or brings it back: off the screen, with AppKit's notification.
void vui_test_minimise(vui_window *w, int32_t on);
// `w` or the app loses the user's input to a menu (0), a sheet over `w` (1) or another space (2).
// 3: AppKit says that `w` loses the keyboard, or gets it, as when the user goes to another app.
void vui_test_interrupt(vui_window *w, int32_t which, int32_t on);
// Tests: what the OS holds of the window, in words that live until the next call.
const char *vui_test_state(vui_window *w);
// Tests: a live resize to that size in so many steps, once the turn is over: `interval` seconds apart,
// or all in one go (0). `vui_test_resize_times`: how long each step took, the program's drawing in it.
void vui_test_live_resize(vui_window *w, double width, double height, int32_t steps, double interval);
const char *vui_test_resize_times(void);
// Tests: a stand-in for the input method. `vui_test_ime` puts it in place and gives it one more call
// to make: 0 mark, 1 insert, 2 unmark, 3 a command (-1: none), with `text` and the ranges selected,
// replaced and converted (from -1: none). It makes them at the next key, or at `vui_test_ime_run`.
// 4: the caret is put at the selected range, as a phone's input does; only the stand-in that all systems share
// (native/common/test.c) knows it, as no desktop's own input has such a call.
void vui_test_ime(vui_window *w, int32_t call, const char *text, int64_t from, int64_t to,
                  int64_t replace_from, int64_t replace_to, int64_t clause_from, int64_t clause_to);
void vui_test_ime_run(vui_window *w);
// What the view answers an input method, in words that live until the next call: the selection, the
// marked text and the text between two places; and the caret's rectangle in the content.
const char *vui_test_ime_state(vui_window *w, int64_t from, int64_t to);
const char *vui_test_ime_rect(vui_window *w);
// Tests: somebody listens to `w` from now on, or no longer. No real reader is looked at from the first call on, until the
// app ends, and none is ever switched on.
void vui_test_reader(vui_window *w, int32_t on);
// Tests: the whole tree as the system's own interface tells it, translated back into the words of packages/a11y's
// `Reader.text()`: the one list of expectations for all systems. And where each node is, as `Reader.boxes()`. And what was
// announced since the last call, a line each, "! " before the urgent. They live until the next call. A system that has no
// adapter yet gives NULL.
const char *vui_test_hears(vui_window *w);
const char *vui_test_hears_boxes(vui_window *w);
const char *vui_test_announced(vui_window *w);
// Tests: what the adapter told the system since the last call, a line each, as native/common/heard_tree.h's `heard_notice`
// writes them: `value slider "Volume"`, `focus button "Save"`. The one function that sends a notice writes its line, by the
// system's constant that it sends. The order in one update isn't promised, but that the focus comes last.
const char *vui_test_notices(vui_window *w);
// Tests: asks, through the system's own interface, as VUI_ASK has it. Gives 0 when the interface refuses.
int32_t vui_test_ask(vui_window *w, int64_t id, int32_t ask, int32_t which, double x, double y, const char *text);

#endif
