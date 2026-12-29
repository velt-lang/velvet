// The dialog in which the user chooses files or a folder: the desktop's own, by its portal (org.freedesktop.portal.FileChooser), on the
// session's bus that portal.c has open. It is asked for its version, then for the dialog; what was chosen comes much later, as a signal.
// Without a portal, or with one before version 3, which knows no folders, there is none.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bus.h"
#include "linux.h"

static const char DESKTOP[] = "org.freedesktop.portal.Desktop", HERE[] = "/org/freedesktop/portal/desktop";
static const char CHOOSER[] = "org.freedesktop.portal.FileChooser", REQUEST[] = "org.freedesktop.portal.Request";
enum { LEAST = 3 }; // of the portal's versions
// Until a dialog opens, in seconds: the portal may have to be started first.
#ifndef VUI_CHOOSE_PATIENCE
#define VUI_CHOOSE_PATIENCE 25
#endif

// WAITS: the bus is still being opened. OPEN: from here on it is the user who takes time, as long as they like.
enum { WAITS, VERSION, OPENING, OPEN };
typedef struct dialog {
  struct dialog *next;
  vui_window *w;
  int32_t number, flags;
  int stage;
  uint32_t asked; // the number of the question that is out
  char *title, *from, *parent;
  char *path; // of the portal's object for this dialog, which tells what comes of it; NULL before OPENING
} dialog;
static dialog *dialogs;
static int32_t count;

static void forget(dialog *d) {
  dialog **at = &dialogs;
  while (*at != d) at = &(*at)->next;
  *at = d->next;
  free(d->title), free(d->from), free(d->parent), free(d->path);
  free(d);
}
static void end(dialog *d, int32_t chosen, const char *const *paths, int64_t many) {
  vui_window *w = d->w;
  forget(d);
  vui_told_chosen(w, chosen, paths, many);
}

// Sends it. 0: the bus takes nothing.
static uint32_t say(DBusMessage *m) {
  uint32_t number = m ? vui_portal_send(m) : 0;
  if (m) bus_dbus_message_unref(m);
  return number;
}
static void close_it(dialog *d) {
  if (d->path) say(bus_dbus_message_new_method_call(DESKTOP, d->path, REQUEST, "Close"));
}

// One of the options: its name, and a value of the type `t`.
static void option(DBusMessageIter *all, const char *name, int t, const void *is) {
  DBusMessageIter one, value;
  const char type[2] = {(char)t, 0};
  bus_dbus_message_iter_open_container(all, 'e', NULL, &one);
  bus_dbus_message_iter_append_basic(&one, 's', &name);
  if (t == 'y') {
    // A path: bytes, with the 0 at its end.
    DBusMessageIter bytes;
    bus_dbus_message_iter_open_container(&one, 'v', "ay", &value);
    bus_dbus_message_iter_open_container(&value, 'a', "y", &bytes);
    const char *p = is;
    do bus_dbus_message_iter_append_basic(&bytes, 'y', p);
    while (*p++);
    bus_dbus_message_iter_close_container(&value, &bytes);
  } else {
    bus_dbus_message_iter_open_container(&one, 'v', type, &value);
    bus_dbus_message_iter_append_basic(&value, t, is);
  }
  bus_dbus_message_iter_close_container(&one, &value);
  bus_dbus_message_iter_close_container(all, &one);
}
// Where the portal will tell of the dialog called `token`. It has our name on the bus in it, ":1.42" as "1_42".
static char *path_for(const char *token) {
  const char *name = bus_dbus_bus_get_unique_name(vui_portal_bus(NULL));
  size_t room = sizeof HERE + strlen(name) + strlen(token) + 16;
  char *path = malloc(room);
  int at = snprintf(path, room, "%s/request/", HERE);
  for (name += *name == ':'; *name; name++) path[at++] = *name == '.' ? '_' : *name;
  snprintf(path + at, room - (size_t)at, "/%s", token);
  return path;
}
static int open_it(dialog *d) {
  // Nobody else on the bus can guess it, so nobody else can answer.
  uint64_t any = 0;
  char name[32];
  const char *token = name;
  FILE *random = fopen("/dev/urandom", "rbe"); // getrandom is younger than the systems we build for
  size_t got = random ? fread(&any, sizeof any, 1, random) : 0;
  if (random) fclose(random);
  if (!got) return 0;
  snprintf(name, sizeof name, "velvet_%016llx", (unsigned long long)any);
  d->path = path_for(name);
  DBusMessage *m = bus_dbus_message_new_method_call(DESKTOP, HERE, CHOOSER, "OpenFile");
  if (!m) return 0;
  uint32_t yes = 1, folder = (d->flags & VUI_CHOOSE_FOLDER) != 0, many = (d->flags & VUI_CHOOSE_MANY) != 0;
  const char *parent = d->parent, *title = d->title;
  DBusMessageIter at, all;
  bus_dbus_message_iter_init_append(m, &at);
  bus_dbus_message_iter_append_basic(&at, 's', &parent);
  bus_dbus_message_iter_append_basic(&at, 's', &title);
  bus_dbus_message_iter_open_container(&at, 'a', "{sv}", &all);
  option(&all, "handle_token", 's', &token);
  option(&all, "modal", 'b', &yes);
  option(&all, "directory", 'b', &folder);
  option(&all, "multiple", 'b', &many);
  if (d->from[0] == '/') option(&all, "current_folder", 'y', d->from);
  bus_dbus_message_iter_close_container(&at, &all);
  d->stage = OPENING;
  d->asked = say(m);
  return d->asked != 0;
}
static int ask_version(dialog *d) {
  DBusConnection *bus = vui_portal_bus(NULL);
  static DBusConnection *watched;
  if (!bus) return 0;
  if (watched != bus) {
    // Before the first dialog is asked for: its answer can't come too early then.
    bus_dbus_bus_add_match(bus, "type='signal',sender='org.freedesktop.portal.Desktop',interface='org.freedesktop.portal.Request',member='Response'", NULL);
    bus_dbus_bus_add_match(bus, "type='signal',sender='org.freedesktop.DBus',member='NameOwnerChanged',arg0='org.freedesktop.portal.Desktop'", NULL);
    watched = bus;
  }
  DBusMessage *m = bus_dbus_message_new_method_call(DESKTOP, HERE, "org.freedesktop.DBus.Properties", "Get");
  if (!m) return 0;
  const char *of = CHOOSER, *what = "version";
  DBusMessageIter at;
  bus_dbus_message_iter_init_append(m, &at);
  bus_dbus_message_iter_append_basic(&at, 's', &of);
  bus_dbus_message_iter_append_basic(&at, 's', &what);
  d->stage = VERSION;
  d->asked = say(m);
  return d->asked != 0;
}

// The time is over in which it had to open.
static void late(vui_window *w, int32_t number) {
  (void)w;
  for (dialog *d = dialogs; d; d = d->next) {
    if (d->number != number || d->stage == OPEN) continue;
    close_it(d); // it may still come
    end(d, VUI_CHOSEN_CANNOT, NULL, 0);
    return;
  }
}
int vui_choose_over(vui_window *w, int32_t flags, const char *title, const char *from, const char *parent) {
  int later = 0;
  if ((!vui_portal_bus(&later) && !later) || !bus_load()) return 0;
  dialog *d = calloc(1, sizeof *d);
  if (!d) return 0;
  // (libdbus ends the program for a text that isn't UTF-8.)
  *d = (dialog){.next = dialogs, .w = w, .number = ++count, .flags = flags, .title = vui_valid(title), .from = strdup(from),
                .parent = strdup(parent)};
  dialogs = d;
  if (!later && !ask_version(d)) return forget(d), 0;
  vui_after(VUI_CHOOSE_PATIENCE, w, late, d->number);
  return 1;
}
int vui_choose(vui_window *w, int32_t flags, const char *title, const char *from) {
  return vui_choose_over(w, flags, title, from, "");
}
void vui_choose_closed(vui_window *w) {
  for (dialog *d = dialogs, *next; d; d = next) {
    next = d->next;
    if (d->w != w) continue;
    close_it(d); // it is over a window that goes
    forget(d);
  }
}

void vui_choose_bus(void) {
  int there = vui_portal_bus(NULL) != NULL;
  for (dialog *d = dialogs, *next; d; d = next) {
    next = d->next;
    if (there ? d->stage == WAITS && !ask_version(d) : 1) end(d, VUI_CHOSEN_CANNOT, NULL, 0);
  }
}

// What the user did: a number, and with 0, which is that they chose, a table with the addresses of it among its values.
static void answer(dialog *d, DBusMessageIter *at) {
  uint32_t how = 2;
  if (bus_dbus_message_iter_get_arg_type(at) == 'u') bus_dbus_message_iter_get_basic(at, &how);
  if (how) return end(d, how == 1 ? VUI_CHOSEN_NONE : VUI_CHOSEN_CANNOT, NULL, 0);
  char **paths = NULL;
  int64_t many = 0;
  DBusMessageIter all, one, value, uri;
  if (bus_dbus_message_iter_next(at) && bus_dbus_message_iter_get_arg_type(at) == 'a') {
    for (bus_dbus_message_iter_recurse(at, &all); bus_dbus_message_iter_get_arg_type(&all) == 'e'; bus_dbus_message_iter_next(&all)) {
      const char *name;
      bus_dbus_message_iter_recurse(&all, &one);
      bus_dbus_message_iter_get_basic(&one, &name);
      if (strcmp(name, "uris") || !bus_dbus_message_iter_next(&one)) continue;
      bus_dbus_message_iter_recurse(&one, &value);
      if (bus_dbus_message_iter_get_arg_type(&value) != 'a') continue;
      for (bus_dbus_message_iter_recurse(&value, &uri); bus_dbus_message_iter_get_arg_type(&uri) == 's'; bus_dbus_message_iter_next(&uri)) {
        const char *from;
        bus_dbus_message_iter_get_basic(&uri, &from);
        char **more = realloc(paths, ((size_t)many + 1) * sizeof *paths);
        if (!more) break;
        paths = more;
        // Its path and a \n; nothing for one that can't be told.
        paths[many] = vui_paths_of(from);
        paths[many][strcspn(paths[many], "\n")] = 0;
        many++;
      }
    }
  }
  end(d, VUI_CHOSEN_PATHS, (const char *const *)paths, many);
  for (int64_t i = 0; i < many; i++) free(paths[i]);
  free(paths);
}
// The portal said something to a question.
static void answered(dialog *d, DBusMessageIter *at, int type) {
  d->asked = 0;
  if (type == BUS_RETURN && d->stage == VERSION && bus_dbus_message_iter_get_arg_type(at) == 'v') {
    DBusMessageIter value;
    uint32_t version = 0;
    bus_dbus_message_iter_recurse(at, &value);
    if (bus_dbus_message_iter_get_arg_type(&value) == 'u') bus_dbus_message_iter_get_basic(&value, &version);
    if (version >= LEAST && open_it(d)) return;
  } else if (type == BUS_RETURN && d->stage == OPENING && bus_dbus_message_iter_get_arg_type(at) == 'o') {
    // The same path as ours, but for portals that are older than `handle_token`.
    const char *path;
    bus_dbus_message_iter_get_basic(at, &path);
    free(d->path);
    d->path = strdup(path);
    d->stage = OPEN;
    return;
  }
  end(d, VUI_CHOSEN_CANNOT, NULL, 0);
}
void vui_choose_take(DBusMessage *m) {
  if (!dialogs) return;
  int type = bus_dbus_message_get_type(m);
  DBusMessageIter at;
  bus_dbus_message_iter_init(m, &at);
  if (type == BUS_RETURN || type == BUS_ERROR) {
    uint32_t to = bus_dbus_message_get_reply_serial(m);
    for (dialog *d = dialogs; d; d = d->next) if (d->asked && d->asked == to) return answered(d, &at, type);
  } else if (bus_dbus_message_is_signal(m, REQUEST, "Response")) {
    const char *path = bus_dbus_message_get_path(m);
    for (dialog *d = dialogs; d; d = d->next) if (d->path && !strcmp(d->path, path)) return answer(d, &at);
  } else if (bus_dbus_message_is_signal(m, "org.freedesktop.DBus", "NameOwnerChanged")) {
    // Whoever was the portal when a dialog opened isn't any more: its dialogs went with it.
    const char *name = "";
    if (bus_dbus_message_iter_get_arg_type(&at) == 's') bus_dbus_message_iter_get_basic(&at, &name);
    if (strcmp(name, DESKTOP)) return;
    for (dialog *d = dialogs, *next; d; d = next) {
      next = d->next;
      if (d->stage >= OPENING) end(d, VUI_CHOSEN_CANNOT, NULL, 0);
    }
  }
}
