// Input methods on Wayland, by text-input-v3: the compositor gives the keys to the user's input method first, and we
// hear only of those it had no use for.
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "libs.h"
#include "linux.h"
#include "protocols/text-input-client.h"

static struct zwp_text_input_manager_v3 *manager;
static struct zwp_text_input_v3 *input;
static vui_window *inside; // the window whose text it is, as the compositor says
static int enabled;
// How often we committed, and how often when it was enabled: what the input method says of before is of another text.
static uint32_t commits, enabled_at;
// What the compositor was told last: the same again would only make work.
static struct {
  char *text;
  vui_span selected;
  int32_t caret[4];
} told;
static int by_method; // the text changed by the input method's doing since then

// Told in parts, which count together once it says "done".
static struct {
  char *marked, *typed;
  int32_t begin, end;
  uint32_t before, after;
} next;

static void kept(char **where, const char *text) {
  free(*where);
  *where = text ? strcpy(malloc(strlen(text) + 1), text) : NULL;
}
static void forget_next(void) {
  kept(&next.marked, NULL);
  kept(&next.typed, NULL);
  next.before = next.after = 0;
}

static void tell(void) {
  if (!input || !inside) return;
  if (!vui_ime_on(inside)) {
    if (!enabled) return;
    enabled = 0;
    zwp_text_input_v3_disable(input);
    zwp_text_input_v3_commit(input);
    commits++;
    return;
  }
  vui_span selected = {-1, -1};
  char *text = vui_ime_around(inside, 3900, &selected); // a message holds 4096 bytes
  const double *c = inside->caret;
  int32_t caret[4] = {(int32_t)floor(c[0]), (int32_t)floor(c[1]), (int32_t)fmax(1, ceil(c[2])), (int32_t)fmax(1, ceil(c[3]))};
  int same = enabled && !text == !told.text && (!text || !strcmp(text, told.text)) && selected.from == told.selected.from &&
             selected.to == told.selected.to && !memcmp(caret, told.caret, sizeof caret);
  if (same) {
    free(text);
    return;
  }
  commits++;
  if (!enabled) {
    zwp_text_input_v3_enable(input);
    enabled_at = commits;
  }
  enabled = 1;
  if (text) zwp_text_input_v3_set_surrounding_text(input, text, (int32_t)selected.to, (int32_t)selected.from);
  zwp_text_input_v3_set_text_change_cause(input, by_method ? ZWP_TEXT_INPUT_V3_CHANGE_CAUSE_INPUT_METHOD
                                                           : ZWP_TEXT_INPUT_V3_CHANGE_CAUSE_OTHER);
  zwp_text_input_v3_set_content_type(input, ZWP_TEXT_INPUT_V3_CONTENT_HINT_NONE, ZWP_TEXT_INPUT_V3_CONTENT_PURPOSE_NORMAL);
  zwp_text_input_v3_set_cursor_rectangle(input, caret[0], caret[1], caret[2], caret[3]);
  zwp_text_input_v3_commit(input);
  by_method = 0;
  free(told.text);
  told.text = text;
  told.selected = selected;
  memcpy(told.caret, caret, sizeof caret);
}

static void enter(void *data, struct zwp_text_input_v3 *t, struct wl_surface *s) {
  (void)data; (void)t;
  inside = vui_wayland_window(s);
  enabled = 0;
  tell();
}
static void leave(void *data, struct zwp_text_input_v3 *t, struct wl_surface *s) {
  (void)data; (void)t; (void)s;
  vui_window *w = inside;
  inside = NULL;
  enabled = 0;
  forget_next();
  // What was being composed is over there.
  if (w) vui_told_mark(w, "", (vui_span){-1, -1}, (vui_span){-1, -1}, (vui_span){-1, -1});
}
static void preedit(void *data, struct zwp_text_input_v3 *t, const char *text, int32_t begin, int32_t end) {
  (void)data; (void)t;
  kept(&next.marked, text);
  next.begin = begin;
  next.end = end;
}
static void typed(void *data, struct zwp_text_input_v3 *t, const char *text) {
  (void)data; (void)t;
  kept(&next.typed, text);
}
static void delete_around(void *data, struct zwp_text_input_v3 *t, uint32_t before, uint32_t after) {
  (void)data; (void)t;
  next.before = before;
  next.after = after;
}
// The bytes to delete before and after the selection, as a range with the selection in it.
static vui_span around(vui_window *w) {
  const vui_span none = {-1, -1};
  vui_span in_bytes, all = vui_ime_selection(w);
  char *text = next.before || next.after ? vui_ime_around(w, 3900, &in_bytes) : NULL;
  if (!text) return none;
  int64_t from = in_bytes.from > next.before ? in_bytes.from - next.before : 0;
  all.from -= vui_units_in(text + from, in_bytes.from - from);
  all.to += vui_units_in(text + in_bytes.to, next.after);
  free(text);
  return all;
}
static void done(void *data, struct zwp_text_input_v3 *t, uint32_t serial) {
  (void)data; (void)t;
  const vui_span none = {-1, -1};
  vui_window *w = inside;
  if (w && enabled && (int32_t)(serial - enabled_at) >= 0) {
    by_method = 1;
    if (next.typed || next.before || next.after) {
      // The places count without what was composed: that goes first.
      if (next.before || next.after) vui_told_mark(w, "", none, none, none);
      vui_told_insert(w, next.typed ? next.typed : "", around(w));
    }
    const char *text = next.marked ? next.marked : "";
    vui_span selected = none; // -1: the caret is to be hidden, and stands at the end
    if (next.marked && next.begin >= 0 && next.end >= 0) {
      int64_t a = vui_units_in(text, next.begin), b = vui_units_in(text, next.end);
      selected = a < b ? (vui_span){a, b} : (vui_span){b, a};
    }
    vui_told_mark(w, text, selected, none, none);
  }
  forget_next();
}
static const struct zwp_text_input_v3_listener on_input = {.enter = enter, .leave = leave, .preedit_string = preedit,
                                                           .commit_string = typed,
                                                           .delete_surrounding_text = delete_around, .done = done};

void vui_wayland_text_start(struct wl_registry *r, uint32_t name) {
  manager = wl_registry_bind(r, name, &zwp_text_input_manager_v3_interface, 1);
}
void vui_wayland_text_seat(struct wl_seat *seat) {
  if (!manager || !seat || input) return;
  input = zwp_text_input_manager_v3_get_text_input(manager, seat);
  zwp_text_input_v3_add_listener(input, &on_input, NULL);
}
void vui_wayland_text(vui_window *w) { if (w == inside) tell(); }
void vui_wayland_text_closed(vui_window *w) { if (w == inside) inside = NULL; }
