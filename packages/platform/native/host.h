// What a phone's system calls: the view of iOS or Android that shows the app owns it, and tells it all by these functions. The app
// never sees them; it has vui.h. What we ask of the system (the clipboard, links that go out, dialogs) are vui.h's functions, which
// native/ios and native/android bring.
//
// All belong to the process's first thread, and none waits for anything or starts a loop. Each tells the program, gives it its turn and
// Velt's tasks theirs, and comes back with what the view has to do next. That is done after it came back, not before.
//
// A call made while another one runs, as systems do when they are asked for something, is only put into the queue: no turn, and a `due`
// of 0. The view then calls `vui_host_turn`.
//
// `window`: 0 for the app's first. An iPad shows several, and so may Android; until the app can have them any other number is refused,
// with a line in the log, and changes nothing. Lengths are in points, from the window's top left corner; `time` is as `vui_now`, which
// is the system's own clock of input (CACurrentMediaTime, CLOCK_MONOTONIC).
#ifndef VUI_HOST_H
#define VUI_HOST_H

#include <stdint.h>

// What the view has to know after each call.
typedef struct {
  // So many seconds after the call came back `vui_host_turn` is to be called, at the latest. 0: soon, but not from within; below 0:
  // nothing is due. It counts while a window is SEEN or FRONT (`vui_host_front`).
  double due;
  int32_t wants; // as bits
} vui_next;
enum {
  VUI_WANTS_PICTURE = 1,  // `vui_host_picture` at the display's next refresh; none while this isn't there
  VUI_WANTS_KEYBOARD = 2, // it is to be on the screen
  VUI_WANTS_BACK = 4,     // "back" is the app's now. Without it the system does its own, which leaves the app
  VUI_WANTS_TEXT = 8,     // the app changed the text, the caret or the field since the last call: the system's input hears of it
  // The app is over by its own doing: it closed its last window, or left its loop. Nothing more is called. On Android the view goes, and the
  // process ends with it, so that the next start is a fresh one. No app of iOS may end itself: there the view leaves this be.
  VUI_WANTS_END = 16
};

// The app begins, once in a process and never again. A view that the system takes away, as an activity that is closed, is no end:
// the app lives on, and the next view finds it, tells its surface and goes on. `wake(context)` asks for `vui_host_turn` soon, on
// the first thread; it is called on any thread, also within a turn, and never waits.
vui_next vui_host_begin(void (*wake)(void *context), void *context);
// Which copy of the app was packed: the name that the packer wrote beside the program, which on a phone only the view can read. Before
// `vui_host_begin`, once; not at all where none was packed. The program asks for it with `vui_app_variant`. What is no name (1 to
// 64 letters of a to z and A to Z, digits, "-" and "_"; NULL too) is a packing error, which the program is told and the log has a
// line of; a second telling is let go. Nothing that comes from outside the packed app, as a link or what started it, is ever given
// here.
void vui_host_variant(const char *name);
// The system ends the app. It seldom says so, and may end the process at any moment without: nothing relies on this call, and what
// must be kept is kept when the app goes behind. Nothing is called after it.
void vui_host_end(void);
// Something is due, or `wake` was called.
vui_next vui_host_turn(void);

// The window's surface: there, of another size, with other edges, or gone (`surface` NULL). All in one call, so that a phone that
// is turned gives one layout. When it comes back a picture of the new size was drawn; and nothing uses a surface any more that is
// gone or was another before. `surface`: the CAMetalLayer, the ANativeWindow. The view holds it from before this call until after
// the one that takes it away. Pictures are drawn within `vui_host_picture` and this call alone, on the first thread, and between
// two calls nothing touches the surface. So it has no lock, and no other thread may draw on it. In pixels it is the nearest whole
// number of width * scale and height * scale. `edges`: what bars, the camera and round corners cover, top, right, bottom, left;
// never the keyboard. Gone and behind come in any order, and may come twice.
vui_next vui_host_surface(int32_t window, void *surface, double width, double height, double scale, const double edges[4]);
// The display is ready for a picture, seen at `time`; `interval`: how long one is shown. It is drawn when this comes back, also when
// none was asked for: where the system must have one at once.
vui_next vui_host_picture(int32_t window, double time, double interval);

// Fingers, as many as the system tells of at once, in the order it happened. One may be there several times: where it was between two
// pictures comes first. `id`: the system's own while it is down. `what`: a VUI_TOUCH_…; a CANCEL with an `id` below 0 is of all.
typedef struct {
  int64_t id;
  int32_t what;
  double x, y, width, time; // `width`: how wide it lies there, 0: not told
} vui_finger;
// `mods`: what is held on a real keyboard now, as with a key.
vui_next vui_host_fingers(int32_t window, const vui_finger *all, int32_t count, int32_t mods);

// A key of a real keyboard, as VUI_KEY has it: `action` 0 up, 1 down, 2 repeat; `code` is the system's own. `text`: what it types, or
// NULL. While something is typed into, what moves the caret or takes text away is `vui_host_edit`, and what types is `vui_host_text`.
vui_next vui_host_key(int32_t window, int32_t key, int32_t action, int32_t mods, int32_t code, const char *text);
// What the system's input does to the text. Places are UTF-16 units of the program's text with what is composed in it.
//   MARK: `text` is being composed, `from` to `to` of it selected, and `clause_from` to `clause_to` of it converted.
//   INSERT: `text` is typed. An empty one is told too: it takes away what it replaces, also where nothing is selected.
//   UNMARK: what is composed counts as typed.
//   SELECT: the caret goes to `to`, and `from` to `to` is selected: the program hears a VUI_SELECT. Not in a secret field.
// With MARK and INSERT the text from `replace_from` to `replace_to` gives way, -1: what is composed or else selected.
enum { VUI_TEXT_MARK = 0, VUI_TEXT_INSERT = 1, VUI_TEXT_UNMARK = 2, VUI_TEXT_SELECT = 3 };
typedef struct {
  int64_t from, to, replace_from, replace_to, clause_from, clause_to;
} vui_places;
vui_next vui_host_text(int32_t window, int32_t what, const char *text, const vui_places *at);
// A command of the system's menu, its gestures or the keyboard's return key: a VUI_EDIT_….
vui_next vui_host_edit(int32_t window, int32_t edit);
// The system's input takes away so much before and after what is selected: UTF-16 units, or with `points` not 0 whole code points.
// For a view that has no text to count in, as of a secret field: the places are found on the program's side, and half a letter is
// never left.
vui_next vui_host_delete(int32_t window, int64_t before, int64_t after, int32_t points);
// What the system asks and can't wait for: the field that is typed into, as the last call left it. A plain function of C that answers
// at once from a copy on this side, which takes in what the system types as it types it. It calls nobody: no Velt code runs in it.
// Good until the next call of the host; NULL: nothing is typed into. Asked for when the keyboard comes, and after a call that said
// VUI_WANTS_TEXT, which another kind of field says too. After another kind of field the view must ask before it types again: what
// `vui_host_text`, `vui_host_edit` and `vui_host_delete` bring before that was meant for the field before, and is let go without a
// word.
typedef struct {
  // What the program told of its text, with what is composed in it, and where in the whole text that begins. Of a secret field ""
  // and 0, always: what is typed there goes to the program and is kept nowhere on this side, so the system has nothing to ask
  // for, to learn or to suggest from. Deleting in one is `vui_host_edit` or `vui_host_delete` for that reason, never a place.
  const char *text;
  int64_t start;
  int64_t from, to;           // selected, in the whole text; in a secret field 0
  double x, y, width, height; // the caret, in points
  // A VUI_KIND_… and VUI_FIELD_… as bits (vui.h). The view gives the keyboard for it, and with VUI_FIELD_SECRET tells the system
  // that nothing of it is learnt.
  int32_t kind, flags;
} vui_host_field;
const vui_host_field *vui_host_field_now(int32_t window);

// The keyboard on the screen: how high it will stand from the window's bottom edge, 0: gone, and in how many seconds it gets
// there, 0: it is there. Told as it begins to move, where the system says so. While the phone is turned some systems tell several
// heights, or that it went and came: the view waits for the last word, and tells that one.
vui_next vui_host_keyboard(int32_t window, double height, double seconds);

// How much of the window the user has.
//   BEHIND: nothing of it is seen. When this comes back the program has written what it keeps, and the graphics card is given nothing more.
//     With all windows there the view calls no turn for a `due`, only when `wake` asks; once one is seen again `vui_host_turn` comes first.
//   SEEN: but it has not the user's input: a sheet of the system's lies over it, another app beside it has it, or it is on its way.
//   FRONT.
// iOS: background, inactive, active. Android: stopped, started, resumed with the window's focus.
enum { VUI_HOST_BEHIND = 0, VUI_HOST_SEEN = 1, VUI_HOST_FRONT = 2 };
vui_next vui_host_front(int32_t window, int32_t how);
// The user goes back: as VUI_BACK has it. An END alone is a whole one.
vui_next vui_host_back(int32_t window, int32_t what, double how_far, int32_t edge);
// An address opened the app, or came to it. Also before there is a window: 16 are kept.
vui_next vui_host_link(int32_t window, const char *url);
// The app's: there is little memory; the user's wishes changed (less motion, dark colours, their colour), which are then asked for.
vui_next vui_host_memory(void);
vui_next vui_host_wishes(void);

// The system's own, not ours: writes a line into its log, as a phone has no terminal. On any thread, also right before the process ends by a
// fault. Nothing that a user typed, nor a link, is ever in it.
void vui_host_fault(const char *line);
// The system's own too: ends the process at once, as one that failed, so that the system knows it for a crash and says so in its
// own way. After a fault of the app's that `vui_host_fault` wrote down; on any thread. It doesn't come back.
void vui_host_failed(void);

// What `vui_window_surface` gives on a phone: one that stays while the surfaces come and go. Its `surface` is the one there is, NULL:
// none; `number` is another with each. packages/gpu, which draws on it, has this struct too, sets `going` and `of`, and makes its own
// part anew when `number` is another. `going(of)` is called before a surface goes, and when
// the app goes behind, where the surface may stay: it sends what there is, and comes back when the card is done with it.
typedef struct {
  void *surface;
  int32_t number;
  void (*going)(void *of);
  void *of;
} vui_phone_surface;

#endif
