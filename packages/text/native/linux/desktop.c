// The font that the user chose for their desktop, from its portal (org.freedesktop.portal.Settings) over D-Bus, by GNOME's
// name for it and by KDE's. Asked once: a program keeps the letters it began with.
#include <dlfcn.h>
#include <pthread.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <unistd.h>

#include "desktop.h"

// libdbus-1's few functions that this needs, by its documentation; opened at run time.
typedef struct DBusConnection DBusConnection;
typedef struct DBusMessage DBusMessage;
typedef struct { void *room[16]; } DBusMessageIter; // the library's has 14 of them or fewer
#define FUNCTIONS(X) \
  X(uint32_t, dbus_threads_init_default, (void)) \
  X(DBusConnection *, dbus_bus_get_private, (int bus, void *error)) \
  X(void, dbus_connection_set_exit_on_disconnect, (DBusConnection *, uint32_t)) \
  X(DBusMessage *, dbus_connection_send_with_reply_and_block, (DBusConnection *, DBusMessage *, int wait, void *error)) \
  X(void, dbus_connection_close, (DBusConnection *)) \
  X(void, dbus_connection_unref, (DBusConnection *)) \
  X(DBusMessage *, dbus_message_new_method_call, (const char *to, const char *path, const char *interface, const char *)) \
  X(uint32_t, dbus_message_append_args, (DBusMessage *, int type, ...)) \
  X(uint32_t, dbus_message_iter_init, (DBusMessage *, DBusMessageIter *)) \
  X(uint32_t, dbus_message_iter_next, (DBusMessageIter *)) \
  X(int, dbus_message_iter_get_arg_type, (DBusMessageIter *)) \
  X(void, dbus_message_iter_recurse, (DBusMessageIter *, DBusMessageIter *)) \
  X(void, dbus_message_iter_get_basic, (DBusMessageIter *, void *)) \
  X(void, dbus_message_unref, (DBusMessage *))
#define DEFINE(gives, name, takes) static gives(*x_##name) takes;
FUNCTIONS(DEFINE)

// Pango writes "Noto Sans Semi-Bold Italic 11", Qt "Noto Sans,11,-1,5,50,0,0,0,0,0".
void vt_family_in(const char *said, char *into, size_t room) {
  const char *comma = strchr(said, ',');
  size_t n = comma ? (size_t)(comma - said) : strlen(said), digits = n;
  while (!comma && digits && ((said[digits - 1] >= '0' && said[digits - 1] <= '9') || said[digits - 1] == '.')) digits--;
  if (digits < n && digits && said[digits - 1] == ' ') n = digits;
  while (n && said[n - 1] == ' ') n--;
  if (n >= room) n = 0;
  memcpy(into, said, n);
  into[n] = 0;
}

bool vt_less_style(char *family) {
  static const char *const words[] = {"Regular", "Book", "Medium", "Bold", "Semi-Bold", "Semibold", "Demi-Bold", "Ultra-Bold",
                                      "Extra-Bold", "Heavy", "Black", "Light", "Ultra-Light", "Extra-Light", "Thin", "Italic",
                                      "Oblique", "Roman", "Condensed", "Semi-Condensed"};
  char *last = strrchr(family, ' ');
  for (size_t i = 0; last && i < sizeof words / sizeof *words; i++) {
    if (strcasecmp(last + 1, words[i])) continue;
    *last = 0;
    return true;
  }
  return false;
}

// The desktops' names for it, the first one's first.
static const struct { const char *space, *key; } names[] = {{"org.gnome.desktop.interface", "font-name"},
                                                            {"org.kde.kdeglobals.General", "font"}};
enum { NAMES = 2 };

// Reads a map from strings: calls `each` with every name, and the place its value is at.
static void read_map(DBusMessageIter *map, const char *space, void (*each)(const char *, DBusMessageIter *, const char *, char *),
                     char *into) {
  DBusMessageIter entry, pair;
  if (x_dbus_message_iter_get_arg_type(map) != 'a') return;
  for (x_dbus_message_iter_recurse(map, &entry); x_dbus_message_iter_get_arg_type(&entry) == 'e'; x_dbus_message_iter_next(&entry)) {
    const char *name = "";
    x_dbus_message_iter_recurse(&entry, &pair);
    if (x_dbus_message_iter_get_arg_type(&pair) != 's') return;
    x_dbus_message_iter_get_basic(&pair, &name);
    if (x_dbus_message_iter_next(&pair)) each(name, &pair, space, into);
  }
}
static void a_value(const char *key, DBusMessageIter *at, const char *space, char *into) {
  for (int i = 0; i < NAMES; i++) {
    if (strcmp(space, names[i].space) || strcmp(key, names[i].key) || (i && into[0])) continue;
    DBusMessageIter in = *at, inner;
    while (x_dbus_message_iter_get_arg_type(&in) == 'v') {
      x_dbus_message_iter_recurse(&in, &inner);
      in = inner;
    }
    const char *said = NULL;
    if (x_dbus_message_iter_get_arg_type(&in) == 's') x_dbus_message_iter_get_basic(&in, &said);
    if (said) vt_family_in(said, into, VT_FAMILY);
  }
}
static void a_space(const char *name, DBusMessageIter *at, const char *space, char *into) {
  (void)space;
  read_map(at, name, a_value, into);
}

// One question for all.
static void ask(DBusConnection *bus, char *into) {
  DBusMessage *m = x_dbus_message_new_method_call("org.freedesktop.portal.Desktop", "/org/freedesktop/portal/desktop",
                                                  "org.freedesktop.portal.Settings", "ReadAll");
  if (!m) return;
  const char *spaces[NAMES] = {names[0].space, names[1].space}, **all = spaces;
  x_dbus_message_append_args(m, 'a', 's', &all, NAMES, 0);
  DBusMessage *answer = x_dbus_connection_send_with_reply_and_block(bus, m, 100, NULL);
  x_dbus_message_unref(m);
  if (!answer) return;
  DBusMessageIter at;
  if (x_dbus_message_iter_init(answer, &at)) read_map(&at, "", a_space, into);
  x_dbus_message_unref(answer);
}

// This is before the first text, and connecting to a bus has no limit: so another thread does it. It shares only this with
// the one that waits, and may come back after that has gone on, or never.
static struct {
  pthread_mutex_t one;
  pthread_cond_t done;
  bool over;
  char family[VT_FAMILY];
} answer = {.one = PTHREAD_MUTEX_INITIALIZER};

static void *ask_bus(void *none) {
  char family[VT_FAMILY] = "";
  void *lib = dlopen("libdbus-1.so.3", RTLD_NOW | RTLD_LOCAL);
  bool ok = lib;
#define FIND(gives, name, takes) ok = ok && (*(void **)&x_##name = dlsym(lib, #name));
  FUNCTIONS(FIND)
  DBusConnection *bus = ok && x_dbus_threads_init_default() ? x_dbus_bus_get_private(0, NULL) : NULL;
  if (bus) {
    x_dbus_connection_set_exit_on_disconnect(bus, 0);
    ask(bus, family);
    x_dbus_connection_close(bus);
    x_dbus_connection_unref(bus);
  }
  pthread_mutex_lock(&answer.one);
  strcpy(answer.family, family);
  answer.over = true;
  pthread_cond_signal(&answer.done);
  pthread_mutex_unlock(&answer.one);
  return none;
}

const char *vt_desktop_font(void) {
  static char family[VT_FAMILY];
  static bool asked;
  if (asked) return family;
  asked = true;
  // Without an address libdbus would start a bus of its own.
  const char *address = getenv("DBUS_SESSION_BUS_ADDRESS"), *run = getenv("XDG_RUNTIME_DIR");
  char socket[256];
  if (!address || !address[0]) {
    if (!run || snprintf(socket, sizeof socket, "%s/bus", run) >= (int)sizeof socket || access(socket, F_OK)) return family;
  }
  pthread_condattr_t clock;
  pthread_condattr_init(&clock);
  pthread_condattr_setclock(&clock, CLOCK_MONOTONIC);
  pthread_cond_init(&answer.done, &clock);
  pthread_condattr_destroy(&clock);
  struct timespec until;
  clock_gettime(CLOCK_MONOTONIC, &until);
  until.tv_nsec += 100000000;
  if (until.tv_nsec >= 1000000000) until.tv_sec++, until.tv_nsec -= 1000000000;
  // The program's signals are not for this thread.
  sigset_t all, before;
  sigfillset(&all);
  pthread_sigmask(SIG_SETMASK, &all, &before);
  pthread_t thread;
  bool begun = !pthread_create(&thread, NULL, ask_bus, NULL);
  pthread_sigmask(SIG_SETMASK, &before, NULL);
  if (!begun) return family;
  pthread_detach(thread);
  pthread_mutex_lock(&answer.one);
  while (!answer.over && !pthread_cond_timedwait(&answer.done, &answer.one, &until)) {
  }
  if (answer.over) strcpy(family, answer.family);
  pthread_mutex_unlock(&answer.one);
  return family;
}
