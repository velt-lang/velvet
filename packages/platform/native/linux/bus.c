// Whether a screen reader is there, by org.a11y.Status on the session's bus, and the bus for accessibility, whose address
// org.a11y.Bus gives. Opening a bus and asking for the address have no limit, so another thread does both, as for the
// portal's. Without a bus, or without these two on it, nobody listens, and nothing else comes of it.
#include "bus.h"

#include <dlfcn.h>
#include <pthread.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "../vui.h"

#define DEFINE(gives, name, takes) gives(*bus_##name) takes;
BUS_FUNCTIONS(DEFINE)

static const char NAME[] = "org.a11y.Bus", PATH[] = "/org/a11y/bus", STATUS[] = "org.a11y.Status";
static const char PROPERTIES[] = "org.freedesktop.DBus.Properties";
enum { SESSION = 0, PATIENCE = 5000 /* ms, for an answer */ };

static DBusConnection *session, *bus;
static int watching, listened; // `listened`: somebody listens, by what the session's bus said last

// What the thread gives the loop. One thread at a time: `busy` until the loop has taken it.
static struct {
  pthread_mutex_t one;
  int over;
  DBusConnection *session, *bus;
} given = {.one = PTHREAD_MUTEX_INITIALIZER};
static int busy, again; // `again`: it is to look for the session's bus once it is done

static void load(void) {
  void *lib = dlopen("libdbus-1.so.3", RTLD_NOW | RTLD_LOCAL);
  int ok = lib != NULL;
#define FIND(gives, name, takes) ok = ok && (*(void **)&bus_##name = dlsym(lib, #name)) != NULL;
  BUS_FUNCTIONS(FIND)
  if (!ok || !bus_dbus_threads_init_default()) bus_dbus_message_unref = NULL;
}
int bus_load(void) {
  static pthread_once_t once = PTHREAD_ONCE_INIT;
  pthread_once(&once, load);
  return bus_dbus_message_unref != NULL;
}

static void end(DBusConnection **c) {
  if (!*c) return;
  bus_dbus_connection_close(*c);
  bus_dbus_connection_unref(*c);
  *c = NULL;
}
// It would end the program with the bus otherwise.
static DBusConnection *mine(DBusConnection *c) {
  if (c) bus_dbus_connection_set_exit_on_disconnect(c, 0);
  return c;
}
static DBusMessage *call(const char *path, const char *interface, const char *what) {
  DBusMessage *m = bus_dbus_message_new_method_call(NAME, path, interface, what);
  // Nobody is started for us: who isn't there doesn't listen.
  if (m) bus_dbus_message_set_auto_start(m, 0);
  return m;
}

static void *open_session(void *none) {
  DBusConnection *c = bus_load() ? mine(bus_dbus_bus_get_private(SESSION, NULL)) : NULL;
  if (c) {
    bus_dbus_bus_add_match(c, "type='signal',path='/org/a11y/bus',interface='org.freedesktop.DBus.Properties'", NULL);
    bus_dbus_bus_add_match(c, "type='signal',member='NameOwnerChanged',arg0='org.a11y.Bus'", NULL);
  }
  pthread_mutex_lock(&given.one);
  given.session = c;
  given.over = 1;
  pthread_mutex_unlock(&given.one);
  vui_wake(NULL);
  return none;
}
// By a connection of its own, as the first one is the loop's.
static void *open_bus(void *none) {
  DBusConnection *s = mine(bus_dbus_bus_get_private(SESSION, NULL)), *c = NULL;
  DBusMessage *m = s ? call(PATH, NAME, "GetAddress") : NULL;
  DBusMessage *answer = m ? bus_dbus_connection_send_with_reply_and_block(s, m, PATIENCE, NULL) : NULL;
  DBusMessageIter at;
  if (answer && bus_dbus_message_iter_init(answer, &at) && bus_dbus_message_iter_get_arg_type(&at) == 's') {
    const char *address;
    bus_dbus_message_iter_get_basic(&at, &address);
    c = mine(bus_dbus_connection_open_private(address, NULL));
    if (c && !bus_dbus_bus_register(c, NULL)) end(&c);
  }
  if (answer) bus_dbus_message_unref(answer);
  if (m) bus_dbus_message_unref(m);
  end(&s);
  pthread_mutex_lock(&given.one);
  given.bus = c;
  given.over = 1;
  pthread_mutex_unlock(&given.one);
  vui_wake(NULL);
  return none;
}
static void start(void *(*what)(void *)) {
  // The program's signals are not for this thread.
  sigset_t all, before;
  sigfillset(&all);
  pthread_sigmask(SIG_SETMASK, &all, &before);
  pthread_t thread;
  busy = !pthread_create(&thread, NULL, what, NULL);
  pthread_sigmask(SIG_SETMASK, &before, NULL);
  if (busy) pthread_detach(thread);
}

static uint32_t asked; // the number of the question for both properties; 0: it is answered
static void ask(void) {
  DBusMessage *m = call(PATH, PROPERTIES, "GetAll");
  DBusMessageIter at;
  const char *of = STATUS;
  if (!m) return;
  bus_dbus_message_iter_init_append(m, &at);
  bus_dbus_message_iter_append_basic(&at, 's', &of);
  bus_dbus_connection_send(session, m, &asked);
  bus_dbus_message_unref(m);
}

static int enabled, reader; // IsEnabled and ScreenReaderEnabled: either will do
static void heard(void) {
  listened = enabled || reader;
  if (listened && !bus && !busy) start(open_bus);
  if (!listened && bus) {
    atspi_end();
    end(&bus);
  }
}
// {name: variant of a bool}
static void learn(DBusMessageIter *all) {
  DBusMessageIter one, pair, value;
  if (bus_dbus_message_iter_get_arg_type(all) != 'a') return;
  bus_dbus_message_iter_recurse(all, &one);
  for (; bus_dbus_message_iter_get_arg_type(&one) == 'e'; bus_dbus_message_iter_next(&one)) {
    const char *name;
    uint32_t is;
    bus_dbus_message_iter_recurse(&one, &pair);
    if (bus_dbus_message_iter_get_arg_type(&pair) != 's') return;
    bus_dbus_message_iter_get_basic(&pair, &name);
    if (!bus_dbus_message_iter_next(&pair) || bus_dbus_message_iter_get_arg_type(&pair) != 'v') return;
    bus_dbus_message_iter_recurse(&pair, &value);
    if (bus_dbus_message_iter_get_arg_type(&value) != 'b') continue;
    bus_dbus_message_iter_get_basic(&value, &is);
    if (!strcmp(name, "IsEnabled")) enabled = (int)is;
    if (!strcmp(name, "ScreenReaderEnabled")) reader = (int)is;
  }
  heard();
}
static void take(DBusMessage *m) {
  DBusMessageIter at;
  int type = bus_dbus_message_get_type(m), some = (int)bus_dbus_message_iter_init(m, &at);
  if (asked && (type == BUS_RETURN || type == BUS_ERROR) && bus_dbus_message_get_reply_serial(m) == asked) {
    asked = 0;
    if (type == BUS_RETURN && some) learn(&at);
  } else if (bus_dbus_message_is_signal(m, "org.freedesktop.DBus", "NameOwnerChanged")) {
    // The one that tells came, went or is another.
    enabled = reader = 0;
    heard();
    ask();
  } else if (some && bus_dbus_message_is_signal(m, PROPERTIES, "PropertiesChanged")) {
    const char *of = "";
    if (bus_dbus_message_iter_get_arg_type(&at) != 's') return;
    bus_dbus_message_iter_get_basic(&at, &of);
    if (!strcmp(of, STATUS) && bus_dbus_message_iter_next(&at)) learn(&at);
  }
}

static void take_given(void) {
  pthread_mutex_lock(&given.one);
  int over = given.over;
  DBusConnection *s = given.session, *b = given.bus;
  if (over) given.over = 0, given.session = given.bus = NULL;
  pthread_mutex_unlock(&given.one);
  if (!over) return;
  busy = 0;
  if (s && watching) {
    session = s;
    again = 0;
    ask();
  } else if (b && !listened) {
    end(&b); // they went while it was opened
  } else if (b) {
    bus = b;
    atspi_begin(bus);
  }
  if (!watching) end(&s);
  if (again) again = 0, start(open_session);
}
// Gives 0 when the bus ended.
static int read_all(DBusConnection *c, void (*to)(DBusMessage *)) {
  int there = (int)bus_dbus_connection_read_write(c, 0);
  // (What a message brings about may close the bus.)
  for (DBusMessage *m; (c == bus || c == session) && (m = bus_dbus_connection_pop_message(c));) {
    to(m);
    bus_dbus_message_unref(m);
  }
  return there || (c != bus && c != session);
}

void bus_watch(void) {
  // Without an address libdbus would start a bus of its own.
  const char *address = getenv("DBUS_SESSION_BUS_ADDRESS"), *run = getenv("XDG_RUNTIME_DIR");
  char socket[256];
  if (watching) return;
  watching = 1;
  if (!address || !address[0]) {
    if (!run || strlen(run) > 200) return;
    if (access(strcat(strcpy(socket, run), "/bus"), F_OK)) return;
  }
  if (busy) again = 1;
  else start(open_session);
}
void bus_fds(struct pollfd fds[2]) {
  if (busy) take_given();
  DBusConnection *const both[2] = {session, bus};
  for (int i = 0; i < 2; i++) {
    fds[i] = (struct pollfd){.fd = -1, .events = POLLIN};
    if (!both[i]) continue;
    bus_dbus_connection_get_unix_fd(both[i], &fds[i].fd);
    // A long answer doesn't go out in one piece.
    if (bus_dbus_connection_has_messages_to_send(both[i])) fds[i].events |= POLLOUT;
  }
}
void bus_read(void) {
  if (busy) take_given();
  if (session && !read_all(session, take)) {
    // The session's bus ended.
    enabled = reader = 0;
    heard();
    end(&session);
  }
  if (bus && !read_all(bus, atspi_take)) {
    // The one for accessibility did; if somebody still listens there is a new one, or none for good.
    atspi_end();
    end(&bus);
    if (session) ask();
  }
}
void bus_end(void) {
  if (bus) atspi_end();
  end(&bus);
  end(&session);
  enabled = reader = listened = watching = again = 0;
  asked = 0;
}
void bus_test(DBusConnection *c) {
  bus_end();
  watching = 1;
  bus = c;
  atspi_begin(bus);
}
const char *bus_name(void) { return bus ? bus_dbus_bus_get_unique_name(bus) : ""; }
