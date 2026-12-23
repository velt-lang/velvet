// Fingers on a touch screen on X11: XInput 2.2. The server makes a mouse of a finger only for a window that hasn't asked
// for its touches.
#include <X11/extensions/XInput2.h>

#include "../touch.h"
#include "x11.h"

static double scale = 1;
static int (*choose)(Display *, Window, XIEventMask *, int);
// The fingers that are down: on whose title bar or in which content, and where on the screen, in pixels.
enum { FINGERS = 16 };
static struct {
  int id;
  vui_window *w; // NULL: this place is free
  int bar, x, y;
} fingers[FINGERS];

void vui_x11_touch_start(double pixels_a_point, int (*select)(Display *, Window, XIEventMask *, int)) {
  scale = pixels_a_point;
  choose = select;
}
void vui_x11_touch_opened(Display *display, Window window) {
  if (!choose) return;
  unsigned char bits[XIMaskLen(XI_TouchEnd)] = {0};
  XISetMask(bits, XI_TouchBegin);
  XISetMask(bits, XI_TouchUpdate);
  XISetMask(bits, XI_TouchEnd);
  XIEventMask m = {.deviceid = XIAllMasterDevices, .mask_len = sizeof bits, .mask = bits};
  choose(display, window, &m, 1);
}
void vui_x11_touch_closed(vui_window *w) {
  for (int i = 0; i < FINGERS; i++) if (fingers[i].w == w) fingers[i].w = NULL;
}
int vui_x11_touch_at(vui_window *w, int *x, int *y) {
  for (int i = 0; i < FINGERS; i++) {
    if (fingers[i].w != w) continue;
    *x = fingers[i].x;
    *y = fingers[i].y;
    return 1;
  }
  return 0;
}

void vui_x11_touch(vui_window *w, const XIDeviceEvent *e, int32_t mods) {
  int32_t what = e->evtype == XI_TouchBegin ? VUI_TOUCH_BEGIN : e->evtype == XI_TouchEnd ? VUI_TOUCH_END : VUI_TOUCH_MOVE;
  double x = e->event_x / scale, y = e->event_y / scale;
  int i = 0;
  while (i < FINGERS && !(fingers[i].w && fingers[i].id == e->detail)) i++;
  if (i == FINGERS && what == VUI_TOUCH_BEGIN) {
    for (i = 0; i < FINGERS && fingers[i].w; i++) {
    }
  }
  if (i == FINGERS) return;
  fingers[i].x = (int)e->root_x;
  fingers[i].y = (int)e->root_y;
  if (what == VUI_TOUCH_BEGIN) {
    fingers[i].id = e->detail;
    fingers[i].w = w;
    fingers[i].bar = vui_bar_touch(w, i, what, x, y);
  } else if (fingers[i].bar) {
    vui_bar_touch(fingers[i].w, i, what, x, y);
  }
  if (!fingers[i].bar) vui_told_touch(fingers[i].w, e->detail, what, x, y, 0, mods);
  if (what == VUI_TOUCH_END) fingers[i].w = NULL;
}
