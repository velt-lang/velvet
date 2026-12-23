// The font that the user chose for their desktop, from its portal (org.freedesktop.portal.Settings) over D-Bus, by GNOME's
// name for it and by KDE's. Asked once: a program keeps the letters it began with.
#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>

#include "desktop.h"

// libdbus-1's few functions that this needs, by its documentation; opened at run time.
typedef struct DBusConnection DBusConnection;
typedef struct DBusMessage DBusMessage;
typedef struct { void *room[16]; } DBusMessageIter; // the library's has 14 of them or fewer
#define FUNCTIONS(X) \
  X(DBusConnection *, dbus_bus_get_private, (int bus, void *error)) \
  X(void, dbus_connection_set_exit_on_disconnect, (DBusConnection *, uint32_t)) \
  X(DBusMessage *, dbus_connection_send_with_reply_and_block, (DBusConnection *, DBusMessage *, int wait, void *error)) \
  X(void, dbus_connection_close, (DBusConnection *)) \
  X(void, dbus_connection_unref, (DBusConnection *)) \
  X(DBusMessage *, dbus_message_new_method_call, (const char *to, const char *path, const char *interface, const char *)) \
  X(uint32_t, dbus_message_append_args, (DBusMessage *, int type, ...)) \
  X(uint32_t, dbus_message_iter_init, (DBusMessage *, DBusMessageIter *)) \
  X(int, dbus_message_iter_get_arg_type, (DBusMessageIter *)) \
  X(void, dbus_message_iter_recurse, (DBusMessageIter *, DBusMessageIter *)) \
  X(void, dbus_message_iter_get_basic, (DBusMessageIter *, void *)) \
  X(void, dbus_message_unref, (DBusMessage *))
#define DEFINE(gives, name, takes) static gives(*x_##name) takes;
FUNCTIONS(DEFINE)

static bool ends_in(const char *text, size_t length, const char *word) {
  size_t n = strlen(word);
  return length > n && text[length - n - 1] == ' ' && !strncasecmp(text + length - n, word, n);
}
// Pango writes "Noto Sans Semi-Bold Italic 11", Qt "Noto Sans,11,-1,5,50,0,0,0,0,0".
void vt_family_in(const char *said, char *into, size_t room) {
  const char *comma = strchr(said, ',');
  size_t n = comma ? (size_t)(comma - said) : strlen(said);
  static const char *const words[] = {"Regular", "Book", "Medium", "Bold", "Semi-Bold", "Semibold", "Demi-Bold", "Ultra-Bold",
                                      "Extra-Bold", "Heavy", "Black", "Light", "Ultra-Light", "Extra-Light", "Thin", "Italic",
                                      "Oblique", "Roman"};
  if (!comma) {
    size_t digits = n;
    while (digits && ((said[digits - 1] >= '0' && said[digits - 1] <= '9') || said[digits - 1] == '.')) digits--;
    if (digits < n && digits && said[digits - 1] == ' ') n = digits;
    for (bool more = true; more;) {
      more = false;
      while (n && said[n - 1] == ' ') n--;
      for (size_t i = 0; i < sizeof words / sizeof *words && !more; i++) {
        if (!ends_in(said, n, words[i])) continue;
        n -= strlen(words[i]);
        more = true;
      }
    }
  }
  if (n >= room) n = 0;
  memcpy(into, said, n);
  into[n] = 0;
}

static bool ask(DBusConnection *bus, const char *space, const char *key, char *into, size_t room) {
  DBusMessage *m = x_dbus_message_new_method_call("org.freedesktop.portal.Desktop", "/org/freedesktop/portal/desktop",
                                                  "org.freedesktop.portal.Settings", "Read");
  if (!m) return false;
  x_dbus_message_append_args(m, 's', &space, 's', &key, 0);
  DBusMessage *answer = x_dbus_connection_send_with_reply_and_block(bus, m, 100, NULL);
  x_dbus_message_unref(m);
  if (!answer) return false;
  DBusMessageIter at, inner;
  into[0] = 0;
  if (x_dbus_message_iter_init(answer, &at)) {
    while (x_dbus_message_iter_get_arg_type(&at) == 'v') {
      x_dbus_message_iter_recurse(&at, &inner);
      at = inner;
    }
    const char *said = NULL;
    if (x_dbus_message_iter_get_arg_type(&at) == 's') x_dbus_message_iter_get_basic(&at, &said);
    if (said) vt_family_in(said, into, room);
  }
  x_dbus_message_unref(answer);
  return into[0];
}

const char *vt_desktop_font(void) {
  static char family[256];
  static bool asked;
  if (asked) return family;
  asked = true;
  // Without an address libdbus would start a bus of its own.
  const char *address = getenv("DBUS_SESSION_BUS_ADDRESS"), *run = getenv("XDG_RUNTIME_DIR");
  char socket[256];
  if (!address || !address[0]) {
    if (!run || snprintf(socket, sizeof socket, "%s/bus", run) >= (int)sizeof socket || access(socket, F_OK)) return family;
  }
  void *lib = dlopen("libdbus-1.so.3", RTLD_NOW | RTLD_LOCAL);
  bool ok = lib;
#define FIND(gives, name, takes) ok = ok && (*(void **)&x_##name = dlsym(lib, #name));
  FUNCTIONS(FIND)
  DBusConnection *bus = ok ? x_dbus_bus_get_private(0, NULL) : NULL;
  if (!bus) return family;
  x_dbus_connection_set_exit_on_disconnect(bus, 0);
  if (!ask(bus, "org.gnome.desktop.interface", "font-name", family, sizeof family) &&
      !ask(bus, "org.kde.kdeglobals.General", "font", family, sizeof family)) family[0] = 0;
  x_dbus_connection_close(bus);
  x_dbus_connection_unref(bus);
  return family;
}
