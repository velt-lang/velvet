// The title bar that the program drew (`vui_window_set_title_parts`): its captions move the window, its buttons do what
// they are for.
#include <math.h>
#include <stddef.h>

#include "../touch.h"
#include "linux.h"

static vui_window *held_in; // the part of the bar that is held down, in this window
static int32_t held;
static double held_x, held_y;
static int32_t last_over, last_down;
static vui_window *last_in;

static const linux_system *of(vui_window *w) { return (const linux_system *)w->on; }

static void say(vui_window *w, int32_t over, int32_t down) {
  if (over == VUI_CAPTION) over = VUI_BUTTON_NONE;
  if (last_in == w && over == last_over && down == last_down) return;
  if (last_in != w && !over) return;
  last_in = w;
  last_over = over;
  last_down = down;
  vui_event e = vui_event_of(w, VUI_TITLE_PART);
  e.a = over;
  e.b = down;
  vui_push(e);
  vui_wake(NULL);
}
void vui_bar_left(vui_window *w) {
  if (held_in == w) held_in = NULL;
  if (last_in == w) say(w, VUI_BUTTON_NONE, 0);
  last_in = NULL;
}
int vui_bar_pointer(vui_window *w, double x, double y) {
  if (!w->parts || w->locked) return 0;
  for (int i = 0; i < VUI_BUTTONS; i++) if (w->buttons[i]) return 0; // the program's own drag goes where it likes
  int32_t at = vui_part_at(w, x, y);
  if (held_in == w && held == VUI_CAPTION) {
    // Not at the press: the window manager takes the mouse then, and there would be no double click.
    if (fabs(x - held_x) + fabs(y - held_y) < 3) return 1;
    held_in = NULL;
    w->on->drag(w);
    return 1;
  }
  if (held_in == w) {
    say(w, at == held ? at : VUI_BUTTON_NONE, at == held);
    return 1;
  }
  say(w, at, 0);
  return at != VUI_BUTTON_NONE;
}
int vui_bar_button(vui_window *w, int32_t button, int down, double x, double y, int32_t clicks) {
  if (!w->parts || w->locked) return 0;
  int32_t at = vui_part_at(w, x, y);
  if (!down && held_in == w && button == 0) {
    held_in = NULL;
    say(w, at, 0);
    if (at != held) return 1;
    if (at == VUI_BUTTON_CLOSE) vui_told_close(w);
    if (at == VUI_BUTTON_MINIMISE) of(w)->minimise(w);
    if (at == VUI_BUTTON_MAXIMISE) of(w)->maximise(w, !w->maximised);
    return 1;
  }
  if (!down) return !w->buttons[button & (VUI_BUTTONS - 1)]; // the end of what the program was told of is told
  if (at == VUI_BUTTON_NONE) return 0;
  if (button != 0) return 1;
  held_in = w;
  held = at;
  held_x = x;
  held_y = y;
  if (at != VUI_CAPTION) say(w, at, 1);
  else if (clicks == 2) of(w)->maximise(w, !w->maximised);
  return 1;
}

// A finger does what the left button does. Another one beside it does nothing.
int vui_bar_touch(vui_window *w, int32_t what, double x, double y) {
  static double tapped = -1;
  if (what == VUI_TOUCH_BEGIN) {
    if (!w->parts || w->locked || vui_part_at(w, x, y) == VUI_BUTTON_NONE) return 0;
    if (held_in) return 1;
    int twice = vui_now() - tapped < 0.4;
    tapped = twice ? -1 : vui_now();
    return vui_bar_button(w, 0, 1, x, y, twice ? 2 : 1);
  }
  if (what == VUI_TOUCH_MOVE && held_in == w) vui_bar_pointer(w, x, y);
  if (what == VUI_TOUCH_END && held_in == w) vui_bar_button(w, 0, 0, x, y, 1);
  if (what == VUI_TOUCH_END || what == VUI_TOUCH_CANCEL) vui_bar_left(w);
  return 1;
}
