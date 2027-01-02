// What the user set for all programs, from the desktop's portal (org.freedesktop.portal.Settings) over D-Bus: whether
// they want less motion, more contrast, dark colours, which colour is theirs, and how large text. For less motion GNOME and KDE each have
// a name of their own, beside the common one that is newer, and for contrast GNOME. Nobody has one for less transparency. And the bus that it asks on, for choose.c.
#include <dlfcn.h>
#include <pthread.h>
#include <signal.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "linux.h"

// libdbus-1's few functions that this needs, by its documentation; opened at run time.
typedef struct DBusConnection DBusConnection;
typedef struct DBusMessage DBusMessage;
typedef struct { void *room[16]; } DBusMessageIter; // the library's has 14 of them or fewer
#define FUNCTIONS(X) \
  X(uint32_t, dbus_threads_init_default, (void)) \
  X(DBusConnection *, dbus_bus_get_private, (int bus, void *error)) \
  X(void, dbus_connection_set_exit_on_disconnect, (DBusConnection *, uint32_t)) \
  X(uint32_t, dbus_connection_get_unix_fd, (DBusConnection *, int *fd)) \
  X(uint32_t, dbus_connection_read_write, (DBusConnection *, int milliseconds)) \
  X(DBusMessage *, dbus_connection_pop_message, (DBusConnection *)) \
  X(uint32_t, dbus_connection_send, (DBusConnection *, DBusMessage *, uint32_t *serial)) \
  X(uint32_t, dbus_connection_has_messages_to_send, (DBusConnection *)) \
  X(void, dbus_connection_close, (DBusConnection *)) \
  X(void, dbus_connection_unref, (DBusConnection *)) \
  X(void, dbus_bus_add_match, (DBusConnection *, const char *rule, void *error)) \
  X(DBusMessage *, dbus_message_new_method_call, (const char *to, const char *path, const char *interface, const char *)) \
  X(uint32_t, dbus_message_append_args, (DBusMessage *, int type, ...)) \
  X(int, dbus_message_get_type, (DBusMessage *)) \
  X(uint32_t, dbus_message_get_reply_serial, (DBusMessage *)) \
  X(uint32_t, dbus_message_is_signal, (DBusMessage *, const char *interface, const char *name)) \
  X(uint32_t, dbus_message_iter_init, (DBusMessage *, DBusMessageIter *)) \
  X(uint32_t, dbus_message_iter_next, (DBusMessageIter *)) \
  X(int, dbus_message_iter_get_arg_type, (DBusMessageIter *)) \
  X(void, dbus_message_iter_recurse, (DBusMessageIter *, DBusMessageIter *)) \
  X(void, dbus_message_iter_get_basic, (DBusMessageIter *, void *)) \
  X(void, dbus_message_unref, (DBusMessage *))
#define DEFINE(gives, name, takes) static gives(*x_##name) takes;
FUNCTIONS(DEFINE)
enum { RETURN = 2, ERROR = 3, SESSION = 0 }; // kinds of message; the bus

static const char INTERFACE[] = "org.freedesktop.portal.Settings";
static const struct { const char *space, *key; } wishes[] = {{"org.freedesktop.appearance", "reduced-motion"},
                                                             {"org.gnome.desktop.interface", "enable-animations"},
                                                             {"org.kde.kdeglobals.KDE", "AnimationDurationFactor"},
                                                             {"org.freedesktop.appearance", "color-scheme"},
                                                             {"org.freedesktop.appearance", "accent-color"},
                                                             {"org.gnome.desktop.interface", "text-scaling-factor"},
                                                             {"org.freedesktop.appearance", "contrast"},
                                                             {"org.gnome.desktop.a11y.interface", "high-contrast"}};
enum { COMMON, GNOME, KDE, DARK, ACCENT, TEXT_SCALE, CONTRAST, GNOME_CONTRAST, WISHES };
static DBusConnection *bus;
static int looked;
static uint32_t asked[WISHES]; // the number of the question; 0: it is answered
static int less[3] = {-1, -1, -1}; // by COMMON, GNOME and KDE; -1: this desktop doesn't say
static int dark;
static int contrast[2] = {-1, -1}; // by the common name and by GNOME's; -1 as above
static int32_t accent = -1;
static double text_scale = 1; // GNOME's name; other desktops' portals answer it too, or say nothing

// Red, green and blue from 0 to 1. Anything else means that the user chose none.
static int32_t color_of(DBusMessageIter *three) {
  DBusMessageIter part;
  int32_t color = 0;
  x_dbus_message_iter_recurse(three, &part);
  for (int i = 0; i < 3; i++, x_dbus_message_iter_next(&part)) {
    double much = -1;
    if (x_dbus_message_iter_get_arg_type(&part) == 'd') x_dbus_message_iter_get_basic(&part, &much);
    if (!(much >= 0 && much <= 1)) return -1;
    color = color << 8 | (int32_t)(much * 255 + 0.5);
  }
  return color;
}
// A value, out of the variants around it.
static void learn(int wish, DBusMessageIter *at) {
  DBusMessageIter in = *at;
  int type;
  while ((type = x_dbus_message_iter_get_arg_type(&in)) == 'v') {
    DBusMessageIter inner;
    x_dbus_message_iter_recurse(&in, &inner);
    in = inner;
  }
  uint32_t number = 0;
  const char *text = NULL;
  if (wish == COMMON && type == 'u') {
    x_dbus_message_iter_get_basic(&in, &number);
    less[wish] = number == 1;
  } else if (wish == GNOME && type == 'b') {
    x_dbus_message_iter_get_basic(&in, &number);
    less[wish] = !number;
  } else if (wish == KDE && type == 's') {
    x_dbus_message_iter_get_basic(&in, &text);
    char *end;
    double factor = strtod(text, &end);
    less[wish] = end != text && factor == 0;
  } else if (wish == DARK && type == 'u') {
    x_dbus_message_iter_get_basic(&in, &number);
    dark = number == 1; // 2: light, 0: as the program likes
  } else if (wish == CONTRAST && type == 'u') {
    x_dbus_message_iter_get_basic(&in, &number);
    contrast[0] = number == 1;
  } else if (wish == GNOME_CONTRAST && type == 'b') {
    x_dbus_message_iter_get_basic(&in, &number);
    contrast[1] = number != 0;
  } else if (wish == ACCENT && type == 'r') {
    accent = color_of(&in);
  } else if (wish == TEXT_SCALE && type == 'd') {
    x_dbus_message_iter_get_basic(&in, &text_scale);
  }
}
static void take(DBusMessage *m) {
  DBusMessageIter at;
  int type = x_dbus_message_get_type(m), some = (int)x_dbus_message_iter_init(m, &at);
  for (int i = 0; i < WISHES && (type == RETURN || type == ERROR); i++) {
    if (!asked[i] || x_dbus_message_get_reply_serial(m) != asked[i]) continue;
    asked[i] = 0;
    if (type == RETURN && some) learn(i, &at);
  }
  if (!some || !x_dbus_message_is_signal(m, INTERFACE, "SettingChanged")) return;
  const char *name[2] = {"", ""};
  for (int i = 0; i < 2; i++) {
    if (x_dbus_message_iter_get_arg_type(&at) != 's') return;
    x_dbus_message_iter_get_basic(&at, &name[i]);
    if (!x_dbus_message_iter_next(&at)) return;
  }
  for (int i = 0; i < WISHES; i++) if (!strcmp(name[0], wishes[i].space) && !strcmp(name[1], wishes[i].key)) learn(i, &at);
}
static int unread; // something may have come while something was sent: the loop waits for new ones only
static void take_all(int wait) {
  unread = 0;
  int there = (int)x_dbus_connection_read_write(bus, wait);
  for (DBusMessage *m; (m = x_dbus_connection_pop_message(bus));) {
    take(m);
    vui_choose_take(m);
    x_dbus_message_unref(m);
  }
  if (there) return;
  // The session's bus ended.
  x_dbus_connection_close(bus);
  x_dbus_connection_unref(bus);
  bus = NULL;
  vui_choose_bus(); // the dialogs go with it
}

// Connecting to a bus has no limit, and this is before the first window: so another thread does it. It shares only this
// with the first one, which goes on without it after a moment.
static struct {
  pthread_mutex_t one;
  pthread_cond_t done;
  int over;
  DBusConnection *bus; // NULL: there is none
} opened = {.one = PTHREAD_MUTEX_INITIALIZER};
static int opening; // the thread may still give one

static void *open_bus(void *none) {
  void *lib = dlopen("libdbus-1.so.3", RTLD_NOW | RTLD_LOCAL);
  int ok = lib != NULL;
#define FIND(gives, name, takes) ok = ok && (*(void **)&x_##name = dlsym(lib, #name)) != NULL;
  FUNCTIONS(FIND)
  DBusConnection *made = ok && x_dbus_threads_init_default() ? x_dbus_bus_get_private(SESSION, NULL) : NULL;
  if (made) x_dbus_connection_set_exit_on_disconnect(made, 0); // it would end the program with the bus
  pthread_mutex_lock(&opened.one);
  opened.bus = made;
  opened.over = 1;
  pthread_cond_signal(&opened.done);
  pthread_mutex_unlock(&opened.one);
  vui_wake(NULL); // the loop takes it if nobody waits any more
  return none;
}
// (dbus_connection_flush would wait for a bus that takes nothing for as long as it likes.)
static void send_all(void) {
  double end = vui_now() + 0.1;
  do x_dbus_connection_read_write(bus, 10);
  while (x_dbus_connection_has_messages_to_send(bus) && vui_now() < end);
}
// Takes the bus if it is open by now, and asks. Waits for it until then; NULL: not at all.
static void take_bus(const struct timespec *until) {
  pthread_mutex_lock(&opened.one);
  while (until && !opened.over && !pthread_cond_timedwait(&opened.done, &opened.one, until)) {
  }
  if (opened.over) {
    opening = 0;
    bus = opened.bus;
  }
  pthread_mutex_unlock(&opened.one);
  if (!bus) return;
  x_dbus_bus_add_match(bus, "type='signal',interface='org.freedesktop.portal.Settings',member='SettingChanged'", NULL);
  for (int i = 0; i < WISHES; i++) {
    DBusMessage *m = x_dbus_message_new_method_call("org.freedesktop.portal.Desktop", "/org/freedesktop/portal/desktop",
                                                    INTERFACE, "Read");
    if (!m) continue;
    x_dbus_message_append_args(m, 's', &wishes[i].space, 's', &wishes[i].key, 0);
    x_dbus_connection_send(bus, m, &asked[i]);
    x_dbus_message_unref(m);
  }
  send_all();
}

static void ask(void) {
  looked = 1;
  // Without an address libdbus would start a bus of its own.
  const char *address = getenv("DBUS_SESSION_BUS_ADDRESS"), *run = getenv("XDG_RUNTIME_DIR");
  char socket[256];
  if (!address || !address[0]) {
    if (!run || strlen(run) > 200) return;
    if (access(strcat(strcpy(socket, run), "/bus"), F_OK)) return;
  }
  // A moment for the answers, so that the first window is right already. A portal that must be started first is slower:
  // then it is a change like any other.
  double until = vui_now() + 0.1;
  pthread_condattr_t clock;
  pthread_condattr_init(&clock);
  pthread_condattr_setclock(&clock, CLOCK_MONOTONIC); // vui_now's
  pthread_cond_init(&opened.done, &clock);
  pthread_condattr_destroy(&clock);
  // The program's signals are not for this thread.
  sigset_t all, before;
  sigfillset(&all);
  pthread_sigmask(SIG_SETMASK, &all, &before);
  pthread_t thread;
  opening = !pthread_create(&thread, NULL, open_bus, NULL);
  pthread_sigmask(SIG_SETMASK, &before, NULL);
  if (!opening) return;
  pthread_detach(thread);
  take_bus(&(struct timespec){.tv_sec = (time_t)until, .tv_nsec = (long)((until - (double)(time_t)until) * 1e9)});
  if (bus) take_all(0); // what came while it was asked
  for (int waits = 1; bus && waits && vui_now() < until;) {
    waits = 0;
    for (int i = 0; i < WISHES; i++) waits += asked[i] != 0;
    if (waits) take_all(1 + (int)((until - vui_now()) * 1000));
  }
}

int32_t vui_os_less_motion(void) {
  if (!looked) ask();
  // The common name knows best where there is one.
  if (less[COMMON] >= 0) return less[COMMON];
  return less[GNOME] == 1 || less[KDE] == 1;
}
int32_t vui_os_dark(void) {
  if (!looked) ask();
  return dark;
}
int32_t vui_os_less_transparency(void) { return 0; }
int32_t vui_os_more_contrast(void) {
  if (!looked) ask();
  return contrast[0] >= 0 ? contrast[0] : contrast[1] == 1;
}
int32_t vui_os_accent(void) {
  if (!looked) ask();
  return accent;
}
double vui_os_text_scale(void) {
  if (!looked) ask();
  return text_scale;
}
int vui_portal_fd(void) {
  int fd = -1;
  if (opening) {
    take_bus(NULL);
    // Answers may have come while it was asked.
    if (bus) vui_portal_read();
    if (!opening) vui_choose_bus();
  }
  if (bus && unread) vui_portal_read();
  if (bus) x_dbus_connection_get_unix_fd(bus, &fd);
  return fd;
}
void vui_portal_read(void) {
  take_all(0);
  vui_told_wishes();
}

DBusConnection *vui_portal_bus(int *later) {
  if (!looked) ask();
  if (later) *later = opening;
  return bus;
}
uint32_t vui_portal_send(DBusMessage *m) {
  uint32_t number = 0;
  if (!bus || !x_dbus_connection_send(bus, m, &number)) return 0;
  send_all();
  unread = 1;
  return number;
}
