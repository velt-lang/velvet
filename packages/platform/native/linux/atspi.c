// What a screen reader hears of the windows, over AT-SPI: the program's own objects on the bus for accessibility, which
// bus.c opens and reads. All answers come from the copy of the tree (native/common/heard.c), on the first thread; what is
// asked for goes into the queue as a VUI_ASK. While nobody listens a window has none of this.
//
// An application is one object, `ROOT`, its windows are in it, and each node is ACCESSIBLE/<the window's number>/<its
// id>. A reader takes all of a window at once from the cache (`GetItems`), and then hears what changes. The interfaces
// are those of at-spi2-core's xml folder. Not here yet: Text and EditableText of fields, Selection, Table, TableCell.
#define _GNU_SOURCE // the program's name
#include "atspi.h"

#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "words.h"

#define ACCESSIBLE "/org/a11y/atspi/accessible"
#define ROOT ACCESSIBLE "/root"
#define NOBODY "/org/a11y/atspi/null"
#define CACHE "/org/a11y/atspi/cache"
#define SPI "org.a11y.atspi."
static const char PROPERTIES[] = "org.freedesktop.DBus.Properties";
static const char ITEM[] = "((so)(so)(so)iiassusau)"; // what the cache has of a node

// What was told of a node last, to tell the difference.
typedef struct {
  states is;
  char *name, *description;
  int64_t *in; // those in it that a reader comes to
  uint32_t many;
  double value;
} skin;
// A window that somebody listens to: `w->heard`.
typedef struct {
  heard_tree *tree;
  int64_t focus;
  int whole; // its first tree is there, and it is in the application
  // Whether a reader comes to the texts in this node, as asked last in this update: it is the same for all of them.
  int64_t texts_of;
  int texts;
} heard;

static DBusConnection *bus;
static int32_t application; // the number that the registry gives us
static int only_tests;      // `vui_test_reader` was called: no real reader is looked for
static heard_words lines;   // for tests: what was told, in the words of heard_tree.h's `heard_notice`
static size_t update;       // where in it what this update brought begins

static char *copy(const char *text) {
  size_t n = strlen(text) + 1;
  char *to = malloc(n);
  if (!to) abort();
  return memcpy(to, text, n);
}

// --- Messages: values one after the other.

typedef DBusMessageIter iter;
static void put(iter *to, int type, const void *value) { bus_dbus_message_iter_append_basic(to, type, value); }
// libdbus ends the program for a text that isn't UTF-8, which a program's name or a window's title may be.
static void put_text(iter *to, const char *text) {
  char *valid = bus_dbus_validate_utf8(text, NULL) ? NULL : vui_valid(text);
  put(to, 's', valid ? &valid : (char **)&text);
  free(valid);
}
static void put_int(iter *to, int32_t v) { put(to, 'i', &v); }
static void put_uint(iter *to, uint32_t v) { put(to, 'u', &v); }
static void put_bool(iter *to, int v) { put(to, 'b', &(uint32_t){v != 0}); }
static void put_double(iter *to, double v) { put(to, 'd', &v); }
static void open(iter *to, int type, const char *in, iter *inner) {
  bus_dbus_message_iter_open_container(to, type, in, inner);
}
static void shut(iter *to, iter *inner) { bus_dbus_message_iter_close_container(to, inner); }
static void put_object(iter *to, const char *path) {
  iter two;
  open(to, 'r', NULL, &two);
  put_text(&two, strcmp(path, NOBODY) ? bus_dbus_bus_get_unique_name(bus) : "");
  put(&two, 'o', &path);
  shut(to, &two);
}
static void send(DBusMessage *m) {
  if (!m) return;
  bus_dbus_connection_send(bus, m, NULL);
  bus_dbus_message_unref(m);
}

// --- Objects

typedef struct {
  int root;       // the application
  vui_window *w;  // or a node of this window
  heard *h;
  int64_t id;
  const heard_node *n;
} object;
typedef char path[96];

static const char *path_of(path to, vui_window *w, int64_t id) {
  if (!w) return strcpy(to, ROOT);
  snprintf(to, sizeof(path), ACCESSIBLE "/%lld/%lld", (long long)w->number, (long long)id);
  return to;
}
static object object_at(const char *at) {
  object o = {.root = !strcmp(at, ROOT)};
  long long number, id;
  int end = 0;
  if (o.root || sscanf(at, ACCESSIBLE "/%lld/%lld%n", &number, &id, &end) != 2 || at[end]) return o;
  for (vui_window *w = vui_windows; w; w = w->next) {
    heard *h = w->heard;
    if (w->number != number || !h) continue;
    o.n = heard_get(h->tree, id);
    if (o.n) o.w = w, o.h = h, o.id = id;
  }
  return o;
}
static object node_of(vui_window *w, int64_t id) {
  heard *h = w->heard;
  return (object){.w = w, .h = h, .id = id, .n = heard_get(h->tree, id)};
}
static int is_window(const object *o) { return !o->root && o->id == heard_root(o->h->tree); }
// It is one of the application's.
static int counts(const vui_window *w) {
  const heard *h = w->heard;
  return h && h->whole && heard_root(h->tree);
}

// From malloc.
static char *name_of(const object *o) {
  char *name = heard_name(o->h->tree, o->id);
  if (name[0] || !is_window(o) || !o->w->title) return name;
  free(name);
  return copy(o->w->title);
}
static states states_of(const object *o) {
  states s = words_states(o->n);
  if (o->id == heard_focus(o->h->tree)) s |= 1ull << STATE_FOCUSED;
  if (vui_window_visible(o->w)) s |= 1ull << STATE_SHOWING | 1ull << STATE_VISIBLE;
  if (is_window(o) && o->w->focused) s |= 1ull << STATE_ACTIVE;
  return s;
}
static int32_t children_of(const object *o) {
  if (o->root) {
    int32_t many = 0;
    for (vui_window *w = vui_windows; w; w = w->next) many += counts(w);
    return many;
  }
  uint32_t many;
  free(heard_shown(o->h->tree, o->id, &many));
  return (int32_t)many;
}
static const char *child_of(path to, const object *o, int32_t which) {
  strcpy(to, NOBODY);
  if (which < 0) return to;
  if (o->root) {
    for (vui_window *w = vui_windows; w; w = w->next) {
      if (counts(w) && !which--) return path_of(to, w, heard_root(((heard *)w->heard)->tree));
    }
    return to;
  }
  uint32_t many;
  int64_t *in = heard_shown(o->h->tree, o->id, &many);
  if ((uint32_t)which < many) path_of(to, o->w, in[which]);
  free(in);
  return to;
}
static const char *parent_of(path to, const object *o) {
  if (o->root) return strcpy(to, NOBODY); // the registry's is the desktop, which it knows
  return path_of(to, is_window(o) ? NULL : o->w, heard_parent(o->h->tree, o->id));
}
static int32_t index_of(const object *o) {
  int32_t at = 0;
  if (o->root) return -1;
  if (is_window(o)) {
    for (vui_window *w = vui_windows; w && w != o->w; w = w->next) at += counts(w);
    return at;
  }
  uint32_t many;
  int64_t *in = heard_shown(o->h->tree, heard_parent(o->h->tree, o->id), &many);
  while ((uint32_t)at < many && in[at] != o->id) at++;
  free(in);
  return (uint32_t)at < many ? at : -1;
}

// --- What can be done with a node, by names that readers know where there are any.

typedef struct {
  int32_t ask, which;
  const char *name;
} act;
enum { MOST_ACTS = 11 };
static const act acts[MOST_ACTS] = {
    {VUI_ASK_PRESS, 0, "click"}, {VUI_ASK_OPEN, 0, "expand"}, {VUI_ASK_CLOSE, 0, "collapse"},
    {VUI_ASK_STEP, 1, "increment"}, {VUI_ASK_STEP, -1, "decrement"}, {VUI_ASK_MENU, 0, "menu"},
    {VUI_ASK_DISMISS, 0, "dismiss"}, {VUI_ASK_SCROLL, VUI_EDIT_PAGE_UP, "scroll up"},
    {VUI_ASK_SCROLL, VUI_EDIT_PAGE_DOWN, "scroll down"}, {VUI_ASK_SCROLL, VUI_EDIT_LEFT, "scroll left"},
    {VUI_ASK_SCROLL, VUI_EDIT_RIGHT, "scroll right"}};
static int acts_of(const heard_node *n, act all[MOST_ACTS]) {
  int many = 0;
  const float *scroll = (const float *)(const void *)heard_part(n, HEARD_SCROLL);
  for (int i = 0; i < MOST_ACTS; i++) {
    // It scrolls only the ways in which there is more.
    int up = acts[i].which == VUI_EDIT_PAGE_UP || acts[i].which == VUI_EDIT_PAGE_DOWN;
    if (!(n->can & acts[i].ask) || (acts[i].ask == VUI_ASK_SCROLL && !(scroll && scroll[up ? 3 : 2] > 0))) continue;
    all[many++] = acts[i];
  }
  return many;
}
static int32_t many_acts(const heard_node *n) {
  act all[MOST_ACTS];
  uint32_t named;
  heard_list(n, HEARD_ACTIONS, &named);
  return acts_of(n, all) + (int32_t)named;
}
const char *atspi_act_name(int32_t ask, int32_t which) {
  for (int i = 0; i < MOST_ACTS; i++) if (acts[i].ask == ask && acts[i].which == which) return acts[i].name;
  return NULL;
}
int atspi_act_is_ours(const char *name) {
  for (int i = 0; i < MOST_ACTS; i++) if (!strcmp(acts[i].name, name)) return 1;
  return 0;
}
// The app's own come after the others.
static act act_at(const heard_node *n, int32_t which) {
  act all[MOST_ACTS];
  int many = acts_of(n, all);
  if (which >= 0 && which < many) return all[which];
  uint32_t named;
  const char *at = heard_list(n, HEARD_ACTIONS, &named);
  if (which < many || (uint32_t)(which - many) >= named) return (act){0, 0, ""};
  for (int i = many; i < which; i++) at += heard_text_size(at);
  return (act){VUI_ASK_NAMED, which - many, at + 4};
}
// Puts it into the queue. 0: it can't be asked for now.
static int ask(const object *o, int32_t what, int32_t which, double x) {
  if (o->root || !heard_may(o->h->tree, o->id, what, which)) return 0;
  vui_event e = vui_event_of(o->w, VUI_ASK);
  e.a = what;
  e.b = which;
  e.c = (int32_t)(uint32_t)o->id;
  e.d = (int32_t)(uint32_t)((uint64_t)o->id >> 32);
  e.x = x;
  vui_push(e);
  vui_wake(NULL);
  return 1;
}

// --- Where it is. On X11 a reader counts the screen's pixels. A Wayland window doesn't know where it is on the screen: it
// answers as if it were in the corner, in points, as GTK 4 does.

enum { SCREEN, WINDOW, PARENT };
static double scale_of(const vui_window *w) { return w->on == &vui_x11.windows ? w->scale : 1; }
static void corner(const object *o, uint32_t of, double *x, double *y) {
  double around[4] = {0};
  if (of == SCREEN && o->w->on == &vui_x11.windows) {
    vui_x11_corner(o->w, &around[0], &around[1]);
    around[0] = -around[0];
    around[1] = -around[1];
  }
  if (of == PARENT && !is_window(o)) heard_box(o->h->tree, heard_parent(o->h->tree, o->id), around);
  *x = around[0];
  *y = around[1];
}
static void box_of(const object *o, uint32_t of, int32_t to[4]) {
  double box[4] = {0}, x = 0, y = 0;
  memset(to, 0, 4 * sizeof *to);
  if (o->root) return;
  heard_box(o->h->tree, o->id, box);
  corner(o, of, &x, &y);
  double scale = scale_of(o->w);
  to[0] = (int32_t)lround((box[0] - x) * scale);
  to[1] = (int32_t)lround((box[1] - y) * scale);
  to[2] = (int32_t)lround(box[2] * scale);
  to[3] = (int32_t)lround(box[3] * scale);
}
// A place as a reader has it, in points of the window.
static void place_of(const object *o, uint32_t of, int32_t px, int32_t py, double *x, double *y) {
  corner(o, of, x, y);
  *x += px / scale_of(o->w);
  *y += py / scale_of(o->w);
}

// --- Notices

static DBusMessage *event(const char *at, const char *interface, const char *name, const char *detail, int32_t a, int32_t b,
                          iter *to) {
  DBusMessage *m = bus_dbus_message_new_signal(at, interface, name);
  if (!m) return NULL;
  bus_dbus_message_iter_init_append(m, to);
  put_text(to, detail);
  put_int(to, a);
  put_int(to, b);
  return m;
}
static void send_event(DBusMessage *m, iter *to) {
  iter none;
  open(to, 'a', "{sv}", &none);
  shut(to, &none);
  send(m);
}
// The word that all systems' tests share for a notice; NULL: they have none.
static const char *word_for(const char *name, const char *detail, int32_t on) {
  static const char *const words[][3] = {
      {"StateChanged", "expanded", "expanded"}, {"StateChanged", "collapsed", "expanded"},
      {"StateChanged", "checked", "value"}, {"StateChanged", "pressed", "value"},
      {"StateChanged", "indeterminate", "value"},
      {"PropertyChange", "accessible-name", "name"}, {"PropertyChange", "accessible-value", "value"},
      {"ChildrenChanged", "add", "children"}, {"ChildrenChanged", "remove", "children"}};
  if (!strcmp(name, "StateChanged") && on && (!strcmp(detail, "focused") || !strcmp(detail, "selected"))) {
    return detail[0] == 'f' ? "focus" : "selected";
  }
  for (size_t i = 0; i < sizeof words / sizeof *words; i++) {
    if (!strcmp(words[i][0], name) && !strcmp(words[i][1], detail)) return words[i][2];
  }
  return NULL;
}
// AT-SPI has two notices for what is one thing to the others: it is written once for each update.
static void write_down(const vui_window *w, int64_t id, const char *word) {
  heard_words line = {0};
  if (!only_tests || !w || !word) return;
  heard_notice(&line, ((heard *)w->heard)->tree, word, id);
  size_t length = strlen(line.text);
  int there = 0;
  for (const char *at = lines.text ? lines.text + update : NULL; at && *at && !there;) {
    const char *end = strchrnul(at, '\n');
    there = (size_t)(end - at) == length && !memcmp(at, line.text, length);
    at = *end ? end + 1 : end;
  }
  if (!there && lines.length) heard_write(&lines, "\n");
  if (!there) heard_write(&lines, line.text);
  free(line.text);
}
char *atspi_notices(void) {
  char *all = lines.text ? lines.text : copy("");
  lines = (heard_words){0};
  update = 0;
  return all;
}
// With a value of `type`: a text, a double, an int or another object's path.
static void tell(vui_window *w, int64_t id, const char *name, const char *detail, int32_t a, int32_t b, int type,
                 const void *value) {
  path at;
  iter to, in;
  if (!bus) return;
  DBusMessage *m = event(path_of(at, w, id), SPI "Event.Object", name, detail, a, b, &to);
  if (!m) return;
  write_down(w, id, word_for(name, detail, a));
  if (only_tests && !strcmp(name, "Announcement")) heard_announced(&lines, value, a == 2);
  open(&to, 'v', type == 'o' ? "(so)" : (char[]){(char)type, 0}, &in);
  if (type == 'o') put_object(&in, value);
  else if (type == 's') put_text(&in, value);
  else put(&in, type, value);
  shut(&to, &in);
  send_event(m, &to);
}
static void tell_state(vui_window *w, int64_t id, int state, int on) {
  tell(w, id, "StateChanged", words_state_name(state), on, 0, 'i', &(int32_t){0});
}
static void tell_window(vui_window *w, const char *name) {
  heard *h = w->heard;
  path at;
  iter to, in;
  if (!bus || !counts(w)) return;
  object o = node_of(w, heard_root(h->tree));
  char *title = name_of(&o);
  DBusMessage *m = event(path_of(at, w, o.id), SPI "Event.Window", name, "", 0, 0, &to);
  if (m) {
    open(&to, 'v', "s", &in);
    put_text(&in, title);
    shut(&to, &in);
    send_event(m, &to);
  }
  free(title);
}

static void interfaces(iter *to, const object *o) {
  iter in;
  open(to, 'a', "s", &in);
  put_text(&in, SPI "Accessible");
  if (o->root) {
    put_text(&in, SPI "Application");
  } else {
    put_text(&in, SPI "Component");
    if (many_acts(o->n)) put_text(&in, SPI "Action");
    if (heard_part(o->n, HEARD_VALUE)) put_text(&in, SPI "Value");
  }
  shut(to, &in);
}
static void put_states(iter *to, const object *o) {
  states s = o->root ? 0 : states_of(o);
  iter in;
  open(to, 'a', "u", &in);
  put_uint(&in, (uint32_t)s);
  put_uint(&in, (uint32_t)(s >> 32));
  shut(to, &in);
}
// `at_index`: which of those around it it is.
static void put_item(iter *to, const object *o, int32_t at_index) {
  iter in;
  path at;
  open(to, 'r', NULL, &in);
  put_object(&in, path_of(at, o->w, o->id));
  put_object(&in, ROOT);
  put_object(&in, parent_of(at, o));
  put_int(&in, at_index);
  put_int(&in, children_of(o));
  interfaces(&in, o);
  char *name = o->root ? copy("") : name_of(o), *description = o->root ? copy("") : heard_description(o->h->tree, o->id);
  put_text(&in, o->root ? program_invocation_short_name : name);
  put_uint(&in, o->root ? ROLE_APPLICATION : words_role(o->n));
  put_text(&in, description);
  put_states(&in, o);
  free(name);
  free(description);
  shut(to, &in);
}
static void cached(vui_window *w, int64_t id, int there) {
  iter to;
  path at;
  DBusMessage *m = bus_dbus_message_new_signal(CACHE, SPI "Cache", there ? "AddAccessible" : "RemoveAccessible");
  if (!m) return;
  bus_dbus_message_iter_init_append(m, &to);
  object o = node_of(w, id);
  if (there) put_item(&to, &o, index_of(&o));
  else put_object(&to, path_of(at, w, id));
  send(m);
}

// --- What an update did

static skin *skin_of(const object *o) {
  skin *s = calloc(1, sizeof *s);
  const char *value = heard_part(o->n, HEARD_VALUE);
  if (!s) abort();
  s->is = words_states(o->n);
  s->name = name_of(o);
  s->description = heard_description(o->h->tree, o->id);
  s->in = heard_shown(o->h->tree, o->id, &s->many);
  s->value = value ? *(const double *)(const void *)value : 0;
  return s;
}
static void free_skin(skin *s) {
  if (!s) return;
  free(s->name);
  free(s->description);
  free(s->in);
  free(s);
}
static int has(const int64_t *all, uint32_t many, int64_t id) {
  for (uint32_t i = 0; i < many; i++) if (all[i] == id) return 1;
  return 0;
}
// A reader comes to it now, or no more: a text that is only a button's name is nothing by itself.
static void met(vui_window *w, int64_t id, int is) {
  void **keeps = heard_skin(((heard *)w->heard)->tree, id);
  if (!keeps || (*keeps != NULL) == is) return;
  object o = node_of(w, id);
  cached(w, id, is);
  free_skin(*keeps);
  *keeps = is ? skin_of(&o) : NULL;
}
static void children_changed(vui_window *w, int64_t id, const skin *was, const skin *is) {
  path at;
  // Each place is that at the moment of the notice: so what left is told from the last on.
  for (uint32_t i = was->many; i-- > 0;) {
    if (!has(is->in, is->many, was->in[i])) {
      tell(w, id, "ChildrenChanged", "remove", (int32_t)i, 0, 'o', path_of(at, w, was->in[i]));
      met(w, was->in[i], 0);
    }
  }
  for (uint32_t i = 0; i < is->many; i++) {
    if (!has(was->in, was->many, is->in[i])) {
      tell(w, id, "ChildrenChanged", "add", (int32_t)i, 0, 'o', path_of(at, w, is->in[i]));
      met(w, is->in[i], 1);
    }
  }
}
// Tells what is another now than what `*keeps` says, and keeps that.
static void compare(const object *o, void **keeps) {
  skin *was = *keeps, *is = skin_of(o);
  for (states left = was->is ^ is->is; left; left &= left - 1) {
    int state = __builtin_ctzll(left);
    if (words_state_name(state)) tell_state(o->w, o->id, state, (int)(is->is >> state & 1));
  }
  if (strcmp(was->name, is->name)) tell(o->w, o->id, "PropertyChange", "accessible-name", 0, 0, 's', is->name);
  if (strcmp(was->description, is->description)) {
    tell(o->w, o->id, "PropertyChange", "accessible-description", 0, 0, 's', is->description);
  }
  if (was->value != is->value) tell(o->w, o->id, "PropertyChange", "accessible-value", 0, 0, 'd', &is->value);
  children_changed(o->w, o->id, was, is);
  free_skin(was);
  *keeps = is;
}
static void told(void *context, int64_t id, uint32_t changes, void **keeps) {
  vui_window *w = context;
  heard *h = w->heard;
  if (changes & HEARD_IS_GONE) {
    if (h->whole && *keeps) cached(w, id, 0);
    free_skin(*keeps);
    *keeps = NULL;
    return;
  }
  if (changes & HEARD_NEW_FOCUS) {
    if (h->whole && h->focus && heard_get(h->tree, h->focus)) tell_state(w, h->focus, STATE_FOCUSED, 0);
    if (h->whole && id) tell_state(w, id, STATE_FOCUSED, 1);
    h->focus = id;
    return;
  }
  object o = node_of(w, id);
  int comes_to = o.n->role != HEARD_ROLE_paragraph;
  if (o.n->role == HEARD_ROLE_text && !is_window(&o)) {
    int64_t in = heard_parent(h->tree, id);
    if (!in || in != h->texts_of) h->texts = index_of(&o) >= 0;
    h->texts_of = in;
    comes_to = h->texts;
  }
  if (changes & HEARD_IS_NEW) {
    if (*keeps || !comes_to) return;
    *keeps = skin_of(&o);
    if (h->whole) cached(w, id, 1);
  } else if (*keeps) {
    compare(&o, keeps);
  }
  if (changes & HEARD_NEW_ACTIVE && h->whole) {
    const char *active = heard_part(o.n, HEARD_ACTIVE);
    path at;
    if (active) {
      tell(w, id, "ActiveDescendantChanged", "", 0, 0, 'o', path_of(at, w, *(const int64_t *)(const void *)active));
    }
  }
  // A text is the name of those around it, which didn't change themselves.
  if (!h->whole || !(changes & (HEARD_IS_NEW | HEARD_NEW_NAME | HEARD_NEW_VALUE | HEARD_NEW_CHILDREN))) return;
  // (No more often than there are nodes: a tree with a loop in it would have no end.)
  size_t left = heard_size(h->tree);
  for (int64_t up = heard_parent(h->tree, id); up && left--; up = heard_parent(h->tree, up)) {
    void **theirs = heard_skin(h->tree, up);
    object p = node_of(w, up);
    if (!theirs || !*theirs || !p.n) return;
    char *name = name_of(&p);
    int same = !strcmp(name, ((skin *)*theirs)->name);
    if (!same) tell(w, up, "PropertyChange", "accessible-name", 0, 0, 's', name);
    if (!same) free(((skin *)*theirs)->name), ((skin *)*theirs)->name = name;
    else free(name);
  }
}
static void announce(vui_window *w, const char *text, int urgent) {
  tell(w, heard_root(((heard *)w->heard)->tree), "Announcement", "", urgent ? 2 : 1, 0, 's', text);
}
static void spoken(void *context, const char *text, int urgent) { announce(context, text, urgent); }

// --- A window comes and goes

static void listen(vui_window *w) {
  if (w->heard) return;
  heard *h = calloc(1, sizeof *h);
  if (!h) return;
  h->tree = heard_open();
  w->heard = h;
  vui_event e = vui_event_of(w, VUI_HEARD);
  e.a = 1;
  vui_push(e);
  vui_wake(NULL);
}
static void drop_skin(void *context, int64_t id, uint32_t changes, void **keeps) {
  (void)context, (void)id, (void)changes;
  free_skin(*keeps);
  *keeps = NULL;
}
static void window_left(vui_window *w) {
  heard *h = w->heard;
  path at;
  if (!counts(w)) return;
  object o = node_of(w, heard_root(h->tree));
  tell_window(w, "Destroy");
  tell(NULL, 0, "ChildrenChanged", "remove", index_of(&o), 0, 'o', path_of(at, w, o.id));
}
static void ignore(vui_window *w, int say) {
  heard *h = w->heard;
  if (!h) return;
  if (bus) window_left(w);
  heard_close(h->tree, drop_skin, w);
  free(h);
  w->heard = NULL;
  if (!say) return;
  vui_push(vui_event_of(w, VUI_HEARD));
  vui_wake(NULL);
}
void vui_os_heard(vui_window *w, int32_t what) {
  if (what == VUI_HEARD_OPENED) {
    // A ghost is a test's: it is nobody's to hear.
    if (w->on != &vui_ghosts && !only_tests) bus_watch();
    if (bus && !only_tests && w->on != &vui_ghosts) listen(w);
  }
  if (!w->heard) return;
  heard *h = w->heard;
  int64_t root = heard_root(h->tree);
  if (what == VUI_HEARD_CLOSED) return ignore(w, 0);
  if (!root || !h->whole) return;
  if (what == VUI_HEARD_FOCUS) {
    tell_window(w, w->focused ? "Activate" : "Deactivate");
    tell_state(w, root, STATE_ACTIVE, w->focused);
    // A reader that comes with it has not heard what has the focus in it.
    if (w->focused && h->focus) tell_state(w, h->focus, STATE_FOCUSED, 1);
  }
  if (what == VUI_HEARD_SHOWN) tell_state(w, root, STATE_SHOWING, vui_window_visible(w));
  if (what == VUI_HEARD_TITLE) {
    object o = node_of(w, root);
    void **keeps = heard_skin(h->tree, root);
    if (keeps && *keeps) compare(&o, keeps);
  }
}
void vui_window_heard(vui_window *w, const void *bytes, int64_t length) {
  heard *h = w->heard;
  path at;
  if (!h || length <= 0) return;
  int64_t had = heard_root(h->tree);
  object before = node_of(w, had);
  int32_t place = had ? index_of(&before) : 0;
  update = lines.length;
  h->texts_of = 0;
  if (!heard_take(h->tree, bytes, (size_t)length, told, spoken, w)) return;
  int64_t has_now = heard_root(h->tree);
  if (h->whole && had == has_now) return;
  if (h->whole && had) tell(NULL, 0, "ChildrenChanged", "remove", place, 0, 'o', path_of(at, w, had));
  if (!has_now) return;
  // The first one, or another than before: a reader asks for all of it once it knows of the window.
  h->whole = 1;
  object o = node_of(w, heard_root(h->tree));
  tell(NULL, 0, "ChildrenChanged", "add", index_of(&o), 0, 'o', path_of(at, w, o.id));
  tell_window(w, "Create");
  if (w->focused) tell_window(w, "Activate");
  if (w->focused && h->focus) tell_state(w, h->focus, STATE_FOCUSED, 1);
}
void vui_window_announce(vui_window *w, const char *text, int32_t urgent) {
  if (w->heard && counts(w)) announce(w, text, urgent);
}

// --- Answers

typedef struct {
  const object *o;
  iter in;       // what was given with the question
  int more;      // there is something in it still
  iter to;       // the answer
  int refused;   // it was given something else than it wants
} question;
static double number_in(question *q) {
  int type = q->more ? bus_dbus_message_iter_get_arg_type(&q->in) : 0;
  union { int32_t i; uint32_t u; double d; } v = {0};
  if (type != 'i' && type != 'u' && type != 'd') return q->refused = 1, 0;
  bus_dbus_message_iter_get_basic(&q->in, &v);
  q->more = (int)bus_dbus_message_iter_next(&q->in);
  return type == 'i' ? v.i : type == 'u' ? v.u : v.d;
}
// A whole one. Any program on the bus may send any number: what an int can't hold is the nearest that it can.
static int32_t whole(double v) { return v != v ? 0 : v >= INT32_MAX ? INT32_MAX : v <= INT32_MIN ? INT32_MIN : (int32_t)v; }
static int32_t int_in(question *q) { return whole(number_in(q)); }
static const char *text_in(question *q) {
  const char *text = "";
  if (!q->more || bus_dbus_message_iter_get_arg_type(&q->in) != 's') return q->refused = 1, text;
  bus_dbus_message_iter_get_basic(&q->in, &text);
  q->more = (int)bus_dbus_message_iter_next(&q->in);
  return text;
}

static void put_children(question *q) {
  iter in;
  path at;
  const object *o = q->o;
  uint32_t many = 0;
  open(&q->to, 'a', "(so)", &in);
  int64_t *all = o->root ? NULL : heard_shown(o->h->tree, o->id, &many);
  for (uint32_t i = 0; i < many; i++) put_object(&in, path_of(at, o->w, all[i]));
  free(all);
  for (vui_window *w = o->root ? vui_windows : NULL; w; w = w->next) {
    if (counts(w)) put_object(&in, path_of(at, w, heard_root(((heard *)w->heard)->tree)));
  }
  shut(&q->to, &in);
}
static void put_attribute(void *context, const char *name, const char *value) {
  iter in;
  open(context, 'e', NULL, &in);
  put_text(&in, name);
  put_text(&in, value);
  shut(context, &in);
}
static void put_attributes(question *q) {
  iter in;
  open(&q->to, 'a', "{ss}", &in);
  put_attribute(&in, "toolkit", "velvet");
  if (!q->o->root) {
    words_attributes(q->o->n, put_attribute, &in);
    // How many there are of it, which only the one around it says.
    const heard_node *around = heard_get(q->o->h->tree, heard_parent(q->o->h->tree, q->o->id));
    const char *many = around && heard_part(q->o->n, HEARD_INDEX) ? heard_part(around, HEARD_COUNT) : NULL;
    char words[16];
    if (many) {
      snprintf(words, sizeof words, "%d", *(const int32_t *)(const void *)many);
      put_attribute(&in, "setsize", words);
    }
  }
  shut(&q->to, &in);
}
static void put_relation(iter *to, const object *o, uint32_t kind, const int64_t *all, uint32_t many) {
  iter in, list;
  path at;
  if (!many) return;
  open(to, 'r', NULL, &in);
  put_uint(&in, kind);
  open(&in, 'a', "(so)", &list);
  for (uint32_t i = 0; i < many; i++) if (heard_get(o->h->tree, all[i])) put_object(&list, path_of(at, o->w, all[i]));
  shut(&in, &list);
  shut(to, &in);
}
static void put_relations(question *q) {
  iter in;
  open(&q->to, 'a', "(ua(so))", &in);
  if (!q->o->root) {
    uint32_t many;
    const int64_t *all = heard_list(q->o->n, HEARD_LABELLED_BY, &many);
    put_relation(&in, q->o, RELATION_LABELLED_BY, all, many);
    all = heard_list(q->o->n, HEARD_DESCRIBED_BY, &many);
    put_relation(&in, q->o, RELATION_DESCRIBED_BY, all, many);
    all = (const int64_t *)(const void *)heard_part(q->o->n, HEARD_ACTIVE);
    put_relation(&in, q->o, RELATION_CONTROLLER_FOR, all, all != NULL);
  }
  shut(&q->to, &in);
}
static uint32_t role_of(const object *o) { return o->root ? ROLE_APPLICATION : words_role(o->n); }

// Gives 0 for what it doesn't have.
static int accessible(question *q, const char *what) {
  path at;
  if (!strcmp(what, "GetChildAtIndex")) put_object(&q->to, child_of(at, q->o, int_in(q)));
  else if (!strcmp(what, "GetChildren")) put_children(q);
  else if (!strcmp(what, "GetIndexInParent")) put_int(&q->to, index_of(q->o));
  else if (!strcmp(what, "GetRelationSet")) put_relations(q);
  else if (!strcmp(what, "GetRole")) put_uint(&q->to, role_of(q->o));
  else if (!strcmp(what, "GetRoleName")) put_text(&q->to, words_role_name(role_of(q->o)));
  else if (!strcmp(what, "GetLocalizedRoleName")) put_text(&q->to, words_role_name(role_of(q->o)));
  else if (!strcmp(what, "GetState")) put_states(&q->to, q->o);
  else if (!strcmp(what, "GetAttributes")) put_attributes(q);
  else if (!strcmp(what, "GetApplication")) put_object(&q->to, ROOT);
  else if (!strcmp(what, "GetInterfaces")) interfaces(&q->to, q->o);
  else return 0;
  return 1;
}
static int component(question *q, const char *what) {
  const object *o = q->o;
  int32_t box[4];
  double x, y;
  path at;
  if (!strcmp(what, "GetExtents")) {
    iter in;
    box_of(o, (uint32_t)int_in(q), box);
    open(&q->to, 'r', NULL, &in);
    for (int i = 0; i < 4; i++) put_int(&in, box[i]);
    shut(&q->to, &in);
  } else if (!strcmp(what, "GetPosition")) {
    box_of(o, (uint32_t)int_in(q), box);
    put_int(&q->to, box[0]);
    put_int(&q->to, box[1]);
  } else if (!strcmp(what, "GetSize")) {
    box_of(o, WINDOW, box);
    put_int(&q->to, box[2]);
    put_int(&q->to, box[3]);
  } else if (!strcmp(what, "Contains")) {
    int32_t px = int_in(q), py = int_in(q);
    box_of(o, (uint32_t)int_in(q), box);
    put_bool(&q->to, px >= box[0] && py >= box[1] && px < box[0] + box[2] && py < box[1] + box[3]);
  } else if (!strcmp(what, "GetAccessibleAtPoint")) {
    int32_t px = int_in(q), py = int_in(q);
    place_of(o, (uint32_t)int_in(q), px, py, &x, &y);
    int64_t found = heard_at(o->h->tree, x, y);
    put_object(&q->to, found ? path_of(at, o->w, found) : NOBODY);
  } else if (!strcmp(what, "GetLayer")) {
    put_uint(&q->to, is_window(o) ? 7 : 3); // a window, or what is in one
  } else if (!strcmp(what, "GetMDIZOrder")) {
    put(&q->to, 'n', &(int16_t){0});
  } else if (!strcmp(what, "GetAlpha")) {
    put_double(&q->to, 1);
  } else if (!strcmp(what, "GrabFocus")) {
    put_bool(&q->to, ask(o, VUI_ASK_FOCUS, 0, 0));
  } else if (!strcmp(what, "ScrollTo")) {
    put_bool(&q->to, ask(o, VUI_ASK_SHOW, 0, 0));
  } else if (!strcmp(what, "ScrollToPoint") || !strcmp(what, "SetExtents") || !strcmp(what, "SetPosition") ||
             !strcmp(what, "SetSize")) {
    put_bool(&q->to, 0);
  } else {
    return 0;
  }
  return 1;
}
static int action(question *q, const char *what) {
  const object *o = q->o;
  if (!strcmp(what, "GetActions")) {
    iter in, one;
    int32_t many = many_acts(o->n);
    open(&q->to, 'a', "(sss)", &in);
    for (int32_t i = 0; i < many; i++) {
      open(&in, 'r', NULL, &one);
      put_text(&one, act_at(o->n, i).name);
      put_text(&one, "");
      put_text(&one, "");
      shut(&in, &one);
    }
    shut(&q->to, &in);
    return 1;
  }
  int name = !strcmp(what, "GetName") || !strcmp(what, "GetLocalizedName");
  if (!name && strcmp(what, "GetDescription") && strcmp(what, "GetKeyBinding") && strcmp(what, "DoAction")) return 0;
  act a = act_at(o->n, int_in(q));
  if (!strcmp(what, "DoAction")) put_bool(&q->to, !q->refused && a.ask && ask(o, a.ask, a.which, 0));
  else put_text(&q->to, name ? a.name : "");
  return 1;
}

static void variant(iter *to, int type, const void *value) {
  iter in;
  open(to, 'v', (char[]){(char)type, 0}, &in);
  if (type == 's') put_text(&in, value);
  else put(&in, type, value);
  shut(to, &in);
}
static double number_of(const object *o, uint32_t part) {
  const char *at = heard_part(o->n, part);
  return at ? *(const double *)(const void *)at : 0;
}
static const char *const props[] = {SPI "Accessible", "Name", "Description", "Parent", "ChildCount", "Locale",
                                    "AccessibleId", "HelpText", NULL,
                                    SPI "Application", "ToolkitName", "Version", "ToolkitVersion", "AtspiVersion", "Id",
                                    NULL,
                                    SPI "Action", "NActions", NULL,
                                    SPI "Value", "MinimumValue", "MaximumValue", "MinimumIncrement", "CurrentValue", "Text",
                                    NULL, NULL};
static int has_interface(const object *o, const char *name) {
  if (!strcmp(name, SPI "Accessible")) return 1;
  if (!strcmp(name, SPI "Application")) return o->root;
  if (o->root) return 0;
  if (!strcmp(name, SPI "Component")) return 1;
  if (!strcmp(name, SPI "Action")) return many_acts(o->n) > 0;
  return !strcmp(name, SPI "Value") && heard_part(o->n, HEARD_VALUE);
}
// Its value as a variant. 0: there is no such property.
static int property(iter *to, const object *o, const char *of, const char *name) {
  if (!has_interface(o, of)) return 0;
#define IS(i, n) (!strcmp(of, SPI i) && !strcmp(name, n))
  if (IS("Accessible", "Parent")) {
    iter in;
    path at;
    open(to, 'v', "(so)", &in);
    put_object(&in, parent_of(at, o));
    shut(to, &in);
  } else if (IS("Accessible", "Name") || IS("Accessible", "Description")) {
    char *text = o->root ? copy(name[0] == 'N' ? program_invocation_short_name : "")
                         : name[0] == 'N' ? name_of(o) : heard_description(o->h->tree, o->id);
    variant(to, 's', text);
    free(text);
  } else if (IS("Accessible", "ChildCount")) {
    variant(to, 'i', &(int32_t){children_of(o)});
  } else if (IS("Accessible", "Locale") || IS("Accessible", "AccessibleId") || IS("Accessible", "HelpText") ||
             IS("Application", "Version") || IS("Application", "ToolkitVersion")) {
    variant(to, 's', "");
  } else if (IS("Application", "ToolkitName")) {
    variant(to, 's', "velvet");
  } else if (IS("Application", "AtspiVersion")) {
    variant(to, 's', "2.1");
  } else if (IS("Application", "Id")) {
    variant(to, 'i', &application);
  } else if (IS("Action", "NActions")) {
    variant(to, 'i', &(int32_t){many_acts(o->n)});
  } else if (IS("Value", "MinimumValue")) {
    variant(to, 'd', &(double){number_of(o, HEARD_MIN)});
  } else if (IS("Value", "MaximumValue")) {
    variant(to, 'd', &(double){number_of(o, HEARD_MAX)});
  } else if (IS("Value", "MinimumIncrement")) {
    variant(to, 'd', &(double){number_of(o, HEARD_STEP)});
  } else if (IS("Value", "CurrentValue")) {
    variant(to, 'd', &(double){number_of(o, HEARD_VALUE)});
  } else if (IS("Value", "Text")) {
    uint32_t bytes;
    const char *text = heard_text(o->n, HEARD_VALUE_TEXT, &bytes);
    variant(to, 's', text ? text : "");
  } else {
    return 0;
  }
  return 1;
#undef IS
}
static int properties(question *q, const char *what) {
  const char *of = text_in(q);
  if (!strcmp(what, "Get")) return property(&q->to, q->o, of, text_in(q)) || (q->refused = 1);
  if (!strcmp(what, "GetAll")) {
    iter in, one;
    open(&q->to, 'a', "{sv}", &in);
    for (const char *const *p = props; *p; p++) {
      int this = !strcmp(*p, of) && has_interface(q->o, of);
      while (*++p) {
        if (!this) continue;
        open(&in, 'e', NULL, &one);
        put_text(&one, *p);
        property(&one, q->o, of, *p);
        shut(&in, &one);
      }
    }
    shut(&q->to, &in);
    return 1;
  }
  if (strcmp(what, "Set")) return 0;
  const char *name = text_in(q);
  iter value = q->in;
  if (!q->more || bus_dbus_message_iter_get_arg_type(&value) != 'v') return q->refused = 1;
  bus_dbus_message_iter_recurse(&value, &q->in);
  double v = number_in(q);
  if (q->refused) return 1;
  if (q->o->root && !strcmp(name, "Id")) application = whole(v);
  else if (q->o->root || strcmp(name, "CurrentValue") || !isfinite(v) ||
           !ask(q->o, VUI_ASK_SET_NUMBER, 0, v)) q->refused = 1;
  return 1;
}
static void put_all(iter *to) {
  iter in;
  object root = {.root = 1};
  open(to, 'a', ITEM, &in);
  put_item(&in, &root, -1);
  for (vui_window *w = vui_windows; w; w = w->next) {
    if (!counts(w)) continue;
    heard *h = w->heard;
    // In the order in which they are read, without calling oneself: a list of those still to come.
    size_t many = 1, room = 64, left = heard_size(h->tree);
    struct to_come { int64_t id; int32_t at; } *next = malloc(room * sizeof *next);
    if (!next) abort();
    object window = node_of(w, heard_root(h->tree));
    next[0] = (struct to_come){window.id, index_of(&window)};
    while (many && left--) {
      int32_t place = next[--many].at;
      object o = node_of(w, next[many].id);
      uint32_t more;
      if (!o.n) continue;
      put_item(&in, &o, place);
      int64_t *shown = heard_shown(h->tree, o.id, &more);
      if (many + more > room) {
        next = realloc(next, (room = (many + more) * 2) * sizeof *next);
        if (!next) abort();
      }
      for (uint32_t i = more; i-- > 0;) next[many++] = (struct to_come){shown[i], (int32_t)i};
      free(shown);
    }
    free(next);
  }
  shut(to, &in);
}

static int starts(const char *text, const char *with) { return !strncmp(text, with, strlen(with)); }
static int answer(question *q, const char *at, const char *of, const char *what) {
  if (!strcmp(of, "org.freedesktop.DBus.Peer")) return !strcmp(what, "Ping");
  if (!strcmp(at, CACHE)) {
    if (strcmp(of, SPI "Cache") || strcmp(what, "GetItems")) return 0;
    put_all(&q->to);
    return 1;
  }
  if (!q->o->root && !q->o->n) return 0;
  if (!strcmp(of, PROPERTIES)) return properties(q, what);
  if (!starts(of, SPI) || !has_interface(q->o, of)) return 0;
  of += strlen(SPI);
  if (!strcmp(of, "Accessible")) return accessible(q, what);
  if (!strcmp(of, "Component")) return component(q, what);
  if (!strcmp(of, "Action")) return action(q, what);
  if (strcmp(of, "Application") || strcmp(what, "GetLocale")) return 0;
  put_text(&q->to, "");
  return 1;
}
void atspi_take(DBusMessage *m) {
  if (bus_dbus_message_get_type(m) != BUS_CALL) return;
  const char *at = bus_dbus_message_get_path(m), *of = bus_dbus_message_get_interface(m);
  const char *what = bus_dbus_message_get_member(m);
  DBusMessage *to = bus_dbus_message_new_method_return(m);
  if (!to) return;
  object o = object_at(at ? at : "");
  question q = {.o = &o};
  q.more = (int)bus_dbus_message_iter_init(m, &q.in);
  bus_dbus_message_iter_init_append(to, &q.to);
  int known = answer(&q, at ? at : "", of ? of : "", what ? what : "");
  if (!known || q.refused) {
    bus_dbus_message_unref(to);
    // One that is gone is no fault of anybody's: a reader asks for what it knew a moment ago.
    int there = o.root || o.n || (at && !strcmp(at, CACHE));
    to = bus_dbus_message_new_error(m, !there   ? "org.freedesktop.DBus.Error.UnknownObject"
                                       : !known ? "org.freedesktop.DBus.Error.UnknownMethod"
                                                : "org.freedesktop.DBus.Error.InvalidArgs", "");
  }
  if (bus_dbus_message_get_no_reply(m)) bus_dbus_message_unref(to);
  else send(to);
}

void atspi_begin(DBusConnection *with) {
  bus = with;
  // We are there. (The answer is the desktop, which nobody here needs.)
  iter to;
  DBusMessage *m = bus_dbus_message_new_method_call(SPI "Registry", ROOT, SPI "Socket", "Embed");
  if (m) {
    bus_dbus_message_iter_init_append(m, &to);
    put_object(&to, ROOT);
    send(m);
  }
  if (only_tests) return; // `vui_test_reader` says to whom
  for (vui_window *w = vui_windows; w; w = w->next) if (w->on != &vui_ghosts) listen(w);
}
void atspi_end(void) {
  bus = NULL;
  for (vui_window *w = vui_windows; w; w = w->next) ignore(w, 1);
}
void atspi_only_tests(void) { only_tests = 1; }
void atspi_listen(vui_window *w, int on) {
  if (on) listen(w);
  else ignore(w, 1);
}
