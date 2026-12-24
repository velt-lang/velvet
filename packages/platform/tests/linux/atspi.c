// platform (internal): native/linux/atspi.c over a bus of the test's own: what a reader is told when something changes,
// what it may ask for, and that a window nobody listens to has nothing of it. What a whole tree sounds like is the common
// test's.
// linux.test.velt builds and runs it, with what finds memory that is lost or used too late.
#include "../../native/linux/atspi_test.c"

#include <errno.h> // the program's name
#include <math.h>

static int wrong;
#define HOLDS(what) ((what) ? (void)0 : (void)(wrong = 1, printf("line %d: not %s\n", __LINE__, #what)))
static void is(int line, const char *got, const char *want) {
  if (!strcmp(got, want)) return;
  wrong = 1;
  printf("line %d: %s\n     not %s\n", line, got, want);
}
#define IS(got, want) is(__LINE__, got, want)

// --- An update, node by node, its parts in the order of their bits.
static struct { _Alignas(8) char all[1 << 14]; size_t length, node; } out;
static void put(const void *what, size_t bytes) {
  memcpy(out.all + out.length, what, bytes);
  out.length += bytes;
}
static heard_node *now(void) { return (heard_node *)(void *)(out.all + out.node); }
static heard_update *head(void) { return (heard_update *)(void *)out.all; }
static void begin(int64_t root, int64_t focus) {
  memset(&out, 0, sizeof out);
  put(&(heard_update){.version = HEARD_VERSION, .root = root, .focus = focus}, sizeof(heard_update));
}
static void add_node(int64_t id, uint32_t role, uint32_t is, int32_t can) {
  out.node = out.length;
  heard_node n = {.size = sizeof n, .role = role, .id = id, .states = is, .can = can};
  n.x = 10, n.y = 20, n.width = 100, n.height = 50;
  put(&n, sizeof n);
  head()->nodes++;
}
static void part(uint32_t bit) {
  while (out.length % 8) out.all[out.length++] = 0;
  now()->parts |= bit;
  now()->size = (uint32_t)(out.length - out.node);
}
static void add_text(uint32_t bit, const char *what) {
  uint32_t bytes = (uint32_t)strlen(what);
  put(&bytes, 4);
  put(what, bytes + 1);
  part(bit);
}
static void add_number(uint32_t bit, double v) { put(&v, 8), part(bit); }
static void add_ids(uint32_t bit, int count, const int64_t *all) {
  put((uint32_t[]){(uint32_t)count, 0}, 8);
  put(all, 8 * (size_t)count);
  part(bit);
}
#define IDS(bit, ...) add_ids(bit, sizeof((int64_t[]){__VA_ARGS__}) / 8, (int64_t[]){__VA_ARGS__})
static void gone(int64_t id) { put(&id, 8), head()->gone++; }
static void give(vui_window *w) { vui_window_heard(w, out.all, (int64_t)out.length); }

// --- Another who listens, and writes down each notice: "StateChanged focused 1 of 3".
static DBusConnection *ear;
static char noted[4096];
static void note(DBusMessage *m) {
  char *to = noted + strlen(noted);
  size_t room = sizeof noted - strlen(noted);
  const char *of = bus_dbus_message_get_interface(m), *at = bus_dbus_message_get_path(m);
  const char *id = strrchr(at, '/') + 1, *between = noted[0] ? "; " : "";
  iter all, in, two;
  if (strncmp(of, SPI, strlen(SPI)) || !bus_dbus_message_iter_init(m, &all)) return;
  if (!strcmp(of, SPI "Cache")) {
    bus_dbus_message_iter_recurse(&all, &in);
    if (next_is(&in, 'r')) bus_dbus_message_iter_recurse(&in, &two);
    else two = in;
    text_at(&two);
    snprintf(to, room, "%s%s %s", between, bus_dbus_message_get_member(m), strrchr(text_at(&two), '/') + 1);
    return;
  }
  char value[128] = "";
  int32_t a = 0;
  const char *detail = text_at(&all);
  bus_dbus_message_iter_get_basic(&all, &a);
  bus_dbus_message_iter_next(&all);
  bus_dbus_message_iter_next(&all);
  bus_dbus_message_iter_recurse(&all, &in);
  if (next_is(&in, 's')) snprintf(value, sizeof value, " \"%s\"", text_at(&in));
  if (next_is(&in, 'd')) {
    double v;
    bus_dbus_message_iter_get_basic(&in, &v);
    snprintf(value, sizeof value, " %g", v);
  }
  if (next_is(&in, 'r')) {
    bus_dbus_message_iter_recurse(&in, &two);
    text_at(&two);
    snprintf(value, sizeof value, " node %s", strrchr(text_at(&two), '/') + 1);
  }
  const char *what = bus_dbus_message_get_member(m), *space = *detail ? " " : "";
  snprintf(to, room, "%s%s%s%s %d of %s%s", between, what, space, detail, a, id, value);
}
// All that was told until now.
static const char *notices(void) {
  static char last[4096];
  iter at;
  noted[0] = 0;
  // What the adapter answers now comes after all that it told; and then a word from us, after which nothing is missing.
  DBusMessage *m = ask("/org/a11y/atspi/accessible/root", "org.freedesktop.DBus.Peer", "Ping", &at);
  if (m) bus_dbus_message_unref(m);
  m = bus_dbus_message_new_signal("/end", "org.velvet.Test", "End");
  bus_dbus_connection_send(client, m, NULL);
  bus_dbus_message_unref(m);
  int end = 0;
  for (double until = vui_now() + 5; !end && vui_now() < until;) {
    bus_dbus_connection_read_write(client, 0);
    bus_dbus_connection_read_write(ear, 1);
    for (; !end && (m = bus_dbus_connection_pop_message(ear)); bus_dbus_message_unref(m)) {
      if (bus_dbus_message_get_type(m) != BUS_SIGNAL) continue;
      end = (int)bus_dbus_message_is_signal(m, "org.velvet.Test", "End");
      if (!end) note(m);
    }
  }
  HOLDS(end);
  return strcpy(last, noted);
}

// What came into the queue for the program: "heard 1; ask 4 1 of 3 0".
static const char *queue(void) {
  static char all[1024];
  all[0] = 0;
  for (vui_event e; (e = vui_next_event()).kind;) {
    char *to = all + strlen(all);
    size_t room = sizeof all - strlen(all);
    if (e.kind == VUI_HEARD) snprintf(to, room, "%sheard %d", all[0] ? "; " : "", e.a);
    if (e.kind != VUI_ASK) continue;
    long long id = (long long)((uint64_t)(uint32_t)e.d << 32 | (uint32_t)e.c);
    snprintf(to, room, "%s%d %d of %lld %g", all[0] ? "; " : "", e.a, e.b, id, e.x);
  }
  return all;
}

// A window with a button "Go on", a slider, and a list of two that scrolls. The list's id needs more than 32 bits.
enum { WINDOW = 1, BUTTON, WORD, SLIDER, PEAR, PLUM, FIG };
static const int64_t LIST = 7ll << 32 | 9;
static void button(const char *word, uint32_t is) {
  add_node(BUTTON, HEARD_ROLE_button, is, HEARD_CAN_PRESS | HEARD_CAN_FOCUS | HEARD_CAN_MENU);
  IDS(HEARD_CHILDREN, WORD);
  add_node(WORD, HEARD_ROLE_text, 0, 0);
  add_text(HEARD_TEXT, word);
}
static void slider(double v) {
  add_node(SLIDER, HEARD_ROLE_slider, 0, HEARD_CAN_FOCUS | HEARD_CAN_STEP | HEARD_CAN_SET_NUMBER);
  add_text(HEARD_LABEL, "Loudness");
  add_number(HEARD_VALUE, v);
}
static void list_head(void) {
  add_node(LIST, HEARD_ROLE_listbox, 0, HEARD_CAN_SCROLL);
  put((float[]){0, 5, 0, 500}, 16);
  part(HEARD_SCROLL);
}
static void item(int64_t id, const char *label, uint32_t is) {
  add_node(id, HEARD_ROLE_option, is, HEARD_CAN_PRESS | HEARD_CAN_SHOW);
  add_text(HEARD_LABEL, label);
}
static void first_tree(void) {
  begin(WINDOW, BUTTON);
  add_node(WINDOW, HEARD_ROLE_window, 0, 0);
  IDS(HEARD_CHILDREN, BUTTON, SLIDER, LIST);
  button("Go on", 0);
  slider(1);
  list_head();
  IDS(HEARD_CHILDREN, PEAR, PLUM);
  item(PEAR, "Pear", 2u << HEARD_SELECTED);
  item(PLUM, "Plum", 1u << HEARD_SELECTED | 1u << HEARD_DISABLED);
  put((uint32_t[]){2, 0}, 8);
  put((uint32_t[]){2}, 4), put("up", 3), put("\0", 1);
  put((uint32_t[]){4}, 4), put("down", 5), put("\0\0\0\0\0\0", 7);
  part(HEARD_ACTIONS);
}

int main(void) {
  alarm(60);
  if (system("command -v dbus-daemon > /dev/null")) return 77;
  if (vui_begin()) return 1;
  vui_window *w = vui_window_open("Title", 30, 40, 400, 300, 1, 0);
  vui_window_set_visible(w, 1);
  queue();

  // Nobody listens: a tree and an announcement leave nothing behind.
  first_tree();
  give(w);
  vui_window_announce(w, "Hello", 0);
  HOLDS(!w->heard);
  IS(queue(), "");
  IS(bus_name(), "");

  vui_test_reader(w, 1);
  if (!client) return puts("no bus"), 1;
  ear = join(address);
  bus_dbus_bus_add_match(ear, "type='signal'", NULL);
  bus_dbus_connection_read_write(ear, 0);
  IS(queue(), "heard 1");
  IS(vui_test_hears(w), ""); // the window is empty until the program gives its tree
  notices();
  give(w);
  IS(notices(), "ChildrenChanged add 0 of root node 1; Create 0 of 1 \"Title\"");
  IS(vui_test_hears(w), "window \"Title\"\n"
                        "  button \"Go on\" focused\n"
                        "  slider \"Loudness\" value 1\n"
                        "  listbox\n"
                        "    option \"Pear\" selected\n"
                        "    option \"Plum\" not selected disabled actions \"up\", \"down\"");
  IS(vui_test_hears_boxes(w), "window \"Title\" at 10, 20 is 100 x 50\n"
                              "  button \"Go on\" at 20, 40 is 100 x 50\n"
                              "  slider \"Loudness\" at 20, 40 is 100 x 50\n"
                              "  listbox at 20, 40 is 100 x 50\n"
                              "    option \"Pear\" at 30, 55 is 100 x 50\n"
                              "    option \"Plum\" at 30, 55 is 100 x 50");

  // What changes, and only that. A text is the name of the button around it.
  begin(WINDOW, SLIDER);
  button("Stop", 2u << HEARD_CHECKED | 1u << HEARD_BUSY);
  slider(2);
  give(w);
  IS(notices(), "StateChanged busy 1 of 2; StateChanged pressed 1 of 2; PropertyChange accessible-name 0 of 2 \"Stop\"; "
                "PropertyChange accessible-value 0 of 4 2; "
                "StateChanged focused 0 of 2; StateChanged focused 1 of 4");
  // Also when the button itself wasn't sent. One that isn't pressed is still one that can be.
  begin(WINDOW, SLIDER);
  add_node(WORD, HEARD_ROLE_text, 0, 0);
  add_text(HEARD_TEXT, "Wait");
  give(w);
  IS(notices(), "PropertyChange accessible-name 0 of 2 \"Wait\"");
  // With a name of its own the button is a node with a text in it, which is told of from then on; and then no more.
  begin(WINDOW, SLIDER);
  add_node(BUTTON, HEARD_ROLE_button, 2u << HEARD_CHECKED | 1u << HEARD_BUSY,
           HEARD_CAN_PRESS | HEARD_CAN_FOCUS | HEARD_CAN_MENU);
  add_text(HEARD_LABEL, "Now");
  IDS(HEARD_CHILDREN, WORD);
  give(w);
  IS(notices(), "PropertyChange accessible-name 0 of 2 \"Now\"; ChildrenChanged add 0 of 2 node 3; AddAccessible 3");
  begin(WINDOW, SLIDER);
  add_node(WORD, HEARD_ROLE_text, 0, 0);
  add_text(HEARD_TEXT, "Soon");
  give(w);
  IS(notices(), "PropertyChange accessible-name 0 of 3 \"Soon\"");
  begin(WINDOW, SLIDER);
  button("Soon", 2u << HEARD_CHECKED | 1u << HEARD_BUSY);
  give(w);
  IS(notices(), "PropertyChange accessible-name 0 of 2 \"Soon\"; ChildrenChanged remove 0 of 2 node 3; RemoveAccessible 3");
  begin(WINDOW, SLIDER);
  button("Stop", 1u << HEARD_CHECKED);
  give(w);
  HOLDS(strstr(vui_test_hears(w), "button \"Stop\" not checked\n"));
  notices();
  // The same again is no news.
  begin(WINDOW, SLIDER);
  slider(2);
  give(w);
  IS(notices(), "");
  // One leaves a list and two come. The places are those of the moment.
  begin(WINDOW, SLIDER);
  list_head();
  IDS(HEARD_CHILDREN, FIG, PEAR);
  item(FIG, "Fig", 1u << HEARD_SELECTED);
  item(PEAR, "Pear", 1u << HEARD_SELECTED);
  gone(PLUM);
  give(w);
  IS(notices(), "RemoveAccessible 6; ChildrenChanged remove 1 of 30064771081 node 6; "
                "ChildrenChanged add 0 of 30064771081 node 7; AddAccessible 7; StateChanged selected 0 of 5");

  // A child that comes before the one it is in is told of once too.
  begin(WINDOW, SLIDER);
  item(PLUM, "Plum", 0);
  list_head();
  IDS(HEARD_CHILDREN, PLUM, FIG, PEAR);
  give(w);
  IS(notices(), "AddAccessible 6; ChildrenChanged add 0 of 30064771081 node 6");
  begin(WINDOW, SLIDER);
  list_head();
  IDS(HEARD_CHILDREN, FIG, PEAR);
  gone(PLUM);
  give(w);
  notices();
  // Two texts come, one of them only a button's name.
  begin(WINDOW, SLIDER);
  add_node(31, HEARD_ROLE_text, 0, 0);
  add_text(HEARD_TEXT, "A word");
  add_node(33, HEARD_ROLE_text, 0, 0);
  add_text(HEARD_TEXT, "Its name");
  add_node(32, HEARD_ROLE_button, 0, 0);
  IDS(HEARD_CHILDREN, 33);
  list_head();
  IDS(HEARD_CHILDREN, FIG, PEAR, 31, 32);
  give(w);
  const char *came = notices();
  HOLDS(strstr(came, "AddAccessible 31") && strstr(came, "AddAccessible 32") && !strstr(came, "AddAccessible 33"));
  begin(WINDOW, SLIDER);
  list_head();
  IDS(HEARD_CHILDREN, FIG, PEAR);
  gone(31), gone(32), gone(33);
  give(w);
  notices();

  // What may be asked comes into the queue; which is gone, disabled or can't do it refuses.
  HOLDS(vui_test_ask(w, BUTTON, VUI_ASK_PRESS, 0, 0, 0, NULL) && vui_test_ask(w, BUTTON, VUI_ASK_FOCUS, 0, 0, 0, NULL));
  HOLDS(vui_test_ask(w, BUTTON, VUI_ASK_MENU, 0, 0, 0, NULL));
  IS(queue(), "1 0 of 2 0; 2 0 of 2 0; 1024 0 of 2 0");
  HOLDS(vui_test_ask(w, SLIDER, VUI_ASK_STEP, 1, 0, 0, NULL) && vui_test_ask(w, SLIDER, VUI_ASK_STEP, -1, 0, 0, NULL));
  HOLDS(vui_test_ask(w, SLIDER, VUI_ASK_SET_NUMBER, 0, 0.5, 0, NULL));
  IS(queue(), "4 1 of 4 0; 4 -1 of 4 0; 8 0 of 4 0.5");
  HOLDS(vui_test_ask(w, LIST, VUI_ASK_SCROLL, VUI_EDIT_PAGE_DOWN, 0, 0, NULL));
  HOLDS(vui_test_ask(w, PEAR, VUI_ASK_SHOW, 0, 0, 0, NULL));
  HOLDS(!vui_test_ask(w, LIST, VUI_ASK_SCROLL, VUI_EDIT_RIGHT, 0, 0, NULL)); // there is nothing more that way
  IS(queue(), "2048 12 of 30064771081 0; 256 0 of 5 0");
  HOLDS(!vui_test_ask(w, PLUM, VUI_ASK_PRESS, 0, 0, 0, NULL) && !vui_test_ask(w, PLUM, VUI_ASK_SHOW, 0, 0, 0, NULL));
  HOLDS(!vui_test_ask(w, PEAR, VUI_ASK_FOCUS, 0, 0, 0, NULL));
  HOLDS(!vui_test_ask(w, BUTTON, VUI_ASK_SET_NUMBER, 0, 1, 0, NULL));
  HOLDS(!vui_test_ask(w, BUTTON, VUI_ASK_OPEN, 0, 0, 0, NULL) && !vui_test_ask(w, 99, VUI_ASK_FOCUS, 0, 0, 0, NULL));
  IS(queue(), "");
  begin(WINDOW, SLIDER);
  add_node(BUTTON, HEARD_ROLE_menuitem, 1u << HEARD_DISABLED | 1u << HEARD_EXPANDED, 0xFFF);
  put((uint32_t[]){1, 0, 2}, 12), put("up", 3);
  part(HEARD_ACTIONS);
  notices();
  gone(WORD);
  give(w);
  HOLDS(!strstr(notices(), "RemoveAccessible")); // nobody knew of it
  // Only to be shown may be asked of it.
  for (int32_t bit = 1; bit <= VUI_ASK_REPLACE; bit <<= 1) {
    HOLDS(vui_test_ask(w, BUTTON, bit, 0, 0, 0, NULL) == (bit == VUI_ASK_SHOW));
  }
  IS(queue(), "256 0 of 2 0");
  begin(WINDOW, SLIDER);
  add_node(BUTTON, HEARD_ROLE_menuitem, 1u << HEARD_EXPANDED, 0xFFF);
  put((uint32_t[]){2, 0, 2}, 12), put("up", 3), put("\0", 1);
  put((uint32_t[]){4}, 4), put("down", 5);
  part(HEARD_ACTIONS);
  give(w);
  HOLDS(vui_test_ask(w, BUTTON, VUI_ASK_NAMED, 1, 0, 0, NULL) && !vui_test_ask(w, BUTTON, VUI_ASK_NAMED, 2, 0, 0, NULL));
  HOLDS(vui_test_ask(w, BUTTON, VUI_ASK_OPEN, 0, 0, 0, NULL) && vui_test_ask(w, BUTTON, VUI_ASK_CLOSE, 0, 0, 0, NULL));
  HOLDS(vui_test_ask(w, BUTTON, VUI_ASK_DISMISS, 0, 0, 0, NULL));
  IS(queue(), "4096 1 of 2 0; 64 0 of 2 0; 128 0 of 2 0; 512 0 of 2 0");

  // Which one is at a place, by the window's corner.
  iter at, in;
  char path[96];
  snprintf(path, sizeof path, "/org/a11y/atspi/accessible/%lld/1", (long long)w->number);
  DBusMessage *m = question(path, SPI "Component", "GetAccessibleAtPoint", "iiu", (given){.number = {115, 88, 1}});
  HOLDS(m && bus_dbus_message_iter_init(m, &at));
  bus_dbus_message_iter_recurse(&at, &in);
  text_at(&in);
  IS(strrchr(text_at(&in), '/'), "/5");
  bus_dbus_message_unref(m);

  // Any program may send any number: more than an int holds, or none at all.
  static const double numbers[] = {4e9, -4e9, NAN, INFINITY, 7};
  static const int32_t kept[] = {INT32_MAX, INT32_MIN, 0, INT32_MAX, 7};
  for (int i = 0; i < 5; i++) {
    int32_t is = 1;
    const char *root = "/org/a11y/atspi/accessible/root";
    m = question(root, "org.freedesktop.DBus.Properties", "Set", "ssv",
                 (given){.text = {SPI "Application", "Id"}, .value = numbers[i]});
    HOLDS(m);
    if (m) bus_dbus_message_unref(m);
    m = property(root, SPI "Application", "Id", &at);
    bus_dbus_message_iter_get_basic(&at, &is);
    bus_dbus_message_unref(m);
    HOLDS(is == kept[i]);
  }
  HOLDS(!vui_test_ask(w, SLIDER, VUI_ASK_SET_NUMBER, 0, NAN, 0, NULL));
  IS(queue(), "");
  m = question(path, SPI "Accessible", "GetChildAtIndex", "u", (given){.number = {-294967296}}); // 4,000,000,000
  HOLDS(m && bus_dbus_message_iter_init(m, &at));
  bus_dbus_message_iter_recurse(&at, &in);
  text_at(&in);
  IS(text_at(&in), "/org/a11y/atspi/null");
  bus_dbus_message_unref(m);

  // Announced, and what is live and changes.
  vui_window_announce(w, "Link copied", 0);
  vui_window_announce(w, "Fire", 1);
  IS(vui_test_announced(w), "Link copied\n! Fire");
  IS(vui_test_announced(w), "");
  notices();
  vui_window_announce(w, "Link copied", 0);
  vui_window_announce(w, "Fire", 1);
  IS(notices(), "Announcement 1 of 1 \"Link copied\"; Announcement 2 of 1 \"Fire\"");

  // The window's own: its title is its name when it has no other; the keyboard, and whether it shows.
  vui_window_set_title(w, "Other");
  IS(notices(), "PropertyChange accessible-name 0 of 1 \"Other\"");
  vui_window_focus(w);
  IS(notices(), "StateChanged showing 1 of 1; Activate 0 of 1 \"Other\"; StateChanged active 1 of 1; "
                "StateChanged focused 1 of 4");
  vui_window_set_visible(w, 0);
  HOLDS(strstr(notices(), "StateChanged showing 0 of 1"));

  // A second window that nobody listens to is no part of it; one that is listened to comes after the first.
  vui_window *second = vui_window_open("Second", 0, 0, 100, 100, 1, 0);
  HOLDS(!second->heard);
  vui_test_reader(second, 1);
  queue(), notices();
  first_tree();
  give(second);
  HOLDS(strstr(notices(), "ChildrenChanged add 1 of root node 1"));
  // Another root in it has the second place too.
  begin(FIG, 0);
  add_node(FIG, HEARD_ROLE_dialog, 0, 0);
  give(second);
  HOLDS(strstr(notices(), "ChildrenChanged remove 1 of root node 1"));
  begin(WINDOW, 0);
  add_node(WINDOW, HEARD_ROLE_window, 0, 0);
  gone(FIG);
  give(second);
  notices();
  vui_window_close(second);
  IS(notices(), "Destroy 0 of 1 \"Second\"; ChildrenChanged remove 1 of root node 1");

  // Another root: the window is another object. Bytes that are no update change nothing.
  begin(FIG, 0);
  add_node(FIG, HEARD_ROLE_dialog, 0, 0);
  head()->version++;
  give(w);
  IS(notices(), "");
  head()->version--;
  static const int64_t all[] = {WINDOW, BUTTON, SLIDER, 0, PEAR};
  for (int i = 0; i < 5; i++) gone(all[i] ? all[i] : LIST);
  give(w);
  const char *told = notices();
  HOLDS(strstr(told, "ChildrenChanged remove 0 of root node 1") && strstr(told, "ChildrenChanged add 0 of root node 7"));
  IS(vui_test_hears(w), "dialog \"Other\"");

  // They go: the program is told, and nothing is left.
  queue();
  vui_test_reader(w, 0);
  IS(queue(), "heard 0");
  IS(notices(), "Destroy 0 of 7 \"Other\"; ChildrenChanged remove 0 of root node 7");
  HOLDS(!w->heard);
  HOLDS(!strcmp(vui_test_hears(w), ""));
  vui_test_reader(w, 1);
  IS(queue(), "heard 1");
  first_tree();
  give(w);
  vui_window_close(w); // while they listen
  IS(notices(), "ChildrenChanged add 0 of root node 1; Create 0 of 1 \"Other\"; Activate 0 of 1 \"Other\"; "
                "StateChanged focused 1 of 2; Destroy 0 of 1 \"Other\"; ChildrenChanged remove 0 of root node 1");

  // No text ends the program that isn't UTF-8: half a letter in a title, and a program's own name in Latin-1.
  program_invocation_short_name = "caf\xE9";
  w = vui_window_open("Half \xF0\x9F", 0, 0, 100, 100, 1, 0);
  vui_test_reader(w, 1);
  begin(WINDOW, 0);
  add_node(WINDOW, HEARD_ROLE_window, 0, 0);
  give(w);
  HOLDS(!strncmp(vui_test_hears(w), "window \"Half \xEF\xBF\xBD", 16));
  char *name = text_of("/org/a11y/atspi/accessible/root", SPI "Accessible", "Name");
  IS(name, "caf\xEF\xBF\xBD");
  free(name);
  // A tree that goes round comes to an end.
  begin(WINDOW, 0);
  add_node(WINDOW, HEARD_ROLE_window, 0, 0);
  IDS(HEARD_CHILDREN, PEAR);
  add_node(PEAR, HEARD_ROLE_group, 0, 0);
  IDS(HEARD_CHILDREN, PLUM);
  add_node(PLUM, HEARD_ROLE_group, 0, 0);
  IDS(HEARD_CHILDREN, PEAR);
  give(w);
  m = ask("/org/a11y/atspi/cache", SPI "Cache", "GetItems", &at);
  HOLDS(m);
  if (m) bus_dbus_message_unref(m);
  vui_window_close(w);
  return wrong;
}
