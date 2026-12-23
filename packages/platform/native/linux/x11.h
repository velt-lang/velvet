// What x11.c and x11_text.c share.
#ifndef VUI_LINUX_X11_H
#define VUI_LINUX_X11_H

#include <X11/Xlib.h>
#include <X11/extensions/XInput2.h>

#include "linux.h"

// A window's part in text input; zero but for `window`.
struct vui_x11_text {
  Window window;
  XIC context;
  int on;    // it has the input method's ear
  XPoint at; // where the caret was told to be
};
struct vui_x11_text *vui_x11_text_of(vui_window *w); // x11.c's; NULL for a window of another system
void vui_utf8(uint32_t c, char *into);               // one character, and the end

void vui_x11_text_start(Display *d, double scale);
void vui_x11_text(vui_window *w); // its text input changed
void vui_x11_text_focus(vui_window *w, int has);
void vui_x11_text_closed(vui_window *w);
int vui_x11_text_takes(XEvent *e, vui_window *w); // 1: the event was the input method's. Every event goes by it.
// What a key types with a text input; 0: there is none, 2: no key, and the text was told.
int vui_x11_text_typed(vui_window *w, XKeyEvent *e, char *text, int room);
void vui_x11_text_tell(void); // once no event waits: what is composed now

// x11_clip.c
void vui_x11_clip_start(Display *d, Window root);
void vui_x11_clip_input(Time t); // when the user last pressed something
void vui_x11_clip_set(const char *text);
void vui_x11_clip_ask(vui_window *w);
void vui_x11_clip_over(void);
int vui_x11_clip_event(XEvent *e); // 1: it was the clipboard's

// x11_touch.c
// `select`: XISelectEvents, or NULL where the server knows no touches.
void vui_x11_touch_start(double scale, int (*select)(Display *, Window, XIEventMask *, int));
void vui_x11_touch_opened(Display *d, Window window);
void vui_x11_touch_closed(vui_window *w);
void vui_x11_touch(vui_window *w, const XIDeviceEvent *e, int32_t mods);
int vui_x11_touch_at(vui_window *w, int *x, int *y); // 1: a finger is down in it, there on the screen in pixels

// x11_screens.c
void vui_x11_screens_start(Display *d, Window root);
int vui_x11_screens_event(XEvent *e); // 1: it was of the screens
// Seconds between two frames of what shows there, in the root's pixels.
double vui_x11_interval(int left, int top, int wide, int high);

#endif
