// platform (internal): native/linux/bus.c on two buses of the test's own, never the user's: whether somebody listens, and the
// way to the bus for accessibility. The test plays org.a11y.Bus. linux.test.velt builds and runs it.
#define _GNU_SOURCE
#include "../../native/linux/bus.c"

#include <sys/eventfd.h>
#include <time.h>

#include "server.h"

// Of server.h's that nothing here calls.
vui_event vui_next_event(void) { return (vui_event){0}; }
void vui_stop(void) {}

static int woken = -1, begun, ended, taken;
void vui_wake(void *context) {
  uint64_t one = 1;
  (void)context;
  if (write(woken, &one, 8) != 8) abort();
}
void atspi_begin(DBusConnection *b) { begun += b == bus; }
void atspi_take(DBusMessage *m) { taken += bus_dbus_message_get_type(m) == BUS_CALL; }
void atspi_end(void) { ended++; }

// A bus that ends with the test; gives its address.
static pid_t daemon_of(char *address, size_t room) {
  int says[2];
  char fd[24];
  if (pipe(says)) exit(1);
  snprintf(fd, sizeof fd, "--print-address=%d", says[1]);
  server = 0; // of its own: each ends with the test
  start_server((char *[]){"dbus-daemon", "--session", "--nofork", fd, NULL}, says[1]);
  close(says[1]);
  ssize_t n = read(says[0], address, room - 1);
  close(says[0]);
  address[n > 0 ? n - 1 : 0] = 0;
  if (!address[0]) puts("no bus"), exit(1);
  return server;
}

// org.a11y.Bus, played on the session's bus.
static DBusConnection *plays;
static char other[256];
static int on, asks, refuses;
static const char *property = "IsEnabled";
static void own(int yes) {
  DBusMessage *m = bus_dbus_message_new_method_call("org.freedesktop.DBus", "/org/freedesktop/DBus", "org.freedesktop.DBus",
                                                    yes ? "RequestName" : "ReleaseName");
  DBusMessageIter at;
  const char *name = NAME;
  uint32_t flags = 0;
  bus_dbus_message_iter_init_append(m, &at);
  bus_dbus_message_iter_append_basic(&at, 's', &name);
  if (yes) bus_dbus_message_iter_append_basic(&at, 'u', &flags);
  DBusMessage *answer = bus_dbus_connection_send_with_reply_and_block(plays, m, 2000, NULL);
  if (!answer) puts("no name");
  else bus_dbus_message_unref(answer);
  bus_dbus_message_unref(m);
}
static void say_enabled(DBusMessageIter *to) {
  DBusMessageIter all, one, value;
  const char *name = property;
  uint32_t is = (uint32_t)on;
  bus_dbus_message_iter_open_container(to, 'a', "{sv}", &all);
  bus_dbus_message_iter_open_container(&all, 'e', NULL, &one);
  bus_dbus_message_iter_append_basic(&one, 's', &name);
  bus_dbus_message_iter_open_container(&one, 'v', "b", &value);
  bus_dbus_message_iter_append_basic(&value, 'b', &is);
  bus_dbus_message_iter_close_container(&one, &value);
  bus_dbus_message_iter_close_container(&all, &one);
  bus_dbus_message_iter_close_container(to, &all);
}
static void say(DBusMessage *m) {
  bus_dbus_connection_send(plays, m, NULL);
  bus_dbus_message_unref(m);
}
static void change(int to) {
  DBusMessage *m = bus_dbus_message_new_signal(PATH, PROPERTIES, "PropertiesChanged");
  DBusMessageIter at, none;
  const char *of = STATUS;
  on = to;
  bus_dbus_message_iter_init_append(m, &at);
  bus_dbus_message_iter_append_basic(&at, 's', &of);
  say_enabled(&at);
  bus_dbus_message_iter_open_container(&at, 'a', "s", &none);
  bus_dbus_message_iter_close_container(&at, &none);
  say(m);
}
static void play(void) {
  bus_dbus_connection_read_write(plays, 0);
  for (DBusMessage *m; (m = bus_dbus_connection_pop_message(plays)); bus_dbus_message_unref(m)) {
    if (bus_dbus_message_get_type(m) != BUS_CALL) continue;
    DBusMessageIter at;
    const char *what = bus_dbus_message_get_member(m), *address = other;
    asks++;
    if (refuses) {
      say(bus_dbus_message_new_error(m, "org.velvet.No", "no"));
      continue;
    }
    DBusMessage *answer = bus_dbus_message_new_method_return(m);
    bus_dbus_message_iter_init_append(answer, &at);
    if (!strcmp(what, "GetAll")) say_enabled(&at);
    if (!strcmp(what, "GetAddress")) bus_dbus_message_iter_append_basic(&at, 's', &address);
    say(answer);
  }
}

// The loop, until `*what` is `want` (at most 5 s), or for `quiet` s when nothing is to come.
static double now(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return (double)t.tv_sec + (double)t.tv_nsec / 1e9;
}
static int turn(int *what, int want, double seconds) {
  for (double until = now() + seconds; (!what || *what != want) && now() < until;) {
    struct pollfd fds[4] = {{0}, {0}, {.fd = woken, .events = POLLIN}, {.fd = -1, .events = POLLIN}};
    bus_fds(fds);
    if (plays) bus_dbus_connection_get_unix_fd(plays, &fds[3].fd);
    poll(fds, 4, 10);
    uint64_t n;
    if (fds[2].revents && read(woken, &n, 8) != 8) abort();
    bus_read();
    if (plays) play();
  }
  return !what || *what == want;
}
#define COMES(what, want) HOLDS(turn(&(what), want, 5))
static void quiet(void) { turn(NULL, 0, 0.15); }

// No bus at all: nothing happens, nobody waits.
static void no_bus(void) {
  struct pollfd fds[2];
  unsetenv("DBUS_SESSION_BUS_ADDRESS");
  setenv("XDG_RUNTIME_DIR", "/nowhere", 1);
  bus_watch();
  bus_fds(fds);
  HOLDS(!busy && fds[0].fd == -1 && fds[1].fd == -1 && !begun);
}
// An address that nobody is at.
static void dead_bus(void) {
  setenv("DBUS_SESSION_BUS_ADDRESS", "unix:path=/nowhere/bus", 1);
  bus_watch();
  COMES(busy, 0);
  HOLDS(!session && !begun);
  bus_end();
}

int main(void) {
  (void)is, (void)stop_loop, (void)start_xvfb;
  alarm(60);
  char first[256];
  woken = eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC);

  // In a process each, as libdbus looks for the session's address once.
  void (*const without[])(void) = {no_bus, dead_bus};
  for (int i = 0; i < 2; i++) {
    int code = 0;
    fflush(stdout);
    pid_t child = forked();
    if (!child) without[i](), fflush(stdout), _exit(wrong);
    waitpid(child, &code, 0);
    HOLDS(code == 0);
  }

  pid_t session_daemon = daemon_of(first, sizeof first);
  daemon_of(other, sizeof other);
  setenv("DBUS_SESSION_BUS_ADDRESS", first, 1);
  bus_load();
  plays = bus_dbus_bus_get_private(SESSION, NULL);
  bus_dbus_connection_set_exit_on_disconnect(plays, 0);

  // Nobody has the name: nobody listens. Then it comes, and says no; and only then yes.
  bus_watch();
  bus_watch(); // once is enough
  COMES(busy, 0);
  quiet();
  HOLDS(session && !begun && !asks);
  own(1);
  COMES(asks, 1);
  quiet();
  HOLDS(!begun && !bus);
  change(1);
  COMES(begun, 1);
  HOLDS(bus && !ended);
  // Told again that they listen, nothing begins again. Then they go.
  change(1);
  quiet();
  HOLDS(begun == 1);
  // Either of the two that say so is enough.
  property = "ScreenReaderEnabled";
  change(1);
  property = "IsEnabled";
  change(0);
  quiet();
  HOLDS(bus && !ended);
  property = "ScreenReaderEnabled";
  change(0);
  property = "IsEnabled";
  COMES(ended, 1);
  HOLDS(!bus);
  // They go while the bus is being opened: it isn't kept.
  change(1);
  COMES(busy, 1);
  enabled = 0;
  heard();
  COMES(busy, 0);
  HOLDS(!bus && begun == 1 && ended == 1);
  // The one who tells goes: nobody listens. It comes again and is asked.
  change(1);
  COMES(begun, 2);
  own(0);
  COMES(ended, 2);
  own(1);
  COMES(begun, 3);
  // It has no address to give.
  change(0);
  COMES(ended, 3);
  refuses = 1;
  change(1);
  COMES(busy, 1);
  COMES(busy, 0);
  HOLDS(!bus && begun == 3);
  refuses = 0;
  change(0);
  quiet();
  // The bus for accessibility ends, and there is another.
  change(1);
  COMES(begun, 4);
  int was = asks;
  send_to(server, SIGTERM), waitpid(server, NULL, 0);
  daemon_of(other, sizeof other);
  COMES(ended, 4);
  COMES(begun, 5);
  HOLDS(asks > was && bus);
  // The session's ends: then nobody listens any more.
  bus_dbus_connection_close(plays), bus_dbus_connection_unref(plays), plays = NULL;
  send_to(session_daemon, SIGTERM), waitpid(session_daemon, NULL, 0);
  COMES(ended, 5);
  HOLDS(!bus && !session);
  bus_end();
  return wrong;
}
