// Tests: input told as the window systems tell it, and what a window is. Nothing here reaches another app.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"

// What the tests hold down of the modifiers, in whichever window: Shift, Control, Alt, Super; left, right.
static int down_now[4][2];
void vui_test_modifier(vui_window *w, int32_t key, int32_t mods) {
  int right = key >= 344, kind = key - (right ? 344 : 340);
  if (kind < 0 || kind > 3) return;
  int32_t code = vui_code_of(key);
  for (int i = 0; i < 4; i++) {
    for (int k = 0; k < 2; k++) down_now[i][k] = (mods >> i & 1) && down_now[i][k] != (i == kind && k == right);
  }
  vui_told_key(w, code, down_now[kind][right], mods, "");
}
void vui_test_mouse(vui_window *w, int32_t button, int32_t down, double x, double y) {
  vui_test_click(w, button, down, x, y, 0, 1);
}
void vui_test_click(vui_window *w, int32_t button, int32_t down, double x, double y, int32_t mods, int32_t clicks) {
  vui_told_button(w, button, down, x, y, mods, clicks);
}
void vui_test_scroll(vui_window *w, double x, double y, double dx, double dy, int32_t phase) {
  int wheel = phase == VUI_PHASE_NONE;
  vui_told_scroll(w, (vui_event){.a = !wheel, .b = phase, .x = wheel ? dx * 16 : dx, .y = wheel ? dy * 16 : dy,
                                 .z = vui_now(), .at_x = x, .at_y = y});
}
void vui_test_pinch(vui_window *w, double x, double y, double by, int32_t phase, int32_t mods) {
  vui_told_pinch(w, (vui_event){.x = by, .b = phase, .c = mods, .z = vui_now(), .at_x = x, .at_y = y});
}
void vui_test_drop(vui_window *w, int32_t what, double x, double y, const char *paths) {
  vui_told_drop(w, what, x, y, paths);
}
int32_t vui_test_solid(vui_window *w, double x, double y) { return vui_solid_at(w, x, y); }
const char *vui_test_cursor(vui_window *w) { return w->cursor; }
void vui_test_mouse_move(vui_window *w, double x, double y) { vui_told_pointer(w, x, y, 0, 1); }
void vui_test_mouse_delta(vui_window *w, double x, double y, double raw_x, double raw_y) {
  vui_told_delta(w, x, y, raw_x, raw_y, 0);
}
void vui_test_close(vui_window *w) { vui_told_close(w); }
void vui_test_lose(vui_window *w) { vui_told_lost(w); }
// What asks every window to close: the session's end.
void vui_test_quit(void) {
  for (vui_window *w = vui_windows; w; w = w->next) vui_told_close(w);
}
int32_t vui_test_windows(void) {
  int32_t n = 0;
  for (vui_window *w = vui_windows; w; w = w->next) n++;
  return n;
}
void vui_test_minimise(vui_window *w, int32_t on) {
  vui_told_minimised(w, on);
  if (w->on == &vui_ghosts) vui_ghosts.show(w, w->visible);
}
void vui_test_interrupt(vui_window *w, int32_t which, int32_t on) {
  if (which == 0) {
    vui_menu(on);
  } else if (which == 1 || which == 2) {
    *(which == 1 ? &w->covered : &w->away) = on;
    vui_keyboard(w);
  } // 3: a ghost listens to no one
}

static char words[512];
const char *vui_test_state(vui_window *w) {
  static const char *const looks[] = {"title and buttons", "buttons", "nothing"};
  int behind = 0;
  for (vui_window *o = w->next; o; o = o->next) behind += o->visible;
  snprintf(words, sizeof words,
           "minimum %gx%g; %s; in front of %d; dragged %d; changes %d; asked %d; pointer %s, %s, at %g,%g; frames %s",
           w->min_width, w->min_height, looks[w->title_bar], behind, w->dragged, w->changes, w->asked,
           vui_ghost_pointer.hidden ? "hidden" : "shown", vui_ghost_pointer.parted ? "parted" : "with the mouse",
           vui_ghost_pointer.x, vui_ghost_pointer.y, w->resizing ? "with the resize" : "on their own");
  return words;
}

// A live resize, played: the sizes come one after another outside the program's turn.
static struct {
  double from_w, from_h, to_w, to_h, interval;
  int32_t steps;
} live;
static char times[4096];
static void resize_step(vui_window *w, int32_t i) {
  w->resizing = 1;
  int64_t number = w->number;
  double part = (double)i / live.steps, began = vui_now();
  vui_told_size(w, live.from_w + (live.to_w - live.from_w) * part, live.from_h + (live.to_h - live.from_h) * part,
                w->scale);
  size_t n = strlen(times);
  snprintf(times + n, sizeof times - n, "%.3f ", (vui_now() - began) * 1000);
  // The program may have closed it in the step: then nothing of `w` is left.
  vui_window *o = vui_windows;
  while (o && (o != w || o->number != number)) o = o->next;
  if (!o) return;
  if (i < live.steps) {
    if (live.interval > 0) vui_after(live.interval, w, resize_step, i + 1);
    else resize_step(w, i + 1);
    return;
  }
  w->resizing = 0;
  vui_told_size_again(w);
}
void vui_test_live_resize(vui_window *w, double width, double height, int32_t steps, double interval) {
  times[0] = 0;
  live.from_w = w->width;
  live.from_h = w->height;
  live.to_w = width;
  live.to_h = height;
  live.steps = steps;
  live.interval = interval;
  vui_after(0, w, resize_step, 1);
}
const char *vui_test_resize_times(void) { return times; }

// In the place of an input method: at a key it makes the calls it was given.
typedef struct {
  int32_t what;
  char *text;
  vui_span selected, replace, clause;
} call;
static struct {
  int64_t number; // the window's it stands in for
  call *calls;
  int n;
} stand_in;
// A range that ends before it starts goes on to the text's end.
static vui_span span_of(int64_t from, int64_t to) { return (vui_span){from, to < from ? INT64_MAX : to}; }
void vui_test_ime(vui_window *w, int32_t what, const char *text, int64_t from, int64_t to, int64_t replace_from,
                  int64_t replace_to, int64_t clause_from, int64_t clause_to) {
  if (stand_in.number != w->number) stand_in.n = 0;
  stand_in.number = w->number;
  if (what < 0) return;
  stand_in.calls = realloc(stand_in.calls, sizeof(call) * (size_t)(stand_in.n + 1));
  char *kept = malloc(strlen(text) + 1);
  strcpy(kept, text);
  stand_in.calls[stand_in.n++] = (call){.what = what, .text = kept, .selected = span_of(from, to),
                                        .replace = span_of(replace_from, replace_to),
                                        .clause = span_of(clause_from, clause_to)};
}
static int answer(vui_window *w) {
  int given_back = 0;
  for (int i = 0; i < stand_in.n; i++) {
    call *c = &stand_in.calls[i];
    if (c->what == 0) vui_told_mark(w, c->text, c->selected, c->clause, c->replace);
    else if (c->what == 1) vui_told_insert(w, c->text, c->replace);
    else if (c->what == 2) vui_told_unmark(w);
    else if (c->what == 4) vui_told_select(w, c->selected);
    else given_back = 1;
    free(c->text);
  }
  stand_in.n = 0;
  return given_back;
}
void vui_test_ime_run(vui_window *w) { if (stand_in.number == w->number) answer(w); }

const char *vui_test_ime_state(vui_window *w, int64_t from, int64_t to) {
  vui_span selected = vui_ime_selected(w), marked = vui_ime_marked(w), got;
  char *text = vui_ime_text(w, span_of(from, to), &got);
  size_t n = (size_t)snprintf(words, sizeof words, "selected %lld+%lld marked ", (long long)selected.from,
                              (long long)(selected.to - selected.from));
  if (marked.from < 0) n += (size_t)snprintf(words + n, sizeof words - n, "none ");
  else n += (size_t)snprintf(words + n, sizeof words - n, "%lld+%lld ", (long long)marked.from,
                             (long long)(marked.to - marked.from));
  if (text) snprintf(words + n, sizeof words - n, "text \"%s\" at %lld+%lld", text, (long long)got.from,
                     (long long)(got.to - got.from));
  else snprintf(words + n, sizeof words - n, "no text");
  free(text);
  return words;
}
const char *vui_test_ime_rect(vui_window *w) {
  snprintf(words, sizeof words, "%g,%g %gx%g", w->caret[0], w->caret[1], w->caret[2], w->caret[3]);
  return words;
}

void vui_test_key(vui_window *w, int32_t key, const char *text, int32_t down, int32_t mods) {
  int32_t code = vui_code_of(key);
  vui_key_prints(code, 0, 0);
  // From U+F700 to U+F8FF: the Mac's own characters for arrows and the like, which type nothing.
  if ((uint8_t)text[0] == 0xEF && (uint8_t)text[1] >= 0x9C && (uint8_t)text[1] <= 0xA3) text = "";
  if (down && vui_ime_on(w) && stand_in.number == w->number) vui_key_through(w, code, 1, mods, answer);
  else vui_told_key(w, code, !!down, mods, text);
}
