// Windows, whichever window system shows them: their place, size limits, visibility, frames, full screen.
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "../phone.h"
#include "../touch.h"
#include "common.h"

vui_window *vui_windows;

vui_event vui_event_of(vui_window *w, int32_t kind) { return (vui_event){.kind = kind, .window = w}; }

static void unlink_window(vui_window *w) {
  for (vui_window **at = &vui_windows; *at; at = &(*at)->next) {
    if (*at != w) continue;
    *at = w->next;
    return;
  }
}
static void to_front(vui_window *w) {
  unlink_window(w);
  w->next = vui_windows;
  vui_windows = w;
}

// Its size and place are its own: what it goes back to.
static int32_t own(const vui_window *w) { return !(w->elsewhere || w->maximised || w->full || w->changing); }
static void push_size(vui_window *w) {
  vui_event e = vui_event_of(w, VUI_RESIZE);
  e.a = own(w);
  e.x = w->width;
  e.y = w->height;
  e.z = w->scale;
  vui_push(e);
}
void vui_told_size_again(vui_window *w) {
  push_size(w);
  vui_wake(NULL);
}
void vui_told_size(vui_window *w, double width, double height, double scale) {
  if (width == w->width && height == w->height && scale == w->scale) return;
  w->width = width;
  w->height = height;
  w->scale = scale;
  push_size(w);
  vui_os_heard(w, VUI_HEARD_PLACE);
  if (w->resizing) vui_turn_now(); // the new edge shows once this returns: draw first
  else vui_wake(NULL);
}
void vui_told_place(vui_window *w, double x, double y) {
  if (x == w->x && y == w->y) return;
  w->x = x;
  w->y = y;
  vui_event e = vui_event_of(w, VUI_MOVE);
  e.a = own(w);
  e.x = x;
  e.y = y;
  vui_push(e);
  vui_os_heard(w, VUI_HEARD_PLACE);
  vui_wake(NULL);
}
static void closes(vui_window *w, int32_t lost) {
  vui_event e = vui_event_of(w, VUI_CLOSE);
  e.a = lost;
  vui_push(e);
  vui_wake(NULL);
}
void vui_told_close(vui_window *w) { closes(w, 0); }
void vui_told_lost(vui_window *w) { closes(w, 1); }

static char *copy(const char *s) {
  size_t n = strlen(s) + 1;
  return memcpy(malloc(n), s, n);
}

vui_window *vui_window_open(const char *title, double x, double y, double width, double height,
                            int32_t title_bar, int32_t flags) {
  const vui_system *on = vui_system_now();
  vui_window *w = on ? calloc(1, sizeof *w) : NULL;
  if (!w) return NULL;
  static int64_t windows;
  *w = (vui_window){.on = on, .number = ++windows, .title = copy(title), .cursor = "default", .scale = 1, .width = width,
                    .height = height, .title_bar = title_bar, .solids = -1,
                    .wanted = title_bar == 2 ? flags : flags & ~VUI_WINDOW_CLEAR};
  w->x = x;
  w->y = y;
  vui_window **last = &vui_windows;
  while (*last) last = &(*last)->next;
  *last = w;
  if (!on->open(w)) {
    unlink_window(w);
    free(w->title);
    free(w);
    return NULL;
  }
  // Where the system put it, or nowhere that it tells.
  if (isnan(w->x)) w->x = 0;
  if (isnan(w->y)) w->y = 0;
  push_size(w);
  vui_pads_greet(w);
  vui_os_heard(w, VUI_HEARD_OPENED);
  vui_wake(NULL);
  return w;
}
void vui_window_close(vui_window *w) {
  vui_os_heard(w, VUI_HEARD_CLOSED);
  vui_input_closed(w);
  vui_never(w);
  vui_clipboard_closed(w);
  w->on->close(w);
  unlink_window(w);
  vui_forget(w);
  vui_ime_closed(w);
  free(w->parts);
  free(w->solid);
  free(w->title);
  free(w);
}

void vui_window_set_title(vui_window *w, const char *title) {
  free(w->title);
  w->title = copy(title);
  w->on->title(w);
  vui_os_heard(w, VUI_HEARD_TITLE);
}
void vui_window_set_size(vui_window *w, double width, double height) {
  w->on->size(w, fmax(width, w->min_width), fmax(height, w->min_height));
}
void vui_window_set_min_size(vui_window *w, double width, double height) {
  w->min_width = width;
  w->min_height = height;
  w->on->limits(w);
  if (w->width < width || w->height < height) vui_window_set_size(w, w->width, w->height);
}
double vui_window_x(vui_window *w) { return w->x; }
double vui_window_y(vui_window *w) { return w->y; }
double vui_window_width(vui_window *w) { return w->width; }
double vui_window_height(vui_window *w) { return w->height; }
double vui_window_scale(vui_window *w) { return w->scale; }
int32_t vui_window_visible(vui_window *w) { return w->visible && !w->minimised && !vui_is_paused(w); }
// (A ghost's surface asks whether it is seen; a real window's never is paused but by the phone that it plays.)
void vui_os_paused(vui_window *w) { if (w->on == &vui_ghosts) w->on->show(w, w->visible); }
int32_t vui_window_resizing(vui_window *w) { return w->resizing; }
void *vui_window_surface(vui_window *w) { return w->on->surface(w); }
void vui_window_set_position(vui_window *w, double x, double y) { w->on->place(w, x, y); }
void vui_window_set_maximised(vui_window *w, int32_t on) {
  w->want_max = !!on;
  if (w->visible && w->on->maximise && w->maximised != w->want_max) w->on->maximise(w, w->want_max);
}
void vui_frame_around(int32_t title_bar, double sides[4]) {
  const vui_system *on = vui_system_now();
  sides[0] = sides[1] = sides[2] = sides[3] = 0;
  if (on && on->around) on->around(title_bar, sides);
}
int32_t vui_screens(vui_screen *all, int32_t most) {
  const vui_system *on = vui_system_now();
  return on && on->screens ? on->screens(all, most) : 0;
}

static void settle(vui_window *w);
// It may be seen again. (Where the display's own frame is still to come, as Wayland's, that is the one.)
static void in_sight(vui_window *w) {
  if (w->unseen && vui_window_visible(w)) w->on->frame(w);
}
static void show(vui_window *w, int visible) {
  w->visible = visible;
  if (!visible) vui_touch_cancel(w);
  w->on->show(w, visible);
  in_sight(w);
  vui_os_heard(w, VUI_HEARD_SHOWN);
}
void vui_window_set_visible(vui_window *w, int32_t visible) {
  w->hide = !visible;
  if (visible) {
    to_front(w);
    w->minimised = 0;
    show(w, 1);
  } else if (w->full || w->changing) {
    w->want_full = 0; // out of full screen first
  } else {
    show(w, 0);
  }
  settle(w);
}
void vui_window_minimise(vui_window *w) {
  if (vui_window_visible(w) && w->on->minimise) w->on->minimise(w);
}
void vui_window_focus(vui_window *w) {
  vui_window_set_visible(w, 1);
  w->asked++;
  w->on->focus(w);
}

// Full screen takes the system a while: what is wanted is kept, and seen to once it is done.
static void settle(vui_window *w) {
  if (w->changing) return;
  if (w->hide && !w->full) {
    if (w->visible) show(w, 0);
  } else if (w->want_full != w->full && vui_window_visible(w)) {
    w->changing = 1;
    w->changes++;
    w->on->full(w, w->want_full);
  }
}
void vui_window_set_full_screen(vui_window *w, int32_t on) {
  w->want_full = !!on;
  settle(w);
}
void vui_told_full(vui_window *w, int on) {
  int asked = w->changing;
  w->changing = 0;
  // The user's doing; or it failed, and asking again would fail again.
  if (!asked || on == w->full) w->want_full = on;
  if (on != w->full) {
    w->full = on;
    vui_event e = vui_event_of(w, VUI_FULL_SCREEN);
    e.a = on;
    vui_push(e);
    vui_wake(NULL);
  }
  settle(w);
}

void vui_told_minimised(vui_window *w, int on) {
  w->minimised = on;
  if (on) vui_touch_cancel(w);
  in_sight(w);
  vui_os_heard(w, VUI_HEARD_SHOWN);
  settle(w); // full screen may have been asked for meanwhile
}

// The system is silent while the window is hidden or the display is off. A program that keeps itself up to
// date by frames would stand still, so one that is this late (s) comes without it.
static const double LATE = 0.25;
static void frame(vui_window *w, double time, double interval, int unseen) {
  w->frame_asked = 0;
  w->unseen = unseen;
  vui_event e = vui_event_of(w, VUI_FRAME);
  e.x = time;
  e.y = interval;
  vui_push(e);
  vui_turn_now();
}
static void late(vui_window *w, int32_t n) {
  (void)n;
  double left = w->asked_at + LATE - vui_now();
  w->watched = 0;
  if (!w->frame_asked) return;
  if (left > 0.001) {
    // The one it watched came, and another was asked for since.
    w->watched = 1;
    vui_after(left, w, late, 0);
  } else {
    frame(w, vui_now(), LATE, 1);
  }
}
void vui_window_request_frame(vui_window *w) {
  if (w->frame_asked) return;
  w->frame_asked = 1;
  w->asked_at = vui_now();
  w->on->frame(w);
  if (w->watched || w->on->paced) return;
  w->watched = 1;
  vui_after(LATE, w, late, 0);
}
void vui_told_frame(vui_window *w, double time, double interval) {
  if (w->frame_asked || w->unseen) frame(w, time, interval, 0);
}

void vui_window_set_cursor(vui_window *w, const char *name) {
  // Kept as one of our own words: `name` is the caller's.
  static const char *const names[] = {"pointer", "text", "crosshair", "grab", "grabbing", "ew-resize", "ns-resize",
                                      "nwse-resize", "nesw-resize", "not-allowed", "copy", "context-menu"};
  w->cursor = "default";
  for (size_t i = 0; i < sizeof names / sizeof *names; i++) if (!strcmp(name, names[i])) w->cursor = names[i];
  w->on->cursor(w);
}
void vui_window_drag(vui_window *w) {
  if (!w->buttons[0] && !vui_touching(w)) return;
  w->dragged++;
  w->on->drag(w);
}
void vui_window_set_title_parts(vui_window *w, const double *buttons, const double *captions, int32_t count) {
  size_t of_buttons = 12 * sizeof *w->parts, of_captions = 4 * (size_t)count * sizeof *w->parts;
  free(w->parts);
  w->parts = malloc(of_buttons + of_captions);
  memcpy(w->parts, buttons, of_buttons);
  if (count) memcpy(w->parts + 12, captions, of_captions);
  w->captions = count;
  w->on->parts(w);
}
int32_t vui_window_flags(vui_window *w) { return w->flags; }
void vui_told_flags(vui_window *w, int32_t flags) {
  int32_t changed = w->flags ^ flags;
  w->flags = flags;
  if (!(changed & VUI_WINDOW_CLEAR)) return;
  vui_event e = vui_event_of(w, VUI_WINDOW_FLAGS);
  e.a = flags;
  vui_push(e);
  vui_wake(NULL);
}
int32_t vui_window_set_on_top(vui_window *w, int32_t on) {
  int is = w->on->top && w->on->top(w, !!on);
  w->flags = is ? w->flags | VUI_WINDOW_ON_TOP : w->flags & ~VUI_WINDOW_ON_TOP;
  return is;
}
void vui_window_set_solid(vui_window *w, const double *parts, int32_t count) {
  if (!(w->wanted & VUI_WINDOW_CLEAR)) return;
  size_t of_parts = count > 0 ? 4 * (size_t)count * sizeof *w->solid : 0;
  free(w->solid);
  w->solid = of_parts ? memcpy(malloc(of_parts), parts, of_parts) : NULL;
  w->solids = count < 0 ? -1 : count;
  if (w->on->solid) w->on->solid(w);
}
static void drop(vui_window *w, int32_t what, double x, double y, char *paths) {
  vui_event e = vui_event_of(w, VUI_DROP);
  e.b = what;
  e.x = w->drop_x = x;
  e.y = w->drop_y = y;
  e.text = paths;
  w->dropping = what == VUI_DROP_OVER;
  vui_push(e);
  vui_wake(NULL);
}
void vui_window_take_files(vui_window *w, int32_t on) {
  if (w->takes_files == !!on) return;
  w->takes_files = !!on;
  if (!on && w->dropping) drop(w, VUI_DROP_LEAVE, w->drop_x, w->drop_y, NULL);
  if (w->on->files) w->on->files(w);
}
int vui_told_drop(vui_window *w, int32_t what, double x, double y, const char *paths) {
  int takes = w->takes_files && what != VUI_DROP_LEAVE && vui_solid_at(w, x, y);
  if (takes && what == VUI_DROP_FILES && paths && *paths) {
    drop(w, what, x, y, copy(paths));
  } else if (takes && what == VUI_DROP_OVER) {
    if (!w->dropping || x != w->drop_x || y != w->drop_y) drop(w, what, x, y, NULL);
  } else {
    takes = 0;
    if (w->dropping) drop(w, VUI_DROP_LEAVE, w->drop_x, w->drop_y, NULL);
  }
  return takes;
}
int vui_solid_at(vui_window *w, double x, double y) {
  for (int32_t i = 0; i < w->solids; i++) {
    const double *p = w->solid + 4 * i;
    if (x >= p[0] && y >= p[1] && x < p[0] + p[2] && y < p[1] + p[3]) return 1;
  }
  return w->solids < 0;
}
int32_t vui_part_at(vui_window *w, double x, double y) {
  for (int32_t i = 0; w->parts && i < 3 + w->captions; i++) {
    const double *p = w->parts + 4 * i;
    if (x >= p[0] && y >= p[1] && x < p[0] + p[2] && y < p[1] + p[3]) return i < 3 ? i + 1 : VUI_CAPTION;
  }
  return VUI_BUTTON_NONE;
}
void vui_told_maximised(vui_window *w, int on) {
  if (w->maximised == !!on) return;
  w->maximised = w->want_max = !!on;
  vui_event e = vui_event_of(w, VUI_MAXIMISED);
  e.a = w->maximised;
  vui_push(e);
  vui_wake(NULL);
}
