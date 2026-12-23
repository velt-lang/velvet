// platform (internal): native/linux/portal.c with a bus played here, for its answers and changes. linux.test.velt
// builds and runs it.
#include <stdio.h>

#include "../../native/linux/portal.c"

double vui_now(void) { return 0; }
static int told;
void vui_told_wishes(void) { told++; }

// A message: its values in a row, those inside a variant after a 'v'.
typedef struct { int type; uint32_t number; const char *text; double much; } value;
struct DBusMessage { int type; uint32_t answers; value values[6]; };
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

int main(void) {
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
  return wrong || told;
}
