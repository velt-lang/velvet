// What a phone's screen reader hears (host.h, "a screen reader"): the tree that the program gives (native/common/heard.c) kept for the
// view, which asks for a node at a time and can't wait for the program. For iOS and Android alike; nothing of it is made while nobody
// listens. All on the first thread.
#include "reader.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "../common/heard_tree.h"
#include "../host.h"

enum { CHANGED_MOST = 64, SAID_MOST = 8 };
// A view tells its system of changes this often at most, in seconds: a list that scrolls changes with every picture.
static const double GAP = 0.2;

typedef struct {
  heard_tree *tree;
  // The layer that alone is read: the last modal one in the tree's order, 0: all of the tree.
  int64_t only;
  // What is another since the view asked: the nodes, `all` when there were too many to name, and of which kinds.
  int64_t changed[CHANGED_MOST];
  int32_t many, all, kinds;
  struct {
    char *text;
    int urgent;
  } said[SAID_MOST];
  int32_t sayings;
  double told; // when the view was last told of changes, as `vui_now`
  int asked;   // it was told, and hasn't asked since
} reader;

static reader *of(const vui_window *w) { return w ? w->heard : NULL; }

// --- The one layer that is read.

static int64_t last_modal(const heard_tree *t, int64_t id, int depth) {
  const heard_node *n = heard_get(t, id);
  int64_t found = 0;
  uint32_t many;
  if (!n || depth > 64) return 0;
  int64_t *in = heard_shown(t, id, &many);
  for (uint32_t i = many; i > 0 && !found; i--) found = last_modal(t, in[i - 1], depth + 1);
  free(in);
  return found ? found : HEARD_STATE(n, MODAL) ? id : 0;
}
// Whether a reader comes to `id` now.
static int read_now(const reader *r, int64_t id) {
  if (!heard_get(r->tree, id)) return 0;
  if (!r->only) return 1;
  for (int64_t at = id; at; at = heard_parent(r->tree, at))
    if (at == r->only) return 1;
  return id == heard_root(r->tree);
}

// --- What changed.

static void note(reader *r, int64_t id, int32_t kind) {
  r->kinds |= kind;
  if (!id || r->all) return;
  for (int32_t i = 0; i < r->many; i++)
    if (r->changed[i] == id) return;
  if (r->many == CHANGED_MOST) r->all = 1, r->many = 0;
  else r->changed[r->many++] = id;
}
static void told(void *context, int64_t id, uint32_t changes, void **skin) {
  (void)skin;
  reader *r = context;
  if (changes & HEARD_NEW_FOCUS) note(r, 0, VUI_CHANGE_FOCUS);
  if (changes & HEARD_IS_GONE) note(r, 0, VUI_CHANGE_NODES);
  else if (changes & ~(uint32_t)HEARD_NEW_FOCUS) note(r, id, VUI_CHANGE_NODES);
}
static void say(reader *r, const char *text, int urgent) {
  if (r->sayings == SAID_MOST) {
    // The oldest gives way: who listens is behind already.
    free(r->said[0].text);
    memmove(r->said, r->said + 1, sizeof r->said[0] * (SAID_MOST - 1));
    r->sayings--;
  }
  char *kept = malloc(strlen(text) + 1);
  if (!kept) return;
  strcpy(kept, text);
  r->said[r->sayings].text = kept;
  r->said[r->sayings++].urgent = urgent;
  r->kinds |= VUI_CHANGE_SAID;
}
static void spoken(void *context, const char *text, int urgent) { say(context, text, urgent); }

// --- vui.h and common.h: what the program and its window tell.

static void forget(void *context, int64_t id, uint32_t changes, void **skin) { (void)context, (void)id, (void)changes, (void)skin; }
static void close_reader(vui_window *w) {
  reader *r = of(w);
  if (!r) return;
  heard_close(r->tree, forget, NULL);
  for (int32_t i = 0; i < r->sayings; i++) free(r->said[i].text);
  free(r);
  w->heard = NULL;
}
void vui_os_heard(vui_window *w, int32_t what) {
  reader *r = of(w);
  if (!r) return;
  if (what == VUI_HEARD_CLOSED) close_reader(w);
  else if (what == VUI_HEARD_PLACE) note(r, 0, VUI_CHANGE_NODES), r->all = 1;
}
void vui_window_heard(vui_window *w, const void *bytes, int64_t length) {
  reader *r = of(w);
  if (!r || length <= 0) return;
  int64_t root = heard_root(r->tree), only = r->only;
  if (!heard_take(r->tree, bytes, (size_t)length, told, spoken, r)) return;
  r->only = last_modal(r->tree, heard_root(r->tree), 0);
  // Another tree, or a layer that came or went over it: to who listens it is a new screen.
  if (root != heard_root(r->tree) || only != r->only) note(r, 0, VUI_CHANGE_SCREEN);
}
void vui_window_announce(vui_window *w, const char *text, int32_t urgent) {
  reader *r = of(w);
  if (r) say(r, text, urgent);
}

// --- reader.h: for host.c.

void vui_reader_listen(vui_window *w, int on) {
  if (!w || !on == !of(w)) return;
  if (on) {
    reader *r = calloc(1, sizeof *r);
    if (!r || !(r->tree = heard_open())) return free(r);
    r->told = -1e9;
    w->heard = r;
  } else {
    close_reader(w);
  }
  vui_event e = vui_event_of(w, VUI_HEARD);
  e.a = on != 0;
  vui_push(e);
  vui_wake(NULL);
}
double vui_reader_due(const vui_window *w) {
  const reader *r = of(w);
  if (!r || !r->kinds || r->asked) return -1;
  return fmax(r->told + GAP - vui_now(), 0);
}
int vui_reader_wants(vui_window *w) {
  reader *r = of(w);
  if (!r || vui_reader_due(w) != 0) return 0;
  r->told = vui_now();
  r->asked = 1;
  return 1;
}
void vui_reader_ask(vui_window *w, int64_t id, int32_t ask, int32_t which, double x, double y, const char *text) {
  const reader *r = of(w);
  if (!r || !read_now(r, id) || !heard_may(r->tree, id, ask, which)) return;
  vui_event e = vui_event_of(w, VUI_ASK);
  e.a = ask;
  e.b = which;
  e.c = (int32_t)(uint32_t)id;
  e.d = (int32_t)(uint32_t)((uint64_t)id >> 32);
  e.x = x;
  e.y = y;
  if (text && (e.text = malloc(strlen(text) + 1))) strcpy(e.text, text);
  vui_push(e);
  vui_wake(NULL);
}

// --- host.h: what the view asks, answered at once.

// Those that are read as one: what is in them is their name, and a reader doesn't go inside. One rule for both phones.
static int whole(uint32_t role) {
  switch (role) {
#define WHOLE(name) case HEARD_ROLE_##name:
    HEARD_NAMED_BY_TEXT(WHOLE)
    WHOLE(img) WHOLE(meter) WHOLE(progressbar) WHOLE(scrollbar) WHOLE(searchbox) WHOLE(separator) WHOLE(slider)
    WHOLE(spinbutton) WHOLE(text) WHOLE(textbox)
#undef WHOLE
      // (A row and a cell are named by their text too, and hold what one goes to.)
      return role != HEARD_ROLE_row && role != HEARD_ROLE_cell && role != HEARD_ROLE_gridcell && role != HEARD_ROLE_treeitem;
    default: return 0;
  }
}
// Those in `id` that a reader comes to now, from malloc.
static int64_t *inside(const reader *r, int64_t id, uint32_t *many) {
  const heard_node *n = heard_get(r->tree, id);
  *many = 0;
  if (!n || whole(n->role)) return NULL;
  if (r->only && id == heard_root(r->tree) && r->only != id) {
    int64_t *one = malloc(sizeof *one);
    if (one) *one = r->only, *many = 1;
    return one;
  }
  return heard_shown(r->tree, id, many);
}
// Whether a reader stops at it: what is read as one, or has nothing in it and something to say or to do.
static int stop(const reader *r, int64_t id) {
  const heard_node *n = heard_get(r->tree, id);
  uint32_t many;
  if (!n) return 0;
  if (whole(n->role)) return 1;
  free(inside(r, id, &many));
  if (many) return 0;
  char *name = heard_name(r->tree, id), *description = heard_description(r->tree, id), *field = heard_field(r->tree, id);
  int says = (name && *name) || (description && *description) || (field && *field) || heard_shows(r->tree, id) || n->can;
  free(name), free(description), free(field);
  return says;
}
static double number(const heard_node *n, uint32_t part) {
  const char *at = heard_part(n, part);
  double d = NAN;
  if (at) memcpy(&d, at, sizeof d);
  return d;
}
static int32_t count(const heard_node *n, uint32_t part, int32_t none) {
  const char *at = heard_part(n, part);
  int32_t i = none;
  if (at) memcpy(&i, at, sizeof i);
  return i;
}

static reader *asked_of(int32_t window) { return window == 0 ? of(vui_windows) : NULL; }

const vui_host_node *vui_host_heard_node(int32_t window, int64_t id) {
  static vui_host_node node;
  static char *name, *description, *value;
  const reader *r = asked_of(window);
  free(name), free(description), free(value);
  name = description = value = NULL;
  if (!r) return NULL;
  if (!id) id = heard_root(r->tree);
  const heard_node *n = heard_get(r->tree, id);
  if (!n || !read_now(r, id)) return NULL;
  double box[4];
  uint32_t many, bytes;
  long from = -1, to = -1;
  heard_box(r->tree, id, box);
  free(inside(r, id, &many));
  name = heard_name(r->tree, id);
  description = heard_description(r->tree, id);
  value = heard_field(r->tree, id);
  const char *shows = heard_shows(r->tree, id), *said = heard_text(n, HEARD_VALUE_TEXT, &bytes);
  const char *placeholder = heard_text(n, HEARD_PLACEHOLDER, &bytes), *states = heard_text(n, HEARD_STATES_TEXT, &bytes);
  int64_t up = id == r->only ? heard_root(r->tree) : heard_parent(r->tree, id);
  heard_selected(r->tree, id, &from, &to);
  heard_list(n, HEARD_ACTIONS, &bytes);
  node = (vui_host_node){
      .id = id, .parent = id == heard_root(r->tree) ? 0 : up, .role = (int32_t)n->role, .states = n->states, .can = n->can,
      .more = (whole(n->role) ? VUI_NODE_WHOLE : 0) | (id == heard_focus(r->tree) ? VUI_NODE_FOCUSED : 0) |
              (stop(r, id) ? VUI_NODE_STOP : 0),
      .x = box[0], .y = box[1], .width = box[2], .height = box[3],
      .name = name ? name : "", .description = description ? description : "", .value = value ? value : shows ? shows : "",
      .placeholder = placeholder ? placeholder : "", .said = said ? said : "", .states_said = states ? states : "",
      .children = (int32_t)many, .actions = (int32_t)bytes,
      .now = number(n, HEARD_VALUE), .least = number(n, HEARD_MIN), .most = number(n, HEARD_MAX), .step = number(n, HEARD_STEP),
      .from = from, .to = to,
      .level = count(n, HEARD_LEVEL, 0), .index = count(n, HEARD_INDEX, -1), .count = count(n, HEARD_COUNT, -1)};
  return &node;
}
int64_t vui_host_heard_child(int32_t window, int64_t id, int32_t which) {
  const reader *r = asked_of(window);
  uint32_t many;
  if (!r) return 0;
  if (!id) id = heard_root(r->tree);
  if (!read_now(r, id)) return 0;
  int64_t *in = inside(r, id, &many), found = in && which >= 0 && (uint32_t)which < many ? in[which] : 0;
  free(in);
  return found;
}
const char *vui_host_heard_action(int32_t window, int64_t id, int32_t which) {
  const reader *r = asked_of(window);
  const heard_node *n = r && read_now(r, id) ? heard_get(r->tree, id) : NULL;
  uint32_t many = 0;
  const char *at = n ? heard_list(n, HEARD_ACTIONS, &many) : NULL;
  if (!at || which < 0 || (uint32_t)which >= many) return NULL;
  for (; which > 0; which--) at += heard_text_size(at);
  return at + 4;
}
int64_t vui_host_heard_at(int32_t window, double x, double y) {
  const reader *r = asked_of(window);
  int64_t id = r ? heard_at(r->tree, x, y) : 0;
  // What is read as one answers for all that is in it.
  for (int64_t up = id; up && r; up = heard_parent(r->tree, up))
    if (whole(heard_get(r->tree, up)->role)) id = up;
  // A box without a name is nothing to touch: what it is in answers, if that is something.
  while (id && r && !stop(r, id)) id = heard_parent(r->tree, id);
  return id && read_now(r, id) ? id : 0;
}
int64_t vui_host_heard_focus(int32_t window) {
  const reader *r = asked_of(window);
  int64_t id = r ? heard_focus(r->tree) : 0;
  return id && read_now(r, id) ? id : 0;
}
int32_t vui_host_heard_changed(int32_t window, int64_t *ids, int32_t most, int32_t *kinds) {
  reader *r = asked_of(window);
  if (kinds) *kinds = r ? r->kinds : 0;
  if (!r) return 0;
  int32_t many = r->all || r->many > most ? -1 : r->many;
  if (many > 0) memcpy(ids, r->changed, sizeof *ids * (size_t)many);
  r->many = r->all = r->kinds = r->asked = 0;
  return many;
}
const char *vui_host_heard_said(int32_t window, int32_t *urgent) {
  static char *last;
  reader *r = asked_of(window);
  free(last);
  last = NULL;
  if (!r || !r->sayings) return NULL;
  last = r->said[0].text;
  if (urgent) *urgent = r->said[0].urgent;
  memmove(r->said, r->said + 1, sizeof r->said[0] * (size_t)--r->sayings);
  return last;
}
