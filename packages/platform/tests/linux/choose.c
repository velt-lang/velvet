// platform (internal): native/linux/choose.c and portal.c on a bus of the test's own that starts nobody, never the user's: so no real
// dialog can come. The test plays the desktop's portal. linux.test.velt builds and runs it.
#define _GNU_SOURCE
#define VUI_CHOOSE_PATIENCE 2
#include "../../native/linux/choose.c"

#include <poll.h>

#include "server.h"

static const char CONFIG[] = "<!DOCTYPE busconfig PUBLIC \"-//freedesktop//DTD D-Bus Bus Configuration 1.0//EN\" "
                             "\"http://www.freedesktop.org/standards/dbus/1.0/busconfig.dtd\"><busconfig><type>session</type>"
                             "<listen>unix:tmpdir=/tmp</listen><policy context=\"default\"><allow send_destination=\"*\"/>"
                             "<allow receive_sender=\"*\"/><allow own=\"*\"/></policy></busconfig>";
static pid_t start_bus(char *address, size_t room) {
  char file[] = "/tmp/velvet-choose-XXXXXX", config[64], fd[32];
  int says[2], to = mkstemp(file);
  if (to < 0 || write(to, CONFIG, sizeof CONFIG - 1) < 0 || pipe(says)) exit(1);
  close(to);
  snprintf(config, sizeof config, "--config-file=%s", file);
  snprintf(fd, sizeof fd, "--print-address=%d", says[1]);
  start_server((char *[]){"dbus-daemon", config, "--nofork", fd, NULL}, says[1]);
  close(says[1]);
  ssize_t n = read(says[0], address, room - 1);
  close(says[0]), unlink(file);
  address[n > 0 ? n - 1 : 0] = 0;
  if (!address[0]) puts("no bus"), exit(1);
  return server;
}

// The portal.
static DBusConnection *plays;
static enum { WELL, REFUSES, SILENT, OLD_HANDLE, HASTY } manner; // HASTY: the user is done before it says that the dialog is open
static uint32_t version = 4;
static int versions, opens, closes;
static char handle[300], parent[64], title[64], from[300];
static uint32_t folder, many, modal;
static void own(int yes) {
  DBusMessage *m = bus_dbus_message_new_method_call("org.freedesktop.DBus", "/org/freedesktop/DBus", "org.freedesktop.DBus",
                                                    yes ? "RequestName" : "ReleaseName");
  DBusMessageIter at;
  const char *name = DESKTOP;
  uint32_t flags = 0;
  bus_dbus_message_iter_init_append(m, &at);
  bus_dbus_message_iter_append_basic(&at, 's', &name);
  if (yes) bus_dbus_message_iter_append_basic(&at, 'u', &flags);
  DBusMessage *is = bus_dbus_connection_send_with_reply_and_block(plays, m, 2000, NULL);
  if (is) bus_dbus_message_unref(is);
  else puts("no name");
  bus_dbus_message_unref(m);
}
static void tell(DBusMessage *m) {
  bus_dbus_connection_send(plays, m, NULL);
  bus_dbus_message_unref(m);
}
// What the user did, heard of the dialog at `path`; `uris` ends with a NULL.
static void done(const char *path, uint32_t how, const char *const *uris) {
  DBusMessage *m = bus_dbus_message_new_signal(path, REQUEST, "Response");
  DBusMessageIter at, all, one, value, list;
  const char *names[2] = {"choices", "uris"}, *none = "none";
  bus_dbus_message_iter_init_append(m, &at);
  bus_dbus_message_iter_append_basic(&at, 'u', &how);
  bus_dbus_message_iter_open_container(&at, 'a', "{sv}", &all);
  for (int i = 0; i < 2 && uris; i++) {
    bus_dbus_message_iter_open_container(&all, 'e', NULL, &one);
    bus_dbus_message_iter_append_basic(&one, 's', &names[i]);
    bus_dbus_message_iter_open_container(&one, 'v', i ? "as" : "s", &value);
    if (i) {
      bus_dbus_message_iter_open_container(&value, 'a', "s", &list);
      for (; *uris; uris++) bus_dbus_message_iter_append_basic(&list, 's', uris);
      bus_dbus_message_iter_close_container(&value, &list);
    } else {
      bus_dbus_message_iter_append_basic(&value, 's', &none);
    }
    bus_dbus_message_iter_close_container(&one, &value);
    bus_dbus_message_iter_close_container(&all, &one);
  }
  bus_dbus_message_iter_close_container(&at, &all);
  tell(m);
}
static void keep(char *to, size_t room, DBusMessageIter *at) {
  const char *text = "";
  if (bus_dbus_message_iter_get_arg_type(at) == 's') bus_dbus_message_iter_get_basic(at, &text);
  snprintf(to, room, "%s", text);
}
static void read_options(DBusMessageIter *at) {
  DBusMessageIter all, one, value, byte;
  char name[64], token[64] = "", us[64];
  for (bus_dbus_message_iter_recurse(at, &all); bus_dbus_message_iter_get_arg_type(&all) == 'e'; bus_dbus_message_iter_next(&all)) {
    bus_dbus_message_iter_recurse(&all, &one);
    keep(name, sizeof name, &one);
    bus_dbus_message_iter_next(&one);
    bus_dbus_message_iter_recurse(&one, &value);
    int type = bus_dbus_message_iter_get_arg_type(&value);
    if (!strcmp(name, "handle_token")) keep(token, sizeof token, &value);
    if (!strcmp(name, "directory") && type == 'b') bus_dbus_message_iter_get_basic(&value, &folder);
    if (!strcmp(name, "multiple") && type == 'b') bus_dbus_message_iter_get_basic(&value, &many);
    if (!strcmp(name, "modal") && type == 'b') bus_dbus_message_iter_get_basic(&value, &modal);
    if (strcmp(name, "current_folder") || type != 'a') continue;
    size_t n = 0;
    for (bus_dbus_message_iter_recurse(&value, &byte); bus_dbus_message_iter_get_arg_type(&byte) == 'y' && n < sizeof from; n++) {
      bus_dbus_message_iter_get_basic(&byte, &from[n]);
      bus_dbus_message_iter_next(&byte);
    }
    HOLDS(n && !from[n - 1]); // it ends with a 0, as the portal wants it
  }
  // The portal's own rule for the path: the name of who asks, without its colon and with _ for each dot.
  snprintf(us, sizeof us, "%s", bus_dbus_bus_get_unique_name(vui_portal_bus(NULL)) + 1);
  for (char *p = us; *p; p++) if (*p == '.') *p = '_';
  snprintf(handle, sizeof handle, "%s/request/%s/%s", HERE, us, token);
  HOLDS(strlen(token) > 16);
}
static void play(void) {
  bus_dbus_connection_read_write(plays, 0);
  for (DBusMessage *m; (m = bus_dbus_connection_pop_message(plays)); bus_dbus_message_unref(m)) {
    if (bus_dbus_message_get_type(m) != BUS_CALL) continue;
    DBusMessageIter at, value;
    const char *what = bus_dbus_message_get_member(m), *old = "/org/freedesktop/portal/desktop/request/old";
    if (!strcmp(what, "Close")) closes += !strcmp(bus_dbus_message_get_path(m), handle);
    if (!strcmp(what, "Get")) {
      versions++;
      if (!version) continue; // it says nothing at all
      DBusMessage *is = bus_dbus_message_new_method_return(m);
      bus_dbus_message_iter_init_append(is, &at);
      bus_dbus_message_iter_open_container(&at, 'v', "u", &value);
      bus_dbus_message_iter_append_basic(&value, 'u', &version);
      bus_dbus_message_iter_close_container(&at, &value);
      tell(is);
    }
    if (strcmp(what, "OpenFile")) continue;
    from[0] = 0, folder = many = modal = 9;
    bus_dbus_message_iter_init(m, &at);
    keep(parent, sizeof parent, &at), bus_dbus_message_iter_next(&at);
    keep(title, sizeof title, &at), bus_dbus_message_iter_next(&at);
    read_options(&at);
    opens++;
    if (manner == SILENT) continue;
    if (manner == REFUSES) {
      tell(bus_dbus_message_new_error(m, "org.velvet.No", "no"));
      continue;
    }
    if (manner == OLD_HANDLE) snprintf(handle, sizeof handle, "%s", old);
    if (manner == HASTY) done(handle, 1, NULL);
    DBusMessage *is = bus_dbus_message_new_method_return(m);
    const char *path = handle;
    bus_dbus_message_iter_init_append(is, &at);
    bus_dbus_message_iter_append_basic(&at, 'o', &path);
    tell(is);
  }
}

// The loop, as app.c has it; and what was told.
static int heard, chosen;
static char chose[600];
static void turn(int *what, int want, double seconds) {
  for (double until = vui_now() + seconds; (!what || *what != want) && vui_now() < until;) {
    struct pollfd fds[2] = {{.fd = vui_portal_fd(), .events = POLLIN}, {.fd = -1, .events = POLLIN}};
    if (plays) bus_dbus_connection_get_unix_fd(plays, &fds[1].fd);
    poll(fds, 2, 10);
    if (fds[0].revents) vui_portal_read();
    if (plays) play();
    vui_run_due();
    for (vui_event e; (e = vui_next_event()).kind != VUI_NONE;) {
      if (e.kind != VUI_CHOSEN) continue;
      heard++;
      chosen = e.a;
      snprintf(chose, sizeof chose, "%s", e.text ? e.text : "");
    }
  }
  if (what) HOLDS(*what == want);
}
static void quiet(void) { turn(NULL, 0, 0.1); }

static vui_system system_ = {.choose = vui_choose};
static vui_window *w;
#define ASKS(flags, title, from) HOLDS(vui_window_choose(w, flags, title, from) == 1)
// Asks, and the dialog comes.
static void open_one(int32_t flags) {
  int n = opens + 1;
  ASKS(flags, "", "");
  turn(&opens, n, 5);
  quiet();
}
static void comes_(int line, int32_t what, const char *text, int late_) {
  double began = vui_now();
  turn(&heard, 1, 5);
  // Not only once nobody waits any more.
  if (vui_now() - began > 1.5 && !late_) wrong = 1, printf("line %d: it took %g s\n", line, vui_now() - began);
  quiet();
  if (heard != 1 || chosen != what || strcmp(chose, text)) {
    printf("line %d: heard %d times, %d, \"%s\"\n", line, heard, chosen, chose);
    wrong = 1;
  }
  HOLDS(!dialogs && !w->choosing);
  heard = chosen = 0, chose[0] = 0;
}
#define COMES(what, text) comes_(__LINE__, what, text, 0)
#define COMES_LATE(what) comes_(__LINE__, what, "", 1)

int main(void) {
  (void)is, (void)stop_loop, (void)start_xvfb;
  alarm(60);
  char address[256];
  pid_t bus = start_bus(address, sizeof address);
  setenv("DBUS_SESSION_BUS_ADDRESS", address, 1);
  bus_load();
  plays = bus_dbus_bus_get_private(0, NULL);
  if (!plays) return puts("no bus"), 1;
  bus_dbus_connection_set_exit_on_disconnect(plays, 0);
  w = calloc(1, sizeof *w);
  w->on = &system_;
  static const char *const ONE[] = {"file:///home/a%20b/%C3%A9", NULL}, *const NO_FILE[] = {"https://example.com/a", "file:///a%0Ab", NULL};
  static const char *const SOME[] = {"file:///a", "file:///b%0Ac", "file:///d/", NULL}, *const NOTHING[] = {NULL};

  // The bus opens only after a while: the asking waits for it.
  own(1);
  send_to(bus, SIGSTOP);
  vui_begin();
  ASKS(0, "", "");
  HOLDS(dialogs && dialogs->stage == WAITS);
  quiet();
  HOLDS(!heard);
  send_to(bus, SIGCONT);
  turn(&opens, 1, 5);
  done(handle, 1, NULL);
  COMES(VUI_CHOSEN_NONE, "");
  // Nobody is the portal.
  own(0);
  ASKS(0, "", "");
  COMES(VUI_CHOSEN_CANNOT, "");
  own(1);
  // One that has no folders, and one that has.
  version = 2;
  ASKS(VUI_CHOOSE_FOLDER, "", "");
  COMES(VUI_CHOSEN_CANNOT, "");
  HOLDS(versions == 2 && opens == 1);
  version = 3;
  ASKS(VUI_CHOOSE_FOLDER, "Open \xC3\xA9", "/home/\xE9 b");
  turn(&opens, 2, 5);
  HOLDS(folder == 1 && many == 0 && modal == 1 && !parent[0] && !strcmp(title, "Open \xC3\xA9") && !strcmp(from, "/home/\xE9 b"));
  // The user takes longer than the portal may. Asked again meanwhile there is no second one.
  turn(NULL, 0, 2.2);
  HOLDS(!heard && !vui_window_choose(w, 0, "", ""));
  done("/org/freedesktop/portal/desktop/request/1_1/velvet", 0, ONE); // somebody else's
  quiet();
  HOLDS(!heard && opens == 2);
  done(handle, 0, ONE);
  COMES(VUI_CHOSEN_PATHS, "/home/a b/\xC3\xA9\n");
  done(handle, 0, ONE); // heard twice it counts once
  quiet();
  HOLDS(!heard);
  // Several; a title that is no text; no place to begin.
  version = 4;
  ASKS(VUI_CHOOSE_MANY, "\xFF", "not/whole");
  turn(&opens, 3, 5);
  HOLDS(folder == 0 && many == 1 && !from[0] && !strcmp(title, "\xEF\xBF\xBD"));
  done(handle, 0, SOME);
  COMES(VUI_CHOSEN_PATHS, "/a\n/d/\n");
  // Chosen, and nothing that could be heard; and what isn't as it should be.
  const char *const *no[] = {NO_FILE, NOTHING, NULL};
  for (int i = 0; i < 3; i++) open_one(0), done(handle, 0, no[i]), COMES(VUI_CHOSEN_CANNOT, "");
  // Nothing chosen; and ended in another way.
  open_one(0), done(handle, 1, NULL), COMES(VUI_CHOSEN_NONE, "");
  open_one(0), done(handle, 2, NULL), COMES(VUI_CHOSEN_CANNOT, "");
  // The answer before the portal says that there is a dialog; and a portal with chose of its own.
  manner = HASTY;
  ASKS(0, "", ""), COMES(VUI_CHOSEN_NONE, "");
  manner = OLD_HANDLE;
  open_one(0), done(handle, 0, ONE), COMES(VUI_CHOSEN_PATHS, "/home/a b/\xC3\xA9\n");
  // It opens none; or says nothing, and is heard to close what may come yet.
  manner = REFUSES;
  ASKS(0, "", ""), COMES(VUI_CHOSEN_CANNOT, "");
  HOLDS(!closes);
  manner = SILENT;
  ASKS(0, "", ""), COMES_LATE(VUI_CHOSEN_CANNOT);
  turn(&closes, 1, 5);
  version = 0;
  ASKS(0, "", ""), COMES_LATE(VUI_CHOSEN_CANNOT);
  version = 4, manner = WELL;
  // The window closes: the dialog goes, and nothing is heard, not even of an answer that was on its way.
  open_one(0);
  vui_choose_closed(w);
  w->choosing = 0;
  turn(&closes, 2, 5);
  done(handle, 0, ONE);
  quiet();
  HOLDS(!heard && !dialogs);
  // What the user did is taken in while something is sent: the loop's file descriptor has nothing any more then.
  open_one(0), done(handle, 1, NULL), usleep(50000);
  DBusMessage *any = bus_dbus_message_new_signal("/a", "org.velvet.A", "A");
  HOLDS(vui_portal_send(any));
  bus_dbus_message_unref(any);
  COMES(VUI_CHOSEN_NONE, "");
  // The portal ends, and then the bus.
  open_one(0), own(0), COMES(VUI_CHOSEN_CANNOT, "");
  own(1);
  open_one(0);
  send_to(bus, SIGKILL), waitpid(bus, NULL, 0); // without a word to anybody
  COMES(VUI_CHOSEN_CANNOT, "");
  bus_dbus_connection_close(plays), bus_dbus_connection_unref(plays), plays = NULL;
  ASKS(0, "", ""), COMES(VUI_CHOSEN_CANNOT, "");
  vui_never(w);
  free(w);
  return wrong;
}
