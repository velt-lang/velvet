// The platform layer's C API: the same functions on every OS (native/mac today). Input is queued
// here by the OS's callbacks and read by the Velt side, so no Velt code runs inside them except
// the turn (`vui_run`'s callback), which runs the executor and the program's handlers.
//
// Every function belongs to the process's first thread, except `vui_wake`.
#ifndef VUI_H
#define VUI_H

#include <stdint.h>

typedef struct vui_window vui_window;

// What an event is (`kind`), and what its fields hold. Positions and sizes are in points, from
// the content's top left corner.
enum {
  VUI_NONE = 0,
  VUI_KEY = 1,          // a: key (GLFW's codes), b: 0 up, 1 down, 2 repeat, c: mods, d: OS key code
  VUI_TEXT = 2,         // a: a code point typed
  VUI_MOUSE_MOVE = 3,   // x, y; c: mods
  VUI_MOUSE_BUTTON = 4, // a: button, b: 0 up, 1 down, c: mods, d: click count; x, y: where
  VUI_SCROLL = 5,       // x, y: the offsets in points; a: 1 when precise (a trackpad); c: mods
  VUI_RESIZE = 6,       // x, y: the new size; z: the scale (pixels per point)
  VUI_FOCUS = 7,        // a: 1 gained, 0 lost
  VUI_CLOSE = 8,        // the close button: the program decides
  VUI_FRAME = 9,        // the display is ready for a frame asked for; x: its time, y: the interval (s)
  VUI_MOUSE_LEAVE = 10  // the pointer left the content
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
  vui_window *window;
} vui_event;

// The app: `vui_begin` gives 1 when one already runs (one per process).
int32_t vui_begin(void);
void vui_end(void);
// Runs the OS's loop until `vui_stop`. `turn(context)` is called whenever there is input or
// `vui_wake` was called, also while the OS tracks a live resize or an open menu.
typedef void (*vui_turn)(void *context);
void vui_run(vui_turn turn, void *context);
void vui_stop(void);
// Makes the loop call `turn` soon: safe on any thread (ForeignLoopWake.callback's shape).
void vui_wake(void *context);
void *vui_wake_fn(void);

vui_window *vui_window_open(const char *title, double width, double height, int32_t visible);
void vui_window_close(vui_window *w);
void vui_window_set_title(vui_window *w, const char *title);
void vui_window_set_size(vui_window *w, double width, double height);
double vui_window_width(vui_window *w);
double vui_window_height(vui_window *w);
double vui_window_scale(vui_window *w);
// Asks for one VUI_FRAME event at the display's next refresh; asking again before it does nothing.
void vui_window_request_frame(vui_window *w);
// What a GPU surface is made from: the CAMetalLayer on macOS.
void *vui_window_surface(vui_window *w);
// 1 while the user drags the window's edge: frames must then reach the screen with the resize.
int32_t vui_window_resizing(vui_window *w);

// The queue. The oldest event, taken off it (VUI_NONE: empty). A full queue drops new events
// (counted), except a close.
vui_event vui_next_event(void);
int64_t vui_dropped(void);
void vui_push(vui_event e);

// Tests: input given to the window as the OS gives it (an NSEvent sent to the window).
void vui_test_key(vui_window *w, int32_t os_key, const char *text, int32_t down);
void vui_test_mouse(vui_window *w, int32_t button, int32_t down, double x, double y);
void vui_test_close(vui_window *w);

#endif
