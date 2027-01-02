// platform (internal): native/linux/portal.c with a bus played here, for its answers and changes. linux.test.velt
// builds and runs it.
#include <stdio.h>
#include <sys/socket.h>
#include <sys/un.h>

#include "../../native/linux/portal.c"

double vui_now(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return (double)t.tv_sec + (double)t.tv_nsec / 1e9;
}
void vui_wake(void *context) { (void)context; }
static int told;
void vui_told_wishes(void) { told++; }
void vui_choose_take(DBusMessage *m) { (void)m; } // choose.c's test has these
void vui_choose_bus(void) {}

// A message: its values in a row, those inside a variant after a 'v'.
typedef struct { int type; uint32_t number; const char *text; double much; } value;
struct DBusMessage { int type; uint32_t answers; value values[7]; /* the last is 0 */ };
static value *at_of(DBusMessageIter *i) { return i->room[0]; }
static uint32_t init(DBusMessage *m, DBusMessageIter *i) { return i->room[0] = m->values, m->values[0].type != 0; }
static uint32_t next(DBusMessageIter *i) { return i->room[0] = at_of(i) + 1, at_of(i)->type != 0; }
static int type_at(DBusMessageIter *i) { return at_of(i)->type; }
static void into(DBusMessageIter *i, DBusMessageIter *inner) { inner->room[0] = at_of(i) + 1; }
static void basic(DBusMessageIter *i, void *to) {
  if (at_of(i)->type == 's') *(const char **)to = at_of(i)->text;
  else if (at_of(i)->type == 'd') *(double *)to = at_of(i)->much;
  else *(uint32_t *)to = at_of(i)->number;
}
static int kind(DBusMessage *m) { return m->type; }
static uint32_t answers(DBusMessage *m) { return m->answers; }
static uint32_t is_signal(DBusMessage *m, const char *interface, const char *name) {
  return m->type == 4 && !strcmp(interface, INTERFACE) && !strcmp(name, "SettingChanged");
}

static int wrong;
#define HOLDS(what) ((what) ? (void)0 : (void)(wrong = 1, printf("line %d: not %s\n", __LINE__, #what)))
static void start(void) {
  for (int i = 0; i < WISHES; i++) asked[i] = (uint32_t)i + 5;
  less[0] = less[1] = less[2] = -1;
}
static void answer(int wish, value v) {
  DBusMessage m = {RETURN, (uint32_t)wish + 5, {{.type = 'v'}, {.type = 'v'}, v}};
  take(&m);
}
static void refuse(int wish) {
  DBusMessage m = {ERROR, (uint32_t)wish + 5, {{.type = 's', .text = "none"}}};
  take(&m);
}
static void change(const char *space, const char *key, value v) {
  DBusMessage m = {4, 0, {{.type = 's', .text = space}, {.type = 's', .text = key}, {.type = 'v'}, v}};
  take(&m);
}
#define NUMBER(n) (value){.type = 'u', .number = n}
#define YES_NO(n) (value){.type = 'b', .number = n}
#define TEXT(t) (value){.type = 's', .text = t}
#define MUCH(d) (value){.type = 'd', .much = d}

// A bus that came late: what is asked of it.
static int sent;
static void add_match(DBusConnection *c, const char *rule, void *error) { (void)c, (void)rule, (void)error; }
static DBusMessage *call(const char *to, const char *path, const char *interface, const char *what) {
  static DBusMessage m;
  (void)to, (void)path, (void)interface, (void)what;
  return &m;
}
static uint32_t append(DBusMessage *m, int type, ...) { return (void)m, (void)type, 1; }
static uint32_t send_(DBusConnection *c, DBusMessage *m, uint32_t *serial) { return (void)c, (void)m, *serial = (uint32_t)++sent + 4; }
static int unsent = 1, waiting; // a message that the bus doesn't take, and answers that are here
static uint32_t has_unsent(DBusConnection *c) { return (void)c, unsent; }
static uint32_t read_write(DBusConnection *c, int milliseconds) { return (void)c, (void)milliseconds, 1; }
static DBusMessage *pop(DBusConnection *c) {
  static DBusMessage m = {RETURN, DARK + 5, {{.type = 'v'}, {.type = 'v'}, {.type = 'u', .number = 1}}};
  return (void)c, waiting-- > 0 ? &m : NULL;
}
static void unref(DBusMessage *m) { (void)m; }
static uint32_t descriptor(DBusConnection *c, int *fd) { return (void)c, *fd = 77, 1; }

// A session bus that takes a connection and never says a word.
static char folder[] = "/tmp/velvet-bus-XXXXXX";
static struct sockaddr_un at = {.sun_family = AF_UNIX};
static void deaf_bus(void) {
  char address[160];
  if (!mkdtemp(folder)) return;
  snprintf(at.sun_path, sizeof at.sun_path, "%s/bus", folder);
  snprintf(address, sizeof address, "unix:path=%s", at.sun_path);
  int s = socket(AF_UNIX, SOCK_STREAM, 0);
  if (bind(s, (struct sockaddr *)&at, sizeof at) || listen(s, 4)) puts("no socket");
  setenv("DBUS_SESSION_BUS_ADDRESS", address, 1);
}
static void no_bus(void) { unlink(at.sun_path), rmdir(folder); }

int main(void) {
  alarm(20);
  looked = 1;
  x_dbus_message_iter_init = init;
  x_dbus_message_iter_next = next;
  x_dbus_message_iter_get_arg_type = type_at;
  x_dbus_message_iter_recurse = into;
  x_dbus_message_iter_get_basic = basic;
  x_dbus_message_get_type = kind;
  x_dbus_message_get_reply_serial = answers;
  x_dbus_message_is_signal = is_signal;

  HOLDS(vui_os_less_motion() == 0 && vui_portal_fd() == -1); // nobody says anything
  // GNOME says whether there are animations.
  start();
  refuse(0);
  refuse(2);
  answer(1, YES_NO(1));
  HOLDS(vui_os_less_motion() == 0 && !asked[0] && !asked[1] && !asked[2]);
  change("org.gnome.desktop.interface", "enable-animations", YES_NO(0));
  HOLDS(vui_os_less_motion() == 1);
  change("org.gnome.desktop.interface", "font-name", TEXT("x"));
  change("elsewhere", "enable-animations", YES_NO(1));
  change("org.gnome.desktop.interface", "enable-animations", TEXT("x")); // no answer to that question
  HOLDS(vui_os_less_motion() == 1);
  // KDE how long they take.
  start();
  answer(2, TEXT("0"));
  HOLDS(vui_os_less_motion() == 1);
  change("org.kde.kdeglobals.KDE", "AnimationDurationFactor", TEXT("0.5"));
  HOLDS(vui_os_less_motion() == 0);
  change("org.kde.kdeglobals.KDE", "AnimationDurationFactor", TEXT(""));
  HOLDS(vui_os_less_motion() == 0);
  // The common name goes before both.
  start();
  answer(1, YES_NO(0));
  answer(0, NUMBER(0));
  HOLDS(vui_os_less_motion() == 0);
  change("org.freedesktop.appearance", "reduced-motion", NUMBER(1));
  answer(1, YES_NO(1)); // answered before: nobody asked again
  HOLDS(vui_os_less_motion() == 1 && less[1] == 1);
  // Dark colours, and a colour of the user's.
  HOLDS(vui_os_dark() == 0 && vui_os_accent() == -1);
  answer(DARK, NUMBER(1));
  HOLDS(vui_os_dark() == 1);
  change("org.freedesktop.appearance", "color-scheme", NUMBER(2));
  HOLDS(vui_os_dark() == 0);
  static const struct { double red, green, blue; int32_t is; } colors[] = {
      {1, 0.5, 0, 0xFF8000}, {0, 0, 0, 0}, {-1, -1, -1, -1}, {0, 0.2, 1, 0x0033FF}, {0, 0, 1.5, -1}};
  for (int i = 0; i < 5; i++) {
    DBusMessage m = {4, 0, {{.type = 's', .text = "org.freedesktop.appearance"}, {.type = 's', .text = "accent-color"},
                            {.type = 'r'}, {.type = 'd', .much = colors[i].red}, {.type = 'd', .much = colors[i].green},
                            {.type = 'd', .much = colors[i].blue}}};
    take(&m);
    HOLDS(vui_os_accent() == colors[i].is);
  }
  // How large the user wants text: a number, and nothing else under that name.
  HOLDS(vui_os_text_scale() == 1);
  answer(TEXT_SCALE, MUCH(1.25));
  HOLDS(vui_os_text_scale() == 1.25);
  change("org.gnome.desktop.interface", "text-scaling-factor", MUCH(2));
  HOLDS(vui_os_text_scale() == 2);
  change("org.gnome.desktop.interface", "text-scaling-factor", TEXT("3"));
  change("org.freedesktop.appearance", "text-scaling-factor", MUCH(3));
  HOLDS(vui_os_text_scale() == 2);
  // More contrast: GNOME's name where there is no common one, which goes before it. Nobody has less transparency.
  HOLDS(vui_os_more_contrast() == 0 && vui_os_less_transparency() == 0);
  answer(GNOME_CONTRAST, YES_NO(1));
  HOLDS(vui_os_more_contrast() == 1);
  change("org.gnome.desktop.a11y.interface", "high-contrast", YES_NO(0));
  HOLDS(vui_os_more_contrast() == 0);
  change("org.gnome.desktop.a11y.interface", "high-contrast", YES_NO(1));
  answer(CONTRAST, NUMBER(0));
  HOLDS(vui_os_more_contrast() == 0);
  change("org.freedesktop.appearance", "contrast", NUMBER(1));
  HOLDS(vui_os_more_contrast() == 1);
  change("org.freedesktop.appearance", "contrast", TEXT("0"));
  HOLDS(vui_os_more_contrast() == 1);
  change("org.freedesktop.appearance", "contrast", NUMBER(2));
  HOLDS(vui_os_more_contrast() == 0);
  // The loop takes a bus that opened after nobody waited for it any more, once.
  x_dbus_bus_add_match = add_match;
  x_dbus_message_new_method_call = call;
  x_dbus_message_append_args = append;
  x_dbus_connection_send = send_;
  x_dbus_connection_has_messages_to_send = has_unsent;
  x_dbus_connection_read_write = read_write;
  x_dbus_connection_pop_message = pop;
  x_dbus_message_unref = unref;
  x_dbus_connection_get_unix_fd = descriptor;
  opening = 1;
  HOLDS(vui_portal_fd() == -1 && opening && !sent);
  double began = vui_now();
  waiting = 1;
  opened.bus = (DBusConnection *)&opened;
  opened.over = 1;
  HOLDS(vui_portal_fd() == 77 && vui_portal_fd() == 77 && sent == WISHES && !opening);
  // An answer that came with the asking is told at once; and asking took no longer than it may.
  HOLDS(vui_os_dark() == 1 && told == 1);
  HOLDS(vui_now() - began < 1);
  told = 0;
  // One that never answers holds nobody up.
  bus = opened.bus = NULL;
  opened.over = looked = dark = 0;
  deaf_bus();
  HOLDS(vui_os_dark() == 0 && vui_portal_fd() == -1);
  no_bus();
  return wrong || told;
}
