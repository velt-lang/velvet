// What is held down, the pointer lock, and which window has the keyboard. A game acts on what is held: a
// release that never comes leaves its player running, so each press told is let go here at the latest when
// the keyboard goes elsewhere.
#include <stddef.h>

#include "../touch.h"
#include "common.h"

static vui_window *keyed;
static int menus;
vui_window *vui_keyed(void) { return keyed; }
void vui_input_begin(void) { menus = 0; }

static uint32_t prints[VUI_KEYS][2]; // of each key, as `vui_key_prints` said last
void vui_key_prints(int32_t code, uint32_t alone, uint32_t shifted) {
  if (code < 0 || code >= VUI_KEYS) return;
  prints[code][0] = alone > 0x20 && alone != 0x7F ? alone : 0; // Enter types something, and prints nothing
  prints[code][1] = shifted > 0x20 && shifted != 0x7F ? shifted : 0;
}

static void push_key(vui_window *w, int32_t code, int32_t action, int32_t mods) {
  vui_event e = vui_event_of(w, VUI_KEY);
  e.a = vui_key_of(code);
  e.b = action;
  e.c = mods;
  e.d = code;
  e.x = prints[code][0];
  e.y = prints[code][1];
  vui_push(e);
}
static void button_up(vui_window *w, int32_t button) {
  w->buttons[button] = 0;
  vui_event e = vui_event_of(w, VUI_MOUSE_BUTTON);
  e.z = vui_now();
  e.a = button;
  e.x = w->pointer_x;
  e.y = w->pointer_y;
  vui_push(e);
}
static void buttons_up(vui_window *w) {
  for (int32_t i = 0; i < VUI_BUTTONS; i++) if (w->buttons[i]) button_up(w, i);
}

int vui_has_input(const vui_window *w) { return !w->covered && !w->away && !menus; }
void vui_keyboard(vui_window *w) {
  if (!vui_has_input(w)) vui_touch_cancel(w);
  int has = w->key && vui_has_input(w);
  if (has == w->focused) return;
  w->focused = has;
  if (has) {
    keyed = w;
  } else {
    // Whatever goes up from now on, another app may be told of it and not we.
    vui_window_lock_pointer(w, 0);
    for (int32_t i = 0; i < VUI_KEYS; i++) {
      if (!w->keys[i]) continue;
      w->keys[i] = 0;
      push_key(w, i, 0, 0);
    }
    // A button that is really down stays the window's until it is up: both systems see to that. A ghost's
    // never is, and a menu keeps the release.
    if (w->on == &vui_ghosts || w->key) buttons_up(w);
    if (keyed == w) {
      vui_pads_silent();
      keyed = NULL;
    }
  }
  vui_event e = vui_event_of(w, VUI_FOCUS);
  e.a = has;
  vui_push(e);
  vui_os_heard(w, VUI_HEARD_FOCUS);
  if (has) vui_pads_tell();
  vui_wake(NULL);
}
void vui_told_keyboard(vui_window *w, int has) {
  w->key = has;
  vui_keyboard(w);
}
void vui_menu(int on) {
  menus += on ? 1 : menus > 0 ? -1 : 0;
  // Who loses the keyboard is told before who gets it.
  for (vui_window *w = vui_windows; w; w = w->next) vui_keyboard(w);
}
void vui_input_closed(vui_window *w) {
  vui_window_lock_pointer(w, 0);
  vui_touch_forget(w);
  if (keyed != w) return;
  keyed = NULL;
  vui_pads_silent();
}

// Control characters are left out.
void vui_told_text(vui_window *w, const char *text) {
  if (text && vui_ime_on(w)) {
    // In one piece, as an input method's.
    if ((uint8_t)text[0] >= 0x20 && text[0] != 0x7F) vui_told_insert(w, text, (vui_span){-1, -1});
    return;
  }
  for (const uint8_t *s = (const uint8_t *)text; s && *s;) {
    int more = *s < 0x80 ? 0 : *s < 0xE0 ? 1 : *s < 0xF0 ? 2 : 3;
    int32_t c = more ? *s & (0x3F >> more) : *s;
    for (s++; more && *s; more--) c = c << 6 | (*s++ & 0x3F);
    if (c < 0x20 || c == 0x7F) continue;
    vui_event e = vui_event_of(w, VUI_TEXT);
    e.a = c;
    vui_push(e);
  }
  vui_wake(NULL);
}
int32_t vui_told_key_only(vui_window *w, int32_t code, int32_t action, int32_t mods) {
  if (code < 0 || code >= VUI_KEYS || (!action && !w->keys[code])) return -1;
  w->keys[code] = action != 0;
  // A modifier's own event has it as it is after it; the systems tell that a little later.
  int32_t key = vui_key_of(code);
  if (key >= 340 && key <= 347) {
    int32_t kind = (key - 340) % 4, other = vui_code_of(key < 344 ? key + 4 : key - 4);
    mods = action || (other >= 0 && w->keys[other]) ? mods | 1 << kind : mods & ~(1 << kind);
  }
  push_key(w, code, action, mods);
  vui_wake(NULL);
  return mods;
}
void vui_told_key(vui_window *w, int32_t code, int32_t action, int32_t mods, const char *text) {
  mods = vui_told_key_only(w, code, action, mods);
  if (mods < 0) return;
  int32_t means = action && vui_ime_on(w) ? vui_edit_of(vui_key_of(code), mods, text) : 0;
  if (means) {
    vui_event e = vui_event_of(w, VUI_EDIT);
    e.a = means;
    vui_push(e);
  }
  if (action && !(mods & VUI_SHORTCUT)) vui_told_text(w, text); // shortcuts type nothing
  vui_wake(NULL);
}

void vui_told_button(vui_window *w, int32_t button, int32_t down, double x, double y, int32_t mods, int32_t clicks) {
  if (button < 0 || button >= VUI_BUTTONS || (!down && !w->buttons[button])) return;
  w->buttons[button] = !!down;
  w->pointer_x = x;
  w->pointer_y = y;
  vui_event e = vui_event_of(w, VUI_MOUSE_BUTTON);
  e.z = vui_now();
  e.a = button;
  e.b = !!down;
  e.c = mods;
  e.d = clicks;
  e.x = x;
  e.y = y;
  vui_push(e);
  vui_wake(NULL);
}

void vui_told_pointer(vui_window *w, double x, double y, int32_t mods, int none_down) {
  w->pointer_x = x;
  w->pointer_y = y;
  if (none_down) buttons_up(w); // a release went elsewhere (the window was dragged by it)
  if (w->locked) return;
  vui_event e = vui_event_of(w, VUI_MOUSE_MOVE);
  e.z = vui_now();
  e.c = mods;
  e.x = x;
  e.y = y;
  vui_push(e);
  vui_wake(NULL);
}
void vui_told_pointer_left(vui_window *w) {
  vui_push(vui_event_of(w, VUI_MOUSE_LEAVE));
  vui_wake(NULL);
}
void vui_told_delta(vui_window *w, double x, double y, double raw_x, double raw_y, int32_t mods) {
  if (!w->locked) return;
  int raw = raw_x != 0 || raw_y != 0; // a device that measures nothing itself gets the other
  vui_event e = vui_event_of(w, VUI_MOUSE_DELTA);
  e.x = x;
  e.y = y;
  e.z = raw ? raw_x : x;
  e.w = raw ? raw_y : y;
  e.c = mods;
  vui_push(e);
  vui_wake(NULL);
}
void vui_told_scroll(vui_window *w, vui_event e) {
  e.kind = VUI_SCROLL;
  e.window = w;
  vui_push(e);
  vui_wake(NULL);
}
void vui_told_pinch(vui_window *w, vui_event e) {
  e.kind = VUI_PINCH;
  e.window = w;
  vui_push(e);
  vui_wake(NULL);
}

int32_t vui_window_lock_pointer(vui_window *w, int32_t on) {
  if (w->locked == !!on || (on && keyed != w)) return w->locked;
  w->locked = !!on;
  w->on->lock(w, w->locked);
  vui_event e = vui_event_of(w, VUI_POINTER_LOCK);
  e.a = w->locked;
  vui_push(e);
  vui_wake(NULL);
  return w->locked;
}
