// Tests: input as Windows gives it, sent to the window's own procedure and never posted, so nothing reaches
// another app; and ghosts, windows that are never shown and only play the rest.
#include "win.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static int ghosts;
static vui_window *ghost_key; // the ghost that plays having the keyboard

// The pointer that ghosts play with: what was done to it, instead of doing it to the real one.
static struct {
  POINT at;
  int parted;
} played;
static void played_where(POINT *at) { *at = played.at; }
static void played_warp(POINT to) { played.at = to; }
static void played_part(vui_window *w, int from_the_mouse) {
  w->warped = from_the_mouse;
  played.parted = from_the_mouse;
}

int vui_ghosts(void) { return ghosts; }
void vui_test_ghosts(int32_t on) {
  if (on && !ghosts) {
    played.at = (POINT){7, 9};
    played.parted = 0;
    vui_the_pointer = (vui_pointer){played_where, played_warp, played_part};
  } else if (!on) {
    vui_the_pointer = vui_real_pointer;
    ghost_key = NULL;
  }
  ghosts = on;
}
void vui_ghost_focus(vui_window *w) {
  if (ghost_key == w) return;
  if (ghost_key) {
    ghost_key->key = 0;
    vui_keyboard(ghost_key);
  }
  ghost_key = w;
  w->key = 1;
  vui_keyboard(w);
}
void vui_ghost_closed(vui_window *w) {
  if (ghost_key == w) ghost_key = NULL;
}

// The scan code of one of the package's keys.
static int code_of(int32_t key) {
  for (int i = 1; i < VUI_CODES; i++) {
    if (vui_key_of(i) == key) return i;
  }
  return 0;
}
static LPARAM of_key(int code, int down) {
  return 1 | (LPARAM)(code & 0xFF) << 16 | (code & VUI_EXTENDED ? 1 << 24 : 0) | (down ? 0 : (LPARAM)3 << 30);
}

void vui_test_key(vui_window *w, int32_t key, const char *text, int32_t down, int32_t mods) {
  int code = code_of(key);
  vui_test_mods = mods;
  SendMessageW(w->hwnd, down ? WM_KEYDOWN : WM_KEYUP, 0, of_key(code, down));
  wchar_t s[256];
  int n = down && !(mods & (2 | 4 | 8)) ? MultiByteToWideChar(CP_UTF8, 0, text, -1, s, 256) : 0;
  for (int i = 0; i + 1 < n; i++) SendMessageW(w->hwnd, WM_CHAR, s[i], 1);
  vui_test_mods = -1;
}
void vui_test_modifier(vui_window *w, int32_t key, int32_t mods) {
  int code = code_of(key), kind = key >= 344 ? key - 344 : key - 340;
  int down = kind >= 0 && kind < 4 && (mods >> kind & 1) && !w->keys[code];
  vui_test_mods = mods;
  SendMessageW(w->hwnd, down ? WM_KEYDOWN : WM_KEYUP, kind == 0 ? VK_SHIFT : 0, of_key(code, down));
  vui_test_mods = -1;
}

static LPARAM place_of(vui_window *w, double x, double y) {
  return MAKELPARAM((int)lround(x * w->scale), (int)lround(y * w->scale));
}
void vui_test_mouse(vui_window *w, int32_t button, int32_t down, double x, double y) {
  vui_test_click(w, button, down, x, y, 0, 1);
}
void vui_test_click(vui_window *w, int32_t button, int32_t down, double x, double y, int32_t mods, int32_t clicks) {
  static const UINT downs[] = {WM_LBUTTONDOWN, WM_RBUTTONDOWN, WM_MBUTTONDOWN, WM_XBUTTONDOWN, WM_XBUTTONDOWN};
  static const UINT ups[] = {WM_LBUTTONUP, WM_RBUTTONUP, WM_MBUTTONUP, WM_XBUTTONUP, WM_XBUTTONUP};
  if (button < 0 || button >= VUI_BUTTONS) return;
  vui_test_mods = mods;
  vui_test_clicks = clicks;
  SendMessageW(w->hwnd, down ? downs[button] : ups[button], MAKEWPARAM(0, button == 4 ? XBUTTON2 : XBUTTON1),
               place_of(w, x, y));
  vui_test_mods = -1;
  vui_test_clicks = 0;
}
void vui_test_scroll(vui_window *w, double x, double y, double dx, double dy, int32_t phase) {
  // Not by a message: Windows has none that tells a phase (epic E13, task 4: the precision touchpad).
  int wheel = phase == VUI_PHASE_NONE;
  vui_event e = vui_event_of(w, VUI_SCROLL);
  e.a = !wheel;
  e.b = phase;
  e.x = dx * (wheel ? 16 : 1);
  e.y = dy * (wheel ? 16 : 1);
  e.z = vui_now();
  e.at_x = x;
  e.at_y = y;
  vui_push(e);
  vui_wake(NULL);
}
void vui_test_mouse_move(vui_window *w, double x, double y) {
  vui_test_mods = 0;
  w->last_x = w->last_y = INT32_MIN; // also to where it is already
  SendMessageW(w->hwnd, WM_MOUSEMOVE, 0, place_of(w, x, y));
  vui_test_mods = -1;
}
void vui_test_mouse_delta(vui_window *w, double x, double y, double raw_x, double raw_y) {
  if (w->warped) {
    // The tests give the way of the lock's own warp first, which only macOS reports.
    w->warped = 0;
    return;
  }
  vui_test_mods = 0;
  vui_mouse_delta(w, x, y, raw_x, raw_y);
  vui_test_mods = -1;
}

void vui_test_close(vui_window *w) { SendMessageW(w->hwnd, WM_CLOSE, 0, 0); }
void vui_test_quit(void) {
  for (vui_window *w = vui_front; w; w = w->next) vui_test_close(w);
}

void vui_test_minimise(vui_window *w, int32_t on) {
  w->minimised = on;
  vui_settle(w);
}
void vui_test_interrupt(vui_window *w, int32_t which, int32_t on) {
  if (which == 0) {
    vui_menu(on ? 1 : -1);
    return;
  }
  if (which == 1) w->covered = on;
  else if (which == 2) w->away = on;
  else if (!w->ghost) w->key = !on; // a ghost keeps what it plays
  vui_keyboard(w);
}

static char words[1024];
const char *vui_test_state(vui_window *w) {
  static const char *const looks[] = {"title and buttons", "buttons", "nothing"};
  int behind = 0;
  for (vui_window *o = w->next; o; o = o->next) behind += vui_on_screen(o);
  double main = vui_main_scale();
  snprintf(words, sizeof words,
           "minimum %gx%g; %s; in front of %d; dragged %d; changes %d; asked %d; pointer %s, %s, at %g,%g; frames %s",
           w->min_width, w->min_height, looks[w->title_bar], behind, w->dragged, w->changes, w->asked,
           played.parted ? "hidden" : "shown", played.parted ? "parted" : "with the mouse", played.at.x / main,
           played.at.y / main, w->resizing ? "with the resize" : "on their own");
  return words;
}

// The live resize that is played, by the window's handle: the program may close it in the middle.
static struct {
  HWND hwnd;
  double from_width, from_height, width, height;
  int steps, done, timed;
} live;
static char times[4096];

static vui_window *living(void) {
  for (vui_window *w = vui_front; w; w = w->next) {
    if (w->hwnd == live.hwnd) return w;
  }
  return NULL;
}
void vui_test_step(void) {
  if (living() && !live.done) SendMessageW(live.hwnd, WM_ENTERSIZEMOVE, 0, 0);
  do {
    vui_window *w = living();
    if (!w) break;
    double part = (double)++live.done / live.steps, began = vui_now();
    vui_window_set_size(w, live.from_width + (live.width - live.from_width) * part,
                        live.from_height + (live.height - live.from_height) * part);
    size_t n = strlen(times);
    snprintf(times + n, sizeof times - n, "%.3f ", (vui_now() - began) * 1000);
  } while (!live.timed && live.done < live.steps);
  if (!living() || live.done >= live.steps) {
    KillTimer(vui_hub, VUI_TIMER_STEP);
    if (living()) SendMessageW(live.hwnd, WM_EXITSIZEMOVE, 0, 0);
  }
}
void vui_test_live_resize(vui_window *w, double width, double height, int32_t steps, double interval) {
  live.hwnd = w->hwnd;
  live.from_width = vui_window_width(w);
  live.from_height = vui_window_height(w);
  live.width = width;
  live.height = height;
  live.steps = steps;
  live.done = 0;
  live.timed = interval > 0;
  times[0] = 0;
  // After the turn, from the loop.
  if (live.timed) SetTimer(vui_hub, VUI_TIMER_STEP, (UINT)(interval * 1000), NULL);
  else PostMessageW(vui_hub, VUI_STEPS, 0, 0);
}
const char *vui_test_resize_times(void) { return times; }
