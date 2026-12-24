// Tests: a reader that asks as Orca does, over a bus started for the test alone, never the user's. It plays the registry,
// and is in the same process as the window: while it waits for an answer it has the adapter read the bus.
#define _GNU_SOURCE
#include "atspi.h"

#include <fcntl.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "field.h"
#include "words.h"

#define SPI "org.a11y.atspi."
extern char **environ;
static DBusConnection *client;
static int held = -1; // the bus lives while this end of a pipe is open: so it goes with the process, however that ends
static char *spoken;
static char address[256]; // the bus's
typedef DBusMessageIter iter;

static void add(char **to, const char *text) {
  size_t had = *to ? strlen(*to) : 0;
  *to = realloc(*to, had + strlen(text) + 2);
  if (!*to) abort();
  sprintf(*to + had, "%s%s", had ? "\n" : "", text);
}
static int next_is(iter *at, int type) { return bus_dbus_message_iter_get_arg_type(at) == type; }
static const char *text_at(iter *at) {
  const char *text = "";
  int type = bus_dbus_message_iter_get_arg_type(at);
  if (type == 's' || type == 'o') bus_dbus_message_iter_get_basic(at, &text);
  bus_dbus_message_iter_next(at);
  return text;
}

// The registry's part, and what is announced.
static void serve(DBusMessage *m) {
  iter at, in;
  if (bus_dbus_message_get_type(m) == BUS_CALL) {
    DBusMessage *to = bus_dbus_message_new_method_return(m);
    const char *root = "/org/a11y/atspi/accessible/root", *me = bus_dbus_bus_get_unique_name(client);
    bus_dbus_message_iter_init_append(to, &at);
    bus_dbus_message_iter_open_container(&at, 'r', NULL, &in);
    bus_dbus_message_iter_append_basic(&in, 's', &me);
    bus_dbus_message_iter_append_basic(&in, 'o', &root);
    bus_dbus_message_iter_close_container(&at, &in);
    bus_dbus_connection_send(client, to, NULL);
    bus_dbus_message_unref(to);
  } else if (bus_dbus_message_is_signal(m, SPI "Event.Object", "Announcement") && bus_dbus_message_iter_init(m, &at)) {
    int32_t urgent = 0;
    bus_dbus_message_iter_next(&at);
    bus_dbus_message_iter_get_basic(&at, &urgent);
    for (int i = 0; i < 2; i++) bus_dbus_message_iter_next(&at);
    if (!next_is(&at, 'v')) return;
    bus_dbus_message_iter_recurse(&at, &in);
    char *line = NULL;
    if (asprintf(&line, "%s%s", urgent == 2 ? "! " : "", text_at(&in)) > 0) add(&spoken, line);
    free(line);
  }
}
// Sends `m`, and waits for what comes back. NULL: it was refused, or nothing came for 5 s.
static DBusMessage *wait_for(DBusMessage *m) {
  uint32_t number;
  bus_dbus_connection_send(client, m, &number);
  bus_dbus_message_unref(m);
  for (double until = vui_now() + 5; vui_now() < until;) {
    bus_read();
    bus_dbus_connection_read_write(client, 1);
    for (DBusMessage *got; (got = bus_dbus_connection_pop_message(client));) {
      int type = bus_dbus_message_get_type(got);
      if ((type == BUS_RETURN || type == BUS_ERROR) && bus_dbus_message_get_reply_serial(got) == number) {
        if (type == BUS_RETURN) return got;
        bus_dbus_message_unref(got);
        return NULL;
      }
      serve(got);
      bus_dbus_message_unref(got);
    }
  }
  return NULL;
}

// A question to the object at `path`; what goes with it by the letters of `types`: 's', 'i', 'u', 'v' for a double in one.
typedef struct {
  const char *text[2];
  int32_t number[3];
  double value;
} given;
static DBusMessage *question(const char *path, const char *of, const char *what, const char *types, given g) {
  DBusMessage *m = bus_dbus_message_new_method_call(bus_name(), path, of, what);
  iter at, in;
  int texts = 0, numbers = 0;
  bus_dbus_message_iter_init_append(m, &at);
  for (; *types; types++) {
    if (*types == 's') bus_dbus_message_iter_append_basic(&at, 's', &g.text[texts++]);
    if (*types == 'i' || *types == 'u') bus_dbus_message_iter_append_basic(&at, *types, &g.number[numbers++]);
    if (*types != 'v') continue;
    bus_dbus_message_iter_open_container(&at, 'v', "d", &in);
    bus_dbus_message_iter_append_basic(&in, 'd', &g.value);
    bus_dbus_message_iter_close_container(&at, &in);
  }
  return wait_for(m);
}
static DBusMessage *ask(const char *path, const char *of, const char *what, iter *at) {
  DBusMessage *m = question(path, of, what, "", (given){0});
  if (m) bus_dbus_message_iter_init(m, at);
  return m;
}
// A property's value; NULL: there is none.
static DBusMessage *property(const char *path, const char *of, const char *name, iter *value) {
  iter at;
  DBusMessage *m = question(path, "org.freedesktop.DBus.Properties", "Get", "ss", (given){.text = {of, name}});
  if (!m) return NULL;
  bus_dbus_message_iter_init(m, &at);
  bus_dbus_message_iter_recurse(&at, value);
  return m;
}
static char *text_of(const char *path, const char *of, const char *name) {
  iter value;
  DBusMessage *m = property(path, of, name, &value);
  const char *text = m ? text_at(&value) : "";
  char *to = strcpy(malloc(strlen(text) + 1), text);
  if (m) bus_dbus_message_unref(m);
  return to;
}
// A field's text, from malloc, and its selection in characters, the caret at `to`, -1: none. NULL: it has no text.
static char *field_at(const char *path, long *from, long *to) {
  iter value, at;
  int32_t caret = -1, some = 0, two[2] = {0, 0};
  DBusMessage *m = property(path, SPI "Text", "CaretOffset", &value);
  if (!m) return NULL;
  bus_dbus_message_iter_get_basic(&value, &caret);
  bus_dbus_message_unref(m);
  if (!(m = question(path, SPI "Text", "GetText", "ii", (given){.number = {0, -1}}))) return NULL;
  bus_dbus_message_iter_init(m, &at);
  const char *text = text_at(&at);
  char *kept = strcpy(malloc(strlen(text) + 1), text);
  bus_dbus_message_unref(m);
  if ((m = ask(path, SPI "Text", "GetNSelections", &at))) {
    bus_dbus_message_iter_get_basic(&at, &some);
    bus_dbus_message_unref(m);
  }
  *from = *to = caret;
  if (some && (m = question(path, SPI "Text", "GetSelection", "i", (given){.number = {0}}))) {
    bus_dbus_message_iter_init(m, &at);
    for (int i = 0; i < 2; i++, bus_dbus_message_iter_next(&at)) bus_dbus_message_iter_get_basic(&at, &two[i]);
    *from = two[0] == caret ? two[1] : two[0];
    bus_dbus_message_unref(m);
  }
  return kept;
}
static int number_of(const char *path, const char *name, double *to) {
  iter value;
  DBusMessage *m = property(path, SPI "Value", name, &value);
  if (!m) return 0;
  if (next_is(&value, 'd')) bus_dbus_message_iter_get_basic(&value, to);
  bus_dbus_message_unref(m);
  return 1;
}

// The node at `path` in the words of packages/a11y.
typedef struct {
  heard_said said;
  char *name, *description, *active, *text, *kept[8];
  char *acts[32];
  states is;
  int32_t place; // among those around it
} node;
static void learn(node *n, const char *name, const char *value) {
  static const char *const names[] = {"xml-roles", "placeholder-text", "valuetext", "haspopup", "sort", "live",
                                      "keyshortcuts"};
  heard_said *s = &n->said;
  const char **const to[] = {&s->role, &s->placeholder, &s->said, &s->popup, &s->sorted, &s->live, &s->keys};
  for (int i = 0; i < 7; i++) if (!strcmp(name, names[i])) *to[i] = n->kept[i] = strcpy(malloc(strlen(value) + 1), value);
  if (!strcmp(name, "level")) n->said.has_level = 1, n->said.level = atoi(value);
  if (!strcmp(name, "posinset")) n->said.has_index = 1, n->said.index = atoi(value) - 1;
  if (!strcmp(name, "child-item-count")) n->said.has_count = 1, n->said.count = atoi(value);
  if (!strcmp(name, "valuemin")) n->said.has_min = 1;
  if (!strcmp(name, "valuemax")) n->said.has_max = 1;
}
// What the interface gives is asked for piece by piece, as a reader without a cache does.
static void look(node *n, const char *path) {
  iter at, in, one;
  memset(n, 0, sizeof *n);
  n->said.role = "nothing";
  DBusMessage *m = ask(path, SPI "Accessible", "GetAttributes", &at);
  if (m) {
    for (bus_dbus_message_iter_recurse(&at, &in); next_is(&in, 'e'); bus_dbus_message_iter_next(&in)) {
      bus_dbus_message_iter_recurse(&in, &one);
      const char *name = text_at(&one);
      learn(n, name, text_at(&one));
    }
    bus_dbus_message_unref(m);
  }
  uint32_t two[2] = {0, 0}, role = 0;
  if ((m = ask(path, SPI "Accessible", "GetIndexInParent", &at))) {
    bus_dbus_message_iter_get_basic(&at, &n->place);
    bus_dbus_message_unref(m);
  }
  if ((m = ask(path, SPI "Accessible", "GetState", &at))) {
    bus_dbus_message_iter_recurse(&at, &in);
    for (int i = 0; i < 2 && next_is(&in, 'u'); i++, bus_dbus_message_iter_next(&in)) {
      bus_dbus_message_iter_get_basic(&in, &two[i]);
    }
    bus_dbus_message_unref(m);
  }
  if ((m = ask(path, SPI "Accessible", "GetRole", &at))) {
    bus_dbus_message_iter_get_basic(&at, &role);
    bus_dbus_message_unref(m);
  }
  n->is = two[0] | (states)two[1] << 32;
#define HAS(name) ((int)(n->is >> STATE_##name & 1))
  heard_said *s = &n->said;
  int toggles = role == ROLE_TOGGLE_BUTTON;
  s->checked = HAS(INDETERMINATE) ? 3 : HAS(CHECKED) || HAS(PRESSED) ? 2 : HAS(CHECKABLE) || toggles ? 1 : 0;
  s->expanded = HAS(EXPANDED) ? 2 : HAS(EXPANDABLE) ? 1 : 0;
  s->selected = HAS(SELECTED) ? 2 : HAS(SELECTABLE) ? 1 : 0;
  s->busy = HAS(BUSY);
  s->disabled = !HAS(ENABLED);
  s->invalid = HAS(INVALID_ENTRY);
  s->required = HAS(REQUIRED);
  s->read_only = HAS(READ_ONLY);
  s->modal = HAS(MODAL);
  s->multiple = HAS(MULTISELECTABLE);
  s->multiline = HAS(MULTI_LINE);
  s->secret = role == ROLE_PASSWORD_TEXT;
  s->focused = HAS(FOCUSED);
  s->turned = HAS(HORIZONTAL) ? "horizontal" : HAS(VERTICAL) ? "vertical" : NULL;
  s->name = n->name = text_of(path, SPI "Accessible", "Name");
  s->description = n->description = text_of(path, SPI "Accessible", "Description");
  long from, to;
  s->text = n->text = field_at(path, &from, &to);
  s->has_selection = n->text && to >= 0;
  if (s->has_selection) s->from = field_to_units(n->text, from), s->to = field_to_units(n->text, to);
  // One that is empty and has no caret is as one of which no text was told.
  if (!s->has_selection && n->text && !*n->text) s->text = NULL;
  // What a combobox shows is its value, or a text in it: said once is enough.
  if (!s->has_selection && s->role && !strcmp(s->role, "combobox") && !HAS(EDITABLE)) s->text = NULL;
  s->has_value = number_of(path, "CurrentValue", &s->value);
  if (s->has_value) {
    number_of(path, "MinimumValue", &s->min);
    number_of(path, "MaximumValue", &s->max);
    number_of(path, "MinimumIncrement", &s->step);
    s->has_step = s->step != 0;
  }
  if ((m = ask(path, SPI "Accessible", "GetRelationSet", &at))) {
    for (bus_dbus_message_iter_recurse(&at, &in); next_is(&in, 'r'); bus_dbus_message_iter_next(&in)) {
      iter list, two_of;
      uint32_t kind = 0;
      bus_dbus_message_iter_recurse(&in, &one);
      bus_dbus_message_iter_get_basic(&one, &kind);
      bus_dbus_message_iter_next(&one);
      bus_dbus_message_iter_recurse(&one, &list);
      if (kind != RELATION_CONTROLLER_FOR || !next_is(&list, 'r')) continue;
      bus_dbus_message_iter_recurse(&list, &two_of);
      text_at(&two_of);
      s->active = n->active = text_of(text_at(&two_of), SPI "Accessible", "Name");
    }
    bus_dbus_message_unref(m);
  }
  // Those of the app's own are the ones that aren't ours.
  if ((m = ask(path, SPI "Action", "GetActions", &at))) {
    for (bus_dbus_message_iter_recurse(&at, &in); next_is(&in, 'r'); bus_dbus_message_iter_next(&in)) {
      bus_dbus_message_iter_recurse(&in, &one);
      const char *name = text_at(&one);
      if (atspi_act_is_ours(name) || s->many_actions == 32) continue;
      n->acts[s->many_actions++] = strcpy(malloc(strlen(name) + 1), name);
    }
    s->actions = (const char *const *)n->acts;
    bus_dbus_message_unref(m);
  }
}
static void forget(node *n) {
  free(n->name);
  free(n->description);
  free(n->active);
  free(n->text);
  for (int i = 0; i < 8; i++) free(n->kept[i]);
  for (int i = 0; i < 32; i++) free(n->acts[i]);
}

// The items of the cache, to be compared with what each node says by itself.
static DBusMessage *cache;
static void check(heard_words *out, const char *path, const node *n) {
  iter all, in, of;
  bus_dbus_message_iter_init(cache, &all);
  for (bus_dbus_message_iter_recurse(&all, &in); next_is(&in, 'r'); bus_dbus_message_iter_next(&in)) {
    iter object;
    bus_dbus_message_iter_recurse(&in, &of);
    bus_dbus_message_iter_recurse(&of, &object);
    text_at(&object);
    if (strcmp(text_at(&object), path)) continue;
    int32_t place = -1;
    for (int i = 0; i < 3; i++) bus_dbus_message_iter_next(&of);
    bus_dbus_message_iter_get_basic(&of, &place);
    if (place != n->place) heard_write(out, " BUT ANOTHER PLACE IN THE CACHE");
    for (int i = 0; i < 3; i++) bus_dbus_message_iter_next(&of); // to its name
    const char *name = text_at(&of);
    uint32_t role, two[2] = {0, 0};
    bus_dbus_message_iter_get_basic(&of, &role);
    bus_dbus_message_iter_next(&of);
    const char *description = text_at(&of);
    bus_dbus_message_iter_recurse(&of, &object);
    for (int i = 0; i < 2; i++, bus_dbus_message_iter_next(&object)) bus_dbus_message_iter_get_basic(&object, &two[i]);
    if (strcmp(name, n->name)) heard_write(out, " BUT ANOTHER NAME IN THE CACHE");
    if (strcmp(description, n->description)) heard_write(out, " BUT ANOTHER DESCRIPTION IN THE CACHE");
    if ((two[0] | (states)two[1] << 32) != n->is) heard_write(out, " BUT OTHER STATES IN THE CACHE");
    return;
  }
  heard_write(out, " BUT NOT IN THE CACHE");
}

static void walk(heard_words *out, const char *path, int depth, int boxes) {
  node n;
  iter at, in, one;
  look(&n, path);
  if (boxes) {
    double box[4] = {0};
    DBusMessage *m = question(path, SPI "Component", "GetExtents", "u", (given){.number = {1}});
    if (m) {
      bus_dbus_message_iter_init(m, &at);
      bus_dbus_message_iter_recurse(&at, &in);
      for (int i = 0; i < 4 && next_is(&in, 'i'); i++, bus_dbus_message_iter_next(&in)) {
        int32_t v;
        bus_dbus_message_iter_get_basic(&in, &v);
        box[i] = v;
      }
      bus_dbus_message_unref(m);
    }
    heard_box_line(out, depth, n.said.role, n.name, box);
  } else {
    heard_line(out, depth, &n.said);
    check(out, path, &n);
  }
  forget(&n);
  DBusMessage *m = ask(path, SPI "Accessible", "GetChildren", &at);
  if (!m) return;
  for (bus_dbus_message_iter_recurse(&at, &in); next_is(&in, 'r'); bus_dbus_message_iter_next(&in)) {
    bus_dbus_message_iter_recurse(&in, &one);
    text_at(&one);
    walk(out, text_at(&one), depth + 1, boxes);
  }
  bus_dbus_message_unref(m);
}
// The window's node, by its number among the application's children. From malloc; NULL: it isn't there.
static char *window_path(vui_window *w) {
  iter at, in, one;
  char begin[96], *found = NULL;
  snprintf(begin, sizeof begin, "/org/a11y/atspi/accessible/%lld/", (long long)w->number);
  DBusMessage *m = ask("/org/a11y/atspi/accessible/root", SPI "Accessible", "GetChildren", &at);
  if (!m) return NULL;
  for (bus_dbus_message_iter_recurse(&at, &in); next_is(&in, 'r'); bus_dbus_message_iter_next(&in)) {
    bus_dbus_message_iter_recurse(&in, &one);
    text_at(&one);
    const char *path = text_at(&one);
    if (!strncmp(path, begin, strlen(begin))) found = strcpy(malloc(strlen(path) + 1), path);
  }
  bus_dbus_message_unref(m);
  return found;
}
static const char *all_of(vui_window *w, int boxes) {
  static heard_words out;
  iter at;
  free(out.text);
  out = (heard_words){0};
  if (!client) return NULL;
  cache = ask("/org/a11y/atspi/cache", SPI "Cache", "GetItems", &at);
  char *path = cache ? window_path(w) : NULL;
  if (path) walk(&out, path, 0, boxes);
  free(path);
  if (cache) bus_dbus_message_unref(cache);
  cache = NULL;
  return out.text ? out.text : "";
}
static int has_reader(void);
const char *vui_test_hears(vui_window *w) { return has_reader() ? all_of(w, 0) : NULL; }
const char *vui_test_hears_boxes(vui_window *w) { return has_reader() ? all_of(w, 1) : NULL; }
const char *vui_test_notices(vui_window *w) {
  static char *last;
  (void)w;
  if (!has_reader()) return NULL;
  free(last);
  return last = atspi_notices();
}
const char *vui_test_announced(vui_window *w) {
  static char *last;
  iter at;
  if (!client) return NULL;
  // What the adapter answers now comes after all that it has told.
  DBusMessage *m = ask("/org/a11y/atspi/accessible/root", "org.freedesktop.DBus.Peer", "Ping", &at);
  if (m) bus_dbus_message_unref(m);
  (void)w;
  free(last);
  last = spoken;
  spoken = NULL;
  return last ? last : "";
}

static int yes(DBusMessage *m) {
  iter at;
  uint32_t is = 0;
  if (m && bus_dbus_message_iter_init(m, &at) && next_is(&at, 'b')) bus_dbus_message_iter_get_basic(&at, &is);
  if (m) bus_dbus_message_unref(m);
  return (int)is;
}
int32_t vui_test_ask(vui_window *w, int64_t id, int32_t what, int32_t which, double x, double y, const char *text) {
  char path[96];
  iter at, in, one;
  if (!client) return 0;
  snprintf(path, sizeof path, "/org/a11y/atspi/accessible/%lld/%lld", (long long)w->number, (long long)id);
  if (what == VUI_ASK_FOCUS) return yes(question(path, SPI "Component", "GrabFocus", "", (given){0}));
  if (what == VUI_ASK_SHOW) return yes(question(path, SPI "Component", "ScrollTo", "u", (given){.number = {0}}));
  if (what == VUI_ASK_SET_NUMBER) {
    DBusMessage *m = question(path, "org.freedesktop.DBus.Properties", "Set", "ssv",
                              (given){.text = {SPI "Value", "CurrentValue"}, .value = x});
    if (m) bus_dbus_message_unref(m);
    return m != NULL;
  }
  if (what == VUI_ASK_SET_TEXT) {
    return yes(question(path, SPI "EditableText", "SetTextContents", "s", (given){.text = {text ? text : ""}}));
  }
  if (what == VUI_ASK_SELECT || what == VUI_ASK_REPLACE) {
    long from, to;
    char *all = field_at(path, &from, &to);
    if (!all) return 0;
    int32_t a = (int32_t)field_from_units(all, (long)x), b = (int32_t)field_from_units(all, (long)y);
    int exact = field_to_units(all, a) == (long)x && field_to_units(all, b) == (long)y;
    free(all);
    if (what == VUI_ASK_REPLACE) {
      // It has a word for putting in and one for taking out, none for both in one. Places are whole characters.
      if (!exact || a > b || (a != b && text && *text)) return 0;
      if (a != b) return yes(question(path, SPI "EditableText", "DeleteText", "ii", (given){.number = {a, b}}));
      given g = {.text = {text ? text : ""}, .number = {a, (int32_t)field_count(text ? text : "")}};
      return yes(question(path, SPI "EditableText", "InsertText", "isi", g));
    }
    return a == b ? yes(question(path, SPI "Text", "SetCaretOffset", "i", (given){.number = {a}}))
                  : yes(question(path, SPI "Text", "SetSelection", "iii", (given){.number = {0, a, b}}));
  }
  // By its name, as a person chooses it; of the app's own by which of them it is.
  const char *name = atspi_act_name(what, which);
  int32_t found = -1, i = 0;
  DBusMessage *m = ask(path, SPI "Action", "GetActions", &at);
  if (!m) return 0;
  for (bus_dbus_message_iter_recurse(&at, &in); next_is(&in, 'r'); bus_dbus_message_iter_next(&in), i++) {
    bus_dbus_message_iter_recurse(&in, &one);
    const char *is = text_at(&one);
    if (name ? !strcmp(is, name) : what == VUI_ASK_NAMED && !atspi_act_is_ours(is) && !which--) found = i;
  }
  bus_dbus_message_unref(m);
  return found >= 0 && yes(question(path, SPI "Action", "DoAction", "i", (given){.number = {found}}));
}

// A bus of the test's own. The shell ends it when our end of the pipe closes, however this process ends.
static int start_bus(void) {
  int stays[2], says[2];
  if (pipe2(stays, O_CLOEXEC) || pipe2(says, O_CLOEXEC)) return 0;
  posix_spawn_file_actions_t files;
  posix_spawn_file_actions_init(&files);
  posix_spawn_file_actions_adddup2(&files, stays[0], 0);
  posix_spawn_file_actions_adddup2(&files, says[1], 1);
  static char script[] = "dbus-daemon --session --nofork --print-address 2>/dev/null </dev/null & "
                         "exec >/dev/null; read x; kill $!";
  char *const words[] = {"sh", "-c", script, NULL};
  pid_t shell;
  int failed = posix_spawnp(&shell, "sh", &files, NULL, words, environ);
  posix_spawn_file_actions_destroy(&files);
  close(stays[0]);
  close(says[1]);
  held = stays[1];
  size_t length = 0;
  while (!failed && length < sizeof address - 1 && read(says[0], address + length, 1) == 1) {
    if (address[length] == '\n') break;
    length++;
  }
  address[length] = 0;
  close(says[0]);
  return length > 0;
}
static DBusConnection *join(const char *address) {
  DBusConnection *c = bus_dbus_connection_open_private(address, NULL);
  if (c) bus_dbus_connection_set_exit_on_disconnect(c, 0);
  return c && bus_dbus_bus_register(c, NULL) ? c : NULL;
}
// 0: this machine has none for tests, which it says.
static int has_reader(void) {
  atspi_only_tests();
  if (!client && bus_load()) {
    client = start_bus() ? join(address) : NULL;
    DBusConnection *ours = client ? join(address) : NULL;
    if (!ours) {
      fprintf(stderr, "velvet: no bus for a test's reader: dbus-daemon has to be there\n");
      client = NULL;
      return 0;
    }
    // The registry, which each application tells that it is there.
    const char *name = SPI "Registry";
    uint32_t flags = 0;
    iter to;
    const char *dbus = "org.freedesktop.DBus";
    DBusMessage *m = bus_dbus_message_new_method_call(dbus, "/org/freedesktop/DBus", dbus, "RequestName");
    bus_dbus_message_iter_init_append(m, &to);
    bus_dbus_message_iter_append_basic(&to, 's', &name);
    bus_dbus_message_iter_append_basic(&to, 'u', &flags);
    DBusMessage *answer = bus_dbus_connection_send_with_reply_and_block(client, m, 5000, NULL);
    if (answer) bus_dbus_message_unref(answer);
    bus_dbus_message_unref(m);
    bus_dbus_bus_add_match(client, "type='signal'", NULL);
    bus_test(ours);
  }
  return client != NULL;
}
void vui_test_reader(vui_window *w, int32_t on) {
  if (!has_reader()) return;
  // Nothing is left over from a window before.
  if (on) vui_test_announced(w), vui_test_notices(w);
  atspi_listen(w, on);
}
