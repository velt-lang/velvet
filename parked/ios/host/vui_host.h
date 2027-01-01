// What a system's view calls: a draft that stands in for packages/platform/native/host.h until that is there, and then goes. The same for iOS and
// Android. Every call is on the app's first thread, none waits and none starts a loop: each runs the app's turn and comes back. One
// that is made while another still runs only queues what it tells; `due` is 0 then.
//
// Lengths are in points from the view's top left corner, times as `vui_now`, text is UTF-8, places in it are UTF-16 units of the whole text.
// `window`: 0 for the first one. Only that one has to work yet.
#ifndef VUI_HOST_H
#define VUI_HOST_H

#include <stdint.h>

// `due`: seconds to the next `vui_host_turn`, 0: soon, below 0: none. `wants`, for the window of the call:
enum {
  VUI_WANTS_PICTURE = 1,  // at the display's next refresh
  VUI_WANTS_KEYBOARD = 2, // a field has the focus: show the keyboard
  VUI_WANTS_BACK = 4,     // the app takes the user's "back" (Android)
  VUI_WANTS_TEXT = 8      // what `vui_host_field_now` gives is another than after the call before
};
typedef struct {
  double due;
  int32_t wants;
} vui_next;
typedef struct {
  int64_t from, to;
} vui_span; // from < 0: none

vui_next vui_host_begin(void (*wake)(void *), void *context); // `wake`, from any thread: call `vui_host_turn` soon
void vui_host_end(void);                                     // iOS says so seldom or never: nothing may hang on it
vui_next vui_host_turn(void);
vui_next vui_host_memory(void);
vui_next vui_host_wishes(void); // less motion, dark or the accent changed

// There is something to draw on, or it has another size or other covered edges (top, right, bottom, left). `surface`: a CAMetalLayer, an
// ANativeWindow; NULL: gone, and nothing uses it once this returns. Of a new size the app has drawn when this returns.
vui_next vui_host_surface(int32_t window, void *surface, double width, double height, double scale, const double edges[4]);
vui_next vui_host_picture(int32_t window, double time, double interval);

typedef struct {
  int64_t id; // the finger's own, until it is lifted
  int32_t what; // a VUI_TOUCH_…
  double x, y, width, time;
} vui_finger;
vui_next vui_host_fingers(int32_t window, const vui_finger *all, int32_t n, int32_t mods); // one may be there more than once, oldest first

vui_next vui_host_key(int32_t window, int32_t key, int32_t action, int32_t mods, int32_t code, const char *text);
// INSERT: `text` in place of `replace`, or else of what is composed or selected; empty: that goes. MARK: the same, but it isn't settled yet; `selected`
// and `clause` count in it. UNMARK: what is composed counts as typed. SELECT: `selected`, in the whole text.
enum { VUI_TEXT_MARK = 0, VUI_TEXT_INSERT = 1, VUI_TEXT_UNMARK = 2, VUI_TEXT_SELECT = 3 };
vui_next vui_host_text(int32_t window, int32_t what, const char *text, vui_span selected, vui_span clause, vui_span replace);
vui_next vui_host_edit(int32_t window, int32_t edit); // a VUI_EDIT_…

vui_next vui_host_keyboard(int32_t window, double height, double seconds); // from the window's bottom edge, covered edge and all
enum { VUI_FRONT_BEHIND = 0, VUI_FRONT_SEEN = 1, VUI_FRONT_INPUT = 2 };
vui_next vui_host_front(int32_t window, int32_t how); // BEHIND returns when nothing is given to the graphics card any more
vui_next vui_host_link(int32_t window, const char *url);

// The field with the focus, as the last turn left it. Good until the next call of this header. NULL: none has it.
enum { VUI_FIELD_TEXT = 0, VUI_FIELD_MAIL = 1, VUI_FIELD_URL = 2, VUI_FIELD_NUMBER = 3, VUI_FIELD_PHONE = 4, VUI_FIELD_SEARCH = 5 };
typedef struct {
  const char *text;
  int64_t start; // where in the whole text `text` begins
  vui_span selected;
  double x, y, width, height; // the caret
  int32_t kind, secret, lines; // `lines`: the return key makes one
} vui_host_field;
const vui_host_field *vui_host_field_now(int32_t window);

#endif
