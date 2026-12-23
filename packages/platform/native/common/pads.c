// Gamepads. A pad has a place of its own (0 to VUI_PADS - 1) for as long as it is connected. Its changes go to the
// window that has the keyboard; that it came or went, to all.
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "common.h"

typedef struct {
  int here;
  char name[128];
  // As the pad is, and as the window with the keyboard was last told. Buttons, then axes.
  float now[VUI_PAD_ALL], told[VUI_PAD_ALL];
  int down[VUI_PAD_BUTTONS], told_down[VUI_PAD_BUTTONS];
} place;
static place places[VUI_PADS];
static int started;
// Only tests' pads: a real one, moved by somebody meanwhile, would spoil them.
static int pretend;

static void push(vui_window *w, int32_t kind, int32_t pad, int32_t which, int32_t down, double value) {
  vui_event e = vui_event_of(w, kind);
  e.a = pad;
  e.b = which;
  e.c = down;
  e.x = value;
  vui_push(e);
}
static void tell_all(int32_t pad, int32_t connected) {
  for (vui_window *w = vui_windows; w; w = w->next) push(w, VUI_PAD, pad, connected, 0, 0);
  vui_wake(NULL);
}
void vui_pads_greet(vui_window *w) {
  for (int32_t i = 0; i < VUI_PADS; i++) if (places[i].here) push(w, VUI_PAD, i, 1, 0, 0);
}

// Tells the window with the keyboard what is new to it.
void vui_pads_tell(void) {
  vui_window *w = vui_keyed();
  for (int32_t i = 0; w && i < VUI_PADS; i++) {
    place *p = &places[i];
    for (int32_t k = 0; k < VUI_PAD_ALL; k++) {
      int button = k < VUI_PAD_BUTTONS;
      if (p->now[k] == p->told[k] && (!button || p->down[k] == p->told_down[k])) continue;
      p->told[k] = p->now[k];
      if (button) {
        p->told_down[k] = p->down[k];
        push(w, VUI_PAD_BUTTON, i, k, p->down[k], p->now[k]);
      } else {
        push(w, VUI_PAD_AXIS, i, k - VUI_PAD_BUTTONS, 0, p->now[k]);
      }
      vui_wake(NULL);
    }
  }
}
// The window with the keyboard loses it: for it, everything is let go.
void vui_pads_silent(void) {
  vui_window *w = vui_keyed();
  for (int32_t i = 0; i < VUI_PADS; i++) {
    place *p = &places[i];
    for (int32_t k = 0; w && k < VUI_PAD_ALL; k++) {
      int button = k < VUI_PAD_BUTTONS;
      if (button && (p->told_down[k] || p->told[k])) push(w, VUI_PAD_BUTTON, i, k, 0, 0);
      else if (!button && p->told[k]) push(w, VUI_PAD_AXIS, i, k - VUI_PAD_BUTTONS, 0, 0);
    }
    memset(p->told, 0, sizeof p->told);
    memset(p->told_down, 0, sizeof p->told_down);
  }
}

static int32_t come(const char *name) {
  for (int32_t i = 0; i < VUI_PADS; i++) {
    if (places[i].here) continue;
    places[i] = (place){.here = 1};
    snprintf(places[i].name, sizeof places[i].name, "%s", name);
    tell_all(i, 1);
    return i;
  }
  return -1;
}
static void go(int32_t pad) {
  if (pad < 0 || pad >= VUI_PADS || !places[pad].here) return;
  place *p = &places[pad];
  memset(p->now, 0, sizeof p->now);
  memset(p->down, 0, sizeof p->down);
  vui_pads_tell();
  *p = (place){0};
  tell_all(pad, 0);
}
static void part(int32_t pad, int32_t which, double value, int32_t down) {
  if (pad < 0 || pad >= VUI_PADS || which < 0 || which >= VUI_PAD_ALL || !places[pad].here) return;
  place *p = &places[pad];
  float v = (float)value;
  // A stick at rest trembles by a step or two of its 256: no reason to wake anybody.
  if (fabsf(v - p->now[which]) > 0.01f || v == 0 || fabsf(v) == 1) p->now[which] = v + 0.0f; // no -0
  if (which < VUI_PAD_BUTTONS) p->down[which] = down;
  vui_pads_tell();
}
int32_t vui_told_pad(const char *name) { return pretend ? -1 : come(name); }
void vui_told_pad_part(int32_t pad, int32_t which, double value, int32_t down) {
  if (!pretend) part(pad, which, value, down);
}
void vui_told_pad_gone(int32_t pad) {
  if (!pretend) go(pad);
}

void vui_pads_start(void) {
  if (started || pretend) return;
  started = 1;
  vui_os_pads_start();
}
void vui_pads_stop(void) {
  if (started) vui_os_pads_stop();
  started = 0;
  for (int32_t i = 0; i < VUI_PADS; i++) go(i);
  pretend = 0;
}

int32_t vui_pad_connected(int32_t pad) { return places[pad].here; }
const char *vui_pad_name(int32_t pad) { return places[pad].name; }
double vui_pad_value(int32_t pad, int32_t which) { return vui_keyed() ? places[pad].now[which] : 0; }
int32_t vui_pad_down(int32_t pad, int32_t button) { return vui_keyed() && places[pad].down[button]; }
int32_t vui_pad_rumble(int32_t pad, double strong, double weak, double seconds) {
  return places[pad].here && !pretend && vui_os_pad_rumble(pad, strong, weak, seconds);
}

int32_t vui_test_pad(void) {
  // A real one that came before is no part of the test.
  if (!pretend) vui_pads_stop();
  pretend = 1;
  return come("a test's");
}
void vui_test_pad_set(int32_t pad, int32_t which, double value) { part(pad, which, value, value > 0); }
void vui_test_pad_leave(int32_t pad) { go(pad); }
