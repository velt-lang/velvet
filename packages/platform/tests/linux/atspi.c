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
  put(&(heard_update){.version = HEARD_VERSION, .number = 7, .root = root, .focus = focus}, sizeof(heard_update));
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
    int n = snprintf(to, room, "%s%d %d of %lld %g", all[0] ? "; " : "", e.a, e.b, id, e.x);
    if (e.a == VUI_ASK_SELECT) snprintf(to + n, room - (size_t)n, " to %g", e.y);
    if (e.a == VUI_ASK_REPLACE) snprintf(to + n, room - (size_t)n, " to %g \"%s\"", e.y, e.text);
    if (e.a == VUI_ASK_SET_TEXT) snprintf(to + n, room - (size_t)n, " \"%s\"", e.text);
  }
  return all;
}

// A window with a button "Go on", a slider, and a list of two that scrolls. The list's id needs more than 32 bits.
enum { WINDOW = 1, BUTTON, WORD, SLIDER, PEAR, PLUM, FIG };
static const int64_t FRUIT = 7ll << 32 | 9;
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
  add_node(FRUIT, HEARD_ROLE_listbox, 0, HEARD_CAN_SCROLL);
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
  IDS(HEARD_CHILDREN, BUTTON, SLIDER, FRUIT);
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

// --- Fields

// What is answered: its texts and numbers one after the other; "refused".
static const char *said(vui_window *w, int64_t id, const char *of, const char *what, const char *types, given g) {
  static char all[512];
  char path[96], full[64];
  iter at;
  snprintf(path, sizeof path, "/org/a11y/atspi/accessible/%lld/%lld", (long long)w->number, (long long)id);
  snprintf(full, sizeof full, SPI "%s", of);
  DBusMessage *m = question(path, full, what, types, g);
  all[0] = 0;
  if (!m) return "refused";
  bus_dbus_message_iter_init(m, &at);
  for (int type; (type = bus_dbus_message_iter_get_arg_type(&at));) {
    char *to = all + strlen(all);
    size_t room = sizeof all - strlen(all);
    const char *space = all[0] ? " " : "";
    int32_t v = 0;
    if (type == 's') {
      snprintf(to, room, "%s\"%s\"", space, text_at(&at));
      continue;
    }
    if (type == 'r') { // an object, by its id
      iter two;
      bus_dbus_message_iter_recurse(&at, &two);
      text_at(&two);
      snprintf(to, room, "%snode %s", space, strrchr(text_at(&two), '/') + 1);
      bus_dbus_message_iter_next(&at);
      continue;
    }
    if (type == 'a') { // a list, item by item
      iter all_of;
      bus_dbus_message_iter_recurse(&at, &all_of);
      snprintf(to, room, "%s[", space);
      for (; next_is(&all_of, 'i') || next_is(&all_of, 'r'); bus_dbus_message_iter_next(&all_of)) {
        to = all + strlen(all);
        if (next_is(&all_of, 'i')) {
          bus_dbus_message_iter_get_basic(&all_of, &v);
          sprintf(to, " %d", v);
          continue;
        }
        iter two;
        bus_dbus_message_iter_recurse(&all_of, &two);
        text_at(&two);
        sprintf(to, " %s", strrchr(text_at(&two), '/') + 1);
      }
      strcat(all, " ]");
      bus_dbus_message_iter_next(&at);
      continue;
    }
    if (type == 'i' || type == 'b') bus_dbus_message_iter_get_basic(&at, &v), snprintf(to, room, "%s%d", space, v);
    else snprintf(to, room, "%s%c", space, type);
    bus_dbus_message_iter_next(&at);
  }
  bus_dbus_message_unref(m);
  return all;
}
// A property that is a number, a pair of them or a node; "refused".
static const char *has_property(vui_window *w, int64_t id, const char *of, const char *name) {
  static char all[64];
  char path[96], full[64];
  iter value, two;
  int32_t v[2] = {0, 0};
  snprintf(path, sizeof path, "/org/a11y/atspi/accessible/%lld/%lld", (long long)w->number, (long long)id);
  snprintf(full, sizeof full, SPI "%s", of);
  DBusMessage *m = property(path, full, name, &value);
  if (!m) return "refused";
  if (next_is(&value, 'i')) {
    bus_dbus_message_iter_get_basic(&value, v);
    snprintf(all, sizeof all, "%d", v[0]);
  } else {
    bus_dbus_message_iter_recurse(&value, &two);
    if (next_is(&two, 's')) {
      text_at(&two);
      snprintf(all, sizeof all, "node %s", strrchr(text_at(&two), '/') + 1);
    } else {
      for (int i = 0; i < 2; i++, bus_dbus_message_iter_next(&two)) bus_dbus_message_iter_get_basic(&two, &v[i]);
      snprintf(all, sizeof all, "%d %d", v[0], v[1]);
    }
  }
  bus_dbus_message_unref(m);
  return all;
}
#define TEXT(what, types, ...) said(w, LETTER, "Text", what, types, (given){__VA_ARGS__})
#define EDIT(what, types, ...) said(w, LETTER, "EditableText", what, types, (given){__VA_ARGS__})

enum { LETTER = 20, FIRST, SECOND, SECRET, DOTS, FIND, CHOICE };
#define FAMILY "\U0001F468\u200D\U0001F469\u200D\U0001F467" // one letter: 5 characters, 8 units
static void add_list(uint32_t bit, const int32_t *all, uint32_t many) {
  put((uint32_t[]){many, 0}, 8);
  put(all, 4 * (size_t)many);
  part(bit);
}
#define LIST(...) (int32_t[]){__VA_ARGS__}, sizeof((int32_t[]){__VA_ARGS__}) / 4
// One in lines 20 high, each letter 10 wide.
static void paragraph(int64_t id, float y, const char *text, const int32_t *letters, uint32_t many, const int32_t *words,
                      uint32_t word_count, const int32_t *lines, uint32_t line_count) {
  float tops[8], places[64];
  uint32_t line = 0, first = 0;
  add_node(id, HEARD_ROLE_paragraph, 0, 0);
  now()->x = 0, now()->y = y, now()->width = 200, now()->height = 20 * (float)line_count;
  add_text(HEARD_TEXT, text);
  add_list(HEARD_LETTERS, letters, many);
  add_list(HEARD_WORDS, words, word_count);
  add_list(HEARD_LINES, lines, line_count);
  for (uint32_t i = 0; i < line_count; i++) tops[2 * i] = 20 * (float)i, tops[2 * i + 1] = 20;
  for (uint32_t i = 0; i < many; i++) {
    if (line + 1 < line_count && letters[i] >= lines[line + 1]) line++, first = i;
    places[2 * i] = 10 * (float)(i - first), places[2 * i + 1] = 10;
  }
  put((uint32_t[]){2 * line_count, 0}, 8), put(tops, 8 * line_count), part(HEARD_TOPS);
  put((uint32_t[]){2 * many, 0}, 8), put(places, 8 * many), part(HEARD_PLACES);
}
static void select_in(int64_t anchor, int32_t anchor_at, int64_t caret, int32_t caret_at) {
  put(&(heard_selection){anchor, caret, anchor_at, caret_at}, sizeof(heard_selection));
  part(HEARD_SELECTION);
}
static const uint32_t MULTI = 1u << HEARD_MULTILINE, HIDDEN = 1u << HEARD_SECRET;
static const int32_t WRITES = HEARD_CAN_FOCUS | HEARD_CAN_SET_TEXT | HEARD_CAN_SELECT;
static void letter(uint32_t is, int32_t can, int64_t anchor, int32_t anchor_at, int64_t caret, int32_t caret_at) {
  add_node(LETTER, HEARD_ROLE_textbox, MULTI | is, can);
  add_text(HEARD_LABEL, "Letter");
  IDS(HEARD_CHILDREN, FIRST, SECOND);
  select_in(anchor, anchor_at, caret, caret_at);
}
static void first_line(void) {
  paragraph(FIRST, 0, "Hi " FAMILY " you", LIST(0, 1, 2, 3, 11, 12, 13, 14), LIST(0, 3, 12), LIST(0, 12));
}
// One line of plain letters.
static void plain(int64_t id, const char *text) {
  int32_t letters[32], many = (int32_t)strlen(text);
  for (int32_t i = 0; i < many; i++) letters[i] = i;
  paragraph(id, 40, text, letters, (uint32_t)many, LIST(0), LIST(0));
}
static void secret(const char *dots, int32_t many) {
  add_node(SECRET, HEARD_ROLE_textbox, HIDDEN, WRITES);
  IDS(HEARD_CHILDREN, DOTS);
  select_in(DOTS, many, DOTS, many);
  add_node(DOTS, HEARD_ROLE_paragraph, 0, 0);
  add_text(HEARD_TEXT, dots);
}
// "Hi F you\na😀b": 12 characters, the \n, 3 more; in UTF-16 15, 1 and 4.
static void fields_tree(void) {
  begin(WINDOW, LETTER);
  add_node(WINDOW, HEARD_ROLE_window, 0, 0);
  IDS(HEARD_CHILDREN, LETTER, SECRET, FIND, CHOICE);
  letter(0, WRITES, FIRST, 12, SECOND, 3);
  first_line();
  paragraph(SECOND, 40, "a\U0001F600b", LIST(0, 1, 3), LIST(0), LIST(0));
  secret("\u2022\u2022", 2);
  add_node(FIND, HEARD_ROLE_searchbox, 0, WRITES);
  add_node(CHOICE, HEARD_ROLE_combobox, 0, HEARD_CAN_OPEN);
}
// What a reader is told that this one is under; "": nothing.
static const char *under(vui_window *w, int64_t id) {
  static char all[24];
  char path[96];
  iter at, in, one, list, two;
  snprintf(path, sizeof path, "/org/a11y/atspi/accessible/%lld/%lld", (long long)w->number, (long long)id);
  DBusMessage *m = ask(path, SPI "Accessible", "GetRelationSet", &at);
  all[0] = 0;
  if (!m) return "refused";
  for (bus_dbus_message_iter_recurse(&at, &in); next_is(&in, 'r'); bus_dbus_message_iter_next(&in)) {
    uint32_t kind;
    bus_dbus_message_iter_recurse(&in, &one);
    bus_dbus_message_iter_get_basic(&one, &kind);
    bus_dbus_message_iter_next(&one);
    bus_dbus_message_iter_recurse(&one, &list);
    if (kind != RELATION_NODE_CHILD_OF || !next_is(&list, 'r')) continue;
    bus_dbus_message_iter_recurse(&list, &two);
    text_at(&two);
    snprintf(all, sizeof all, "%s", strrchr(text_at(&two), '/') + 1);
  }
  bus_dbus_message_unref(m);
  return all;
}

static void changes_of_a_text(void) {
  // Which "l" it was is known by the caret only.
  const struct { const char *was, *is; long caret; field_change c; } all[] = {
      {"helo", "hello", 3, {2, 0, 1}}, {"helo", "hello", 4, {3, 0, 1}}, {"helo", "hello", -1, {3, 0, 1}},
      {"hello", "helo", 2, {2, 1, 0}}, {"hello", "helo", 0, {3, 1, 0}}, {"", "ab", 2, {0, 0, 2}}, {"ab", "", 0, {0, 2, 0}},
      {"one two", "one 2", 5, {4, 3, 1}}, {"aa", "aaaa", 2, {0, 0, 2}}, {"abab", "ababab", 4, {2, 0, 2}},
      {"\U0001F600", "\U0001F601", 1, {0, 1, 1}}, {"aa", "aaa", 9, {2, 0, 1}}, {"aaa", "aab", 1, {2, 1, 1}}};
  for (size_t i = 0; i < sizeof all / sizeof *all; i++) {
    field_change c = field_changed(all[i].was, all[i].is, all[i].caret);
    if (!memcmp(&c, &all[i].c, sizeof c)) continue;
    wrong = 1;
    printf("change %zu: at %ld, %ld went and %ld came\n", i, c.at, c.removed, c.added);
  }
}
static void fields(void) {
  vui_window *w = vui_window_open("Fields", 30, 40, 400, 300, 1, 0);
  vui_window_set_visible(w, 1);
  vui_test_reader(w, 1);
  fields_tree();
  give(w);
  const char *all = vui_test_hears(w);
  HOLDS(strstr(all, "textbox \"Letter\" text \"Hi " FAMILY " you\\na\U0001F600b\" selected 12 to 19 multiline focused\n"));
  HOLDS(strstr(all, "textbox text \"\u2022\u2022\" caret 2 secret\n"));
  HOLDS(strstr(all, "searchbox\n") && !strstr(all, "paragraph"));
  IS(said(w, FIND, "Text", "GetText", "ii", (given){.number = {0, -1}}), "\"\"");
  IS(said(w, CHOICE, "Text", "GetText", "ii", (given){.number = {0, -1}}), "refused");

  // Its parts. An emoji is one letter, of several characters.
  IS(TEXT("GetText", "ii", .number = {9, 14}), "\"you\na\"");
  IS(TEXT("GetText", "ii", .number = {14, 15}), "\"\U0001F600\"");
  IS(TEXT("GetText", "ii", .number = {12, 99}), "\"\na\U0001F600b\"");
  IS(TEXT("GetText", "ii", .number = {5, 2}), "\"\"");
  IS(TEXT("GetCharacterAtOffset", "i", .number = {14}), "128512");
  IS(TEXT("GetCharacterAtOffset", "i", .number = {16}), "0");
  IS(TEXT("GetStringAtOffset", "iu", .number = {5, 0}), "\"" FAMILY "\" 3 8");
  IS(TEXT("GetStringAtOffset", "iu", .number = {14, 0}), "\"\U0001F600\" 14 15");
  IS(TEXT("GetStringAtOffset", "iu", .number = {16, 0}), "\"\" 16 16");
  IS(TEXT("GetStringAtOffset", "iu", .number = {4, 1}), "\"" FAMILY " \" 3 9");
  IS(TEXT("GetStringAtOffset", "iu", .number = {4, 3}), "\"Hi " FAMILY " \" 0 9");
  IS(TEXT("GetStringAtOffset", "iu", .number = {10, 3}), "\"you\n\" 9 13");
  IS(TEXT("GetStringAtOffset", "iu", .number = {10, 4}), "\"Hi " FAMILY " you\n\" 0 13");
  IS(TEXT("GetStringAtOffset", "iu", .number = {16, 3}), "\"a\U0001F600b\" 13 16");
  IS(TEXT("GetStringAtOffset", "iu", .number = {4, 5}), "refused");
  IS(TEXT("GetTextAtOffset", "iu", .number = {10, 5}), "\"you\n\" 9 13");
  IS(TEXT("GetTextBeforeOffset", "iu", .number = {10, 5}), "\"Hi " FAMILY " \" 0 9");
  IS(TEXT("GetTextBeforeOffset", "iu", .number = {1, 1}), "\"\" 0 0");
  IS(TEXT("GetTextAfterOffset", "iu", .number = {10, 6}), "\"a\U0001F600b\" 13 16");
  IS(TEXT("GetTextAfterOffset", "iu", .number = {14, 6}), "\"\" 16 16");
  IS(TEXT("GetAttributes", "i", .number = {4}), "[ ] 0 16");
  IS(TEXT("GetAttributeRun", "i", .number = {4}), "[ ] 0 16");
  IS(TEXT("GetBoundedRanges", ""), "refused");

  // Where they are: the field is at 20, 40 in the window; another line, and two lines at once.
  IS(TEXT("GetCharacterExtents", "iu", .number = {1, 1}), "30 40 10 20");
  IS(TEXT("GetCharacterExtents", "iu", .number = {10, 1}), "30 60 10 20");
  IS(TEXT("GetCharacterExtents", "iu", .number = {10, 2}), "20 40 10 20");
  IS(TEXT("GetRangeExtents", "iiu", .number = {8, 11, 1}), "20 40 50 40");
  IS(TEXT("GetOffsetAtPoint", "iiu", .number = {45, 85, 1}), "15");
  IS(TEXT("GetOffsetAtPoint", "iiu", .number = {5, 85, 1}), "-1");

  // The selection, and asking for another: in UTF-16, as the program counts.
  IS(TEXT("GetNSelections", ""), "1");
  IS(TEXT("GetSelection", "i", .number = {0}), "9 15");
  IS(TEXT("GetSelection", "i", .number = {1}), "0 0");
  queue();
  IS(TEXT("SetCaretOffset", "i", .number = {15}), "1");
  IS(TEXT("SetCaretOffset", "i", .number = {-1}), "1");
  IS(TEXT("SetSelection", "iii", .number = {0, 8, 14}), "1");
  IS(TEXT("SetSelection", "iii", .number = {1, 8, 14}), "0");
  IS(TEXT("AddSelection", "ii", .number = {0, 1}), "0"); // there is one
  IS(TEXT("RemoveSelection", "i", .number = {0}), "1");
  IS(queue(), "32 0 of 20 19 to 19; 32 0 of 20 20 to 20; 32 0 of 20 11 to 17; 32 0 of 20 19 to 19");
  IS(TEXT("SetCaretOffset", ""), "refused");
  IS(TEXT("ScrollSubstringTo", "iiu", .number = {0, 1, 0}), "0"); // it can't be shown
  HOLDS(vui_test_ask(w, LETTER, VUI_ASK_SELECT, 0, 19, 12, NULL) && vui_test_ask(w, LETTER, VUI_ASK_SELECT, 0, 3, 3, NULL));
  HOLDS(vui_test_ask(w, LETTER, VUI_ASK_SET_TEXT, 0, 0, 0, "New"));
  IS(queue(), "32 0 of 20 19 to 12; 32 0 of 20 3 to 3; 16 0 of 20 0 \"New\"");

  // Its notices: the text first, then the caret and the selection. Nobody hears of a paragraph.
  notices();
  begin(WINDOW, LETTER);
  letter(0, WRITES, SECOND, 4, SECOND, 4);
  paragraph(SECOND, 40, "a\U0001F600cb", LIST(0, 1, 3, 4), LIST(0), LIST(0));
  give(w);
  IS(notices(), "TextChanged insert 15 of 20 \"c\"; TextCaretMoved 16 of 20; TextSelectionChanged 0 of 20");
  begin(WINDOW, LETTER);
  paragraph(SECOND, 40, "a\U0001F600", LIST(0, 1), LIST(0), LIST(0));
  give(w); // without the field itself, whose caret is beyond the end now
  IS(notices(), "TextChanged delete 15 of 20 \"cb\"; TextCaretMoved 15 of 20");
  begin(WINDOW, LETTER);
  letter(0, WRITES, FIRST, 0, FIRST, 2);
  give(w);
  IS(notices(), "TextCaretMoved 2 of 20; TextSelectionChanged 0 of 20");
  begin(WINDOW, LETTER);
  letter(0, WRITES, FIRST, 0, FIRST, 2);
  first_line();
  give(w);
  IS(notices(), "");
  // A paragraph more is a \n more, and no node for a reader.
  begin(WINDOW, LETTER);
  add_node(LETTER, HEARD_ROLE_textbox, MULTI, WRITES);
  add_text(HEARD_LABEL, "Letter");
  IDS(HEARD_CHILDREN, FIRST, SECOND, PEAR);
  select_in(FIRST, 0, FIRST, 2);
  plain(PEAR, "end");
  give(w);
  IS(notices(), "TextChanged insert 15 of 20 \"\nend\"");
  begin(WINDOW, LETTER);
  letter(0, WRITES, FIRST, 0, FIRST, 2);
  gone(PEAR);
  give(w);
  IS(notices(), "TextChanged delete 15 of 20 \"\nend\"");

  // A password: how many letters, never which. What is put in goes to the program, and is told of as a dot.
  begin(WINDOW, LETTER);
  secret("\u2022\u2022\u2022", 3);
  give(w);
  IS(notices(), "TextChanged insert 2 of 23 \"\u2022\"; TextCaretMoved 3 of 23");
  IS(said(w, SECRET, "Text", "GetText", "ii", (given){.number = {0, -1}}), "\"\u2022\u2022\u2022\"");
  queue();
  IS(said(w, SECRET, "EditableText", "InsertText", "isi", (given){.text = {"a"}, .number = {0, 1}}), "1");
  IS(said(w, SECRET, "EditableText", "DeleteText", "ii", (given){.number = {0, 1}}), "1");
  IS(queue(), "8192 7 of 23 0 to 0 \"a\"; 8192 7 of 23 0 to 1 \"\"");
  IS(said(w, SECRET, "EditableText", "SetTextContents", "s", (given){.text = {"new"}}), "1");
  IS(queue(), "16 0 of 23 0 \"new\"");

  // What is put in or taken out goes to the program with its place in UTF-16, and which update that is a place of.
  begin(WINDOW, LETTER);
  add_node(LETTER, HEARD_ROLE_textbox, 0, WRITES);
  IDS(HEARD_CHILDREN, SECOND);
  paragraph(SECOND, 40, "a\U0001F600b", LIST(0, 1, 3), LIST(0), LIST(0));
  gone(FIRST);
  give(w);
  IS(EDIT("InsertText", "isi", .text = {"\U0001F601xyz"}, .number = {2, 1}), "1");
  IS(EDIT("InsertText", "isi", .text = {"!"}, .number = {99, 9}), "1");
  IS(EDIT("DeleteText", "ii", .number = {1, 2}), "1");
  IS(EDIT("DeleteText", "ii", .number = {1, -1}), "1");
  IS(EDIT("DeleteText", "ii", .number = {2, 1}), "0");
  IS(queue(), "8192 7 of 20 3 to 3 \"\U0001F601\"; 8192 7 of 20 4 to 4 \"!\"; 8192 7 of 20 1 to 3 \"\"; "
              "8192 7 of 20 1 to 4 \"\"");
  HOLDS(!vui_test_ask(w, LETTER, VUI_ASK_REPLACE, 0, 2, 2, "x") && !vui_test_ask(w, LETTER, VUI_ASK_REPLACE, 0, 0, 1, "x"));
  IS(EDIT("InsertText", "s", .text = {"!"}), "refused");
  IS(EDIT("PasteText", "i", .number = {0}), "refused");
  IS(queue(), "");

  // A combobox shows its value as its text, or else the text in it. It is one piece, and nothing is selected in it.
  notices();
  begin(WINDOW, LETTER);
  add_node(CHOICE, HEARD_ROLE_combobox, 0, HEARD_CAN_OPEN);
  IDS(HEARD_CHILDREN, PEAR);
  add_node(PEAR, HEARD_ROLE_text, 0, 0);
  add_text(HEARD_TEXT, "Pear");
  give(w);
  notices();
  begin(WINDOW, LETTER);
  add_node(PEAR, HEARD_ROLE_text, 0, 0);
  add_text(HEARD_TEXT, "Plum");
  give(w);
  HOLDS(strstr(notices(), "TextChanged insert 1 of 26 \"lum\""));
  IS(said(w, CHOICE, "Text", "GetText", "ii", (given){.number = {0, -1}}), "\"Plum\"");
  begin(WINDOW, LETTER);
  add_node(CHOICE, HEARD_ROLE_combobox, 0, HEARD_CAN_OPEN);
  add_text(HEARD_VALUE_TEXT, "Fig");
  gone(PEAR);
  give(w);
  HOLDS(strstr(notices(), "TextChanged insert 0 of 26 \"Fig\""));
  IS(said(w, CHOICE, "Text", "GetStringAtOffset", "iu", (given){.number = {1, 1}}), "\"Fig\" 0 3");
  IS(said(w, CHOICE, "Text", "GetTextAfterOffset", "iu", (given){.number = {1, 1}}), "\"\" 0 0");
  IS(said(w, CHOICE, "Text", "GetCharacterExtents", "iu", (given){.number = {1, 1}}), "20 40 100 50");
  IS(has_property(w, CHOICE, "Text", "CaretOffset"), "-1");
  IS(said(w, CHOICE, "EditableText", "SetTextContents", "s", (given){.text = {"x"}}), "refused");
  HOLDS(strstr(vui_test_hears(w), "combobox said \"Fig\""));
  // The one with the focus has its new value said while it is shut; an open one says its items.
  vui_test_announced(w);
  const char *const values[] = {"Fig", "Kiwi", "Lime"};
  for (int i = 0; i < 3; i++) {
    begin(WINDOW, CHOICE);
    add_node(CHOICE, HEARD_ROLE_combobox, i == 2 ? 2u << HEARD_EXPANDED : 1u << HEARD_EXPANDED, HEARD_CAN_OPEN);
    add_text(HEARD_VALUE_TEXT, values[i]);
    give(w);
    IS(vui_test_announced(w), i == 1 ? "Kiwi" : "");
  }
  begin(WINDOW, LETTER);
  add_node(CHOICE, HEARD_ROLE_combobox, 1u << HEARD_EXPANDED, HEARD_CAN_OPEN);
  add_text(HEARD_VALUE_TEXT, "Lime");
  give(w);
  begin(WINDOW, LETTER);
  add_node(CHOICE, HEARD_ROLE_combobox, 1u << HEARD_EXPANDED, HEARD_CAN_OPEN);
  add_text(HEARD_VALUE_TEXT, "Fig");
  give(w);
  IS(vui_test_announced(w), "");
  queue();

  // One that can't be written in, and one that is disabled.
  begin(WINDOW, LETTER);
  add_node(LETTER, HEARD_ROLE_textbox, 1u << HEARD_READ_ONLY, HEARD_CAN_SELECT);
  IDS(HEARD_CHILDREN, SECOND);
  give(w);
  HOLDS(!vui_test_ask(w, LETTER, VUI_ASK_SET_TEXT, 0, 0, 0, "x") && vui_test_ask(w, LETTER, VUI_ASK_SELECT, 0, 1, 3, NULL));
  IS(EDIT("SetTextContents", "s", .text = {"x"}), "refused"); // it isn't there to be asked
  begin(WINDOW, LETTER);
  add_node(LETTER, HEARD_ROLE_textbox, 1u << HEARD_DISABLED, WRITES);
  IDS(HEARD_CHILDREN, SECOND);
  give(w);
  HOLDS(!vui_test_ask(w, LETTER, VUI_ASK_SET_TEXT, 0, 0, 0, "x") &&
        !vui_test_ask(w, LETTER, VUI_ASK_SELECT, 0, 1, 2, NULL));
  IS(TEXT("GetText", "ii", .number = {0, -1}), "\"a\U0001F600b\"");
  IS(queue(), "32 0 of 20 1 to 3");
  vui_window_close(w);
  notices();
}

// --- Lists and tables: a long table of which three rows are there, in a group; and tabs.

enum { TABLE = 40, GROUP, HEAD, NAME, AGE, ROW, ANN, ANN_AGE, NEXT, BOB, BOB_AGE, TABS, HERE, THERE,
       INNER, INNER_ROW, INNER_CELL };
static void add_int(uint32_t bit, int32_t v) { put(&v, 4), part(bit); }
static const uint32_t PICKED = 2u << HEARD_SELECTED, FREE = 1u << HEARD_SELECTED;
static void row(int64_t id, uint32_t is, int32_t index, int64_t a, int64_t b) {
  add_node(id, HEARD_ROLE_row, is, 0);
  add_int(HEARD_COUNT, 4); // two of its columns have no node
  if (index >= 0) add_int(HEARD_INDEX, index);
  IDS(HEARD_CHILDREN, a, b);
}
static void one_cell(int64_t id, uint32_t role, uint32_t is, int32_t index, const char *label) {
  add_node(id, role, is, HEARD_CAN_PRESS);
  add_text(HEARD_LABEL, label);
  if (index >= 0) add_int(HEARD_INDEX, index);
}
static void tabs(uint32_t here, uint32_t there) {
  one_cell(HERE, HEARD_ROLE_tab, here, 0, "Here");
  one_cell(THERE, HEARD_ROLE_tab, there, 1, "There");
}
static void table_tree(void) {
  begin(WINDOW, 0);
  add_node(WINDOW, HEARD_ROLE_window, 0, 0);
  IDS(HEARD_CHILDREN, TABLE, TABS);
  add_node(TABLE, HEARD_ROLE_grid, 0, 0);
  add_int(HEARD_COUNT, 1000);
  IDS(HEARD_CHILDREN, GROUP);
  add_node(GROUP, HEARD_ROLE_rowgroup, 0, 0);
  IDS(HEARD_CHILDREN, HEAD, ROW, NEXT);
  row(HEAD, 0, 0, NAME, AGE);
  one_cell(NAME, HEARD_ROLE_columnheader, 0, -1, "Name");
  one_cell(AGE, HEARD_ROLE_columnheader, 0, 2, "Age");
  row(ROW, PICKED, 411, ANN, ANN_AGE);
  one_cell(ANN, HEARD_ROLE_rowheader, 0, -1, "Ann");
  one_cell(ANN_AGE, HEARD_ROLE_gridcell, 0, 2, "40");
  row(NEXT, FREE, -1, BOB, BOB_AGE); // says no number: the next one
  one_cell(BOB, HEARD_ROLE_rowheader, 0, -1, "Bob");
  one_cell(BOB_AGE, HEARD_ROLE_gridcell, PICKED, 2, "50");
  add_node(TABS, HEARD_ROLE_tablist, 0, 0);
  IDS(HEARD_CHILDREN, HERE, THERE);
  tabs(PICKED, FREE);
}
#define TABLE_SAYS(what, types, ...) said(w, TABLE, "Table", what, types, (given){.number = {__VA_ARGS__}})
// The keys that do the same as an item: for the first action, as Orca reads them, and as they are in the attributes.
static void keys(void) {
  vui_window *w = vui_window_open("Keys", 30, 40, 400, 300, 1, 0);
  vui_test_reader(w, 1);
  static const char *const all[][2] = {
      {"Control+C", ";;Ctrl+C"}, {"Alt+Shift+ArrowLeft", ";;Alt+Shift+Left"},
      {"Control+Meta+PageUp", ";;Ctrl+Super+Page_Up"},
      {"Control+C Control+Insert", ";;Ctrl+C Ctrl+Insert"}, {"Control+Shift+; F5", ";;<Control><Shift>semicolon"},
      {"Control+Plus", ";;Ctrl+Plus"}, {NULL, ""}};
  for (int i = 0; i < 7; i++) {
    begin(WINDOW, 0);
    add_node(WINDOW, HEARD_ROLE_window, 0, 0);
    IDS(HEARD_CHILDREN, PEAR);
    add_node(PEAR, HEARD_ROLE_menuitem, 0, HEARD_CAN_PRESS | HEARD_CAN_MENU);
    add_text(HEARD_LABEL, "Copy");
    if (all[i][0]) add_text(HEARD_KEYS, all[i][0]);
    give(w);
    char want[64];
    snprintf(want, sizeof want, "\"%s\"", all[i][1]);
    IS(said(w, PEAR, "Action", "GetKeyBinding", "i", (given){.number = {0}}), want);
    IS(said(w, PEAR, "Action", "GetKeyBinding", "i", (given){.number = {1}}), "\"\"");
  }
  // One that is disabled says its keys too, by an action that refuses. One without keys has none.
  begin(WINDOW, 0);
  add_node(PEAR, HEARD_ROLE_menuitem, 1u << HEARD_DISABLED, 0);
  add_text(HEARD_LABEL, "Copy");
  add_text(HEARD_KEYS, "Control+C");
  give(w);
  queue();
  IS(said(w, PEAR, "Action", "GetKeyBinding", "i", (given){.number = {0}}), "\";;Ctrl+C\"");
  IS(said(w, PEAR, "Action", "DoAction", "i", (given){.number = {0}}), "0");
  IS(queue(), "");
  HOLDS(strstr(vui_test_hears(w), "menuitem \"Copy\" keys \"Control+C\" disabled"));
  begin(WINDOW, 0);
  add_node(PEAR, HEARD_ROLE_menuitem, 1u << HEARD_DISABLED, 0);
  add_text(HEARD_LABEL, "Copy");
  give(w);
  IS(said(w, PEAR, "Action", "GetKeyBinding", "i", (given){.number = {0}}), "refused");
  vui_window_close(w);
  notices();
}
static void tables(void) {
  vui_window *w = vui_window_open("Tables", 30, 40, 400, 300, 1, 0);
  vui_test_reader(w, 1);
  table_tree();
  give(w);
  // Counted by all there are, of which most have no node.
  IS(has_property(w, TABLE, "Table", "NRows"), "1000");
  IS(has_property(w, TABLE, "Table", "NColumns"), "4");
  IS(has_property(w, TABLE, "Table", "NSelectedRows"), "1");
  IS(has_property(w, TABLE, "Table", "NSelectedColumns"), "0");
  IS(has_property(w, TABLE, "Table", "Caption"), "node null");
  IS(has_property(w, TABS, "Table", "NRows"), "refused");
  IS(TABLE_SAYS("GetAccessibleAt", "ii", 411, 2), "node 47");
  IS(TABLE_SAYS("GetAccessibleAt", "ii", 412, 0), "node 49");
  IS(TABLE_SAYS("GetAccessibleAt", "ii", 411, 1), "node null");
  IS(TABLE_SAYS("GetAccessibleAt", "ii", 500, 0), "node null");
  IS(TABLE_SAYS("GetIndexAt", "ii", 411, 2), "1646");
  IS(TABLE_SAYS("GetIndexAt", "ii", 411, 4), "-1");
  IS(TABLE_SAYS("GetRowAtIndex", "i", 1646), "411");
  IS(TABLE_SAYS("GetColumnAtIndex", "i", 1646), "2");
  IS(TABLE_SAYS("GetRowAtIndex", "i", 4000), "-1");
  IS(TABLE_SAYS("GetRowColumnExtentsAtIndex", "i", 1646), "1 411 2 1 1 1");
  IS(TABLE_SAYS("GetRowExtentAt", "ii", 999, 3), "1");
  IS(TABLE_SAYS("GetRowHeader", "i", 412), "node 49");
  IS(TABLE_SAYS("GetColumnHeader", "i", 2), "node 44");
  IS(TABLE_SAYS("GetColumnHeader", "i", 1), "node null");
  IS(TABLE_SAYS("GetRowDescription", "i", 411), "\"Ann\"");
  IS(TABLE_SAYS("GetColumnDescription", "i", 2), "\"Age\"");
  IS(TABLE_SAYS("GetColumnDescription", "i", 1), "\"\"");
  IS(TABLE_SAYS("GetSelectedRows", ""), "[ 411 ]");
  IS(TABLE_SAYS("GetSelectedColumns", ""), "[ ]");
  IS(TABLE_SAYS("IsRowSelected", "i", 411), "1");
  IS(TABLE_SAYS("IsRowSelected", "i", 412), "0");
  IS(TABLE_SAYS("IsSelected", "ii", 411, 2), "1"); // with its row
  IS(TABLE_SAYS("IsSelected", "ii", 412, 2), "1");
  IS(TABLE_SAYS("IsSelected", "ii", 412, 0), "0");
  IS(TABLE_SAYS("AddRowSelection", "i", 412), "0");
  IS(TABLE_SAYS("GetRowHeader", ""), "refused");
  // A cell by itself.
  IS(has_property(w, BOB_AGE, "TableCell", "Position"), "412 2");
  IS(has_property(w, BOB_AGE, "TableCell", "RowSpan"), "1");
  IS(has_property(w, BOB_AGE, "TableCell", "Table"), "node 40");
  IS(has_property(w, ROW, "TableCell", "Position"), "refused");
  IS(said(w, BOB_AGE, "TableCell", "GetRowColumnSpan", "", (given){0}), "412 2 1 1");
  IS(said(w, BOB_AGE, "TableCell", "GetColumnHeaderCells", "", (given){0}), "[ 44 ]");
  IS(said(w, BOB_AGE, "TableCell", "GetRowHeaderCells", "", (given){0}), "[ 49 ]");
  IS(said(w, AGE, "TableCell", "GetColumnHeaderCells", "", (given){0}), "[ ]"); // not itself

  // What is selected: in the grid a row and a cell of another, of the tabs one. A tab can be chosen.
  IS(has_property(w, TABLE, "Selection", "NSelectedChildren"), "2");
  IS(said(w, TABLE, "Selection", "GetSelectedChild", "i", (given){.number = {1}}), "node 50");
  IS(has_property(w, TABS, "Selection", "NSelectedChildren"), "1");
  IS(said(w, TABS, "Selection", "GetSelectedChild", "i", (given){.number = {0}}), "node 52");
  IS(said(w, TABS, "Selection", "GetSelectedChild", "i", (given){.number = {1}}), "node null");
  IS(said(w, TABS, "Selection", "IsChildSelected", "i", (given){.number = {0}}), "1");
  IS(said(w, TABS, "Selection", "IsChildSelected", "i", (given){.number = {1}}), "0");
  queue();
  IS(said(w, TABS, "Selection", "SelectChild", "i", (given){.number = {1}}), "1");
  IS(queue(), "1 0 of 53 0");
  IS(said(w, TABS, "Selection", "SelectChild", "i", (given){.number = {0}}), "1"); // it is
  IS(said(w, TABS, "Selection", "SelectChild", "i", (given){.number = {2}}), "0");
  IS(said(w, TABS, "Selection", "DeselectChild", "i", (given){.number = {0}}), "0");
  IS(said(w, TABS, "Selection", "SelectAll", "", (given){0}), "0");
  IS(said(w, TABLE, "Selection", "SelectChild", "i", (given){.number = {0}}), "0"); // a group of rows
  IS(said(w, GROUP, "Selection", "SelectAll", "", (given){0}), "refused");
  IS(queue(), "");
  // Another one is: each says so, and then what they are in, once.
  notices();
  begin(WINDOW, 0);
  tabs(FREE, PICKED);
  give(w);
  IS(notices(), "StateChanged selected 0 of 52; StateChanged selected 1 of 53; SelectionChanged 0 of 51");
  // A row that comes with the scrolling is no other selection. A table in a cell has its own.
  begin(WINDOW, 0);
  add_node(BOB_AGE, HEARD_ROLE_gridcell, 0, 0);
  IDS(HEARD_CHILDREN, INNER);
  add_node(INNER, HEARD_ROLE_table, 0, 0);
  IDS(HEARD_CHILDREN, INNER_ROW);
  add_node(INNER_ROW, HEARD_ROLE_row, PICKED, 0);
  IDS(HEARD_CHILDREN, INNER_CELL);
  one_cell(INNER_CELL, HEARD_ROLE_cell, 0, -1, "In it");
  give(w);
  const char *told = notices();
  HOLDS(strstr(told, "SelectionChanged 0 of 40") && !strstr(told, "SelectionChanged 0 of 54"));
  IS(has_property(w, INNER_CELL, "TableCell", "Position"), "0 0");
  IS(has_property(w, INNER_CELL, "TableCell", "Table"), "node 54");
  IS(has_property(w, INNER, "Table", "NRows"), "1");
  IS(has_property(w, TABLE, "Selection", "NSelectedChildren"), "1");
  // A tree's items in one row: each is under the nearest before it that is a level up. Where one of those isn't there,
  // nothing is said, as a reader counts them.
  begin(WINDOW, 0);
  add_node(INNER_CELL, HEARD_ROLE_tree, 0, 0);
  const int32_t levels[] = {1, 2, 3, 2, 1, 3, 4};
  IDS(HEARD_CHILDREN, 61, 62, 63, 64, 65, 66, 67);
  for (int i = 0; i < 7; i++) {
    add_node(61 + i, HEARD_ROLE_treeitem, 0, 0);
    add_text(HEARD_LABEL, "Item");
    add_int(HEARD_LEVEL, levels[i]);
  }
  give(w);
  const char *const all_under[] = {"56", "61", "62", "61", "56", "", ""};
  for (int i = 0; i < 7; i++) IS(under(w, 61 + i), all_under[i]);
  // Or each in the one it is under.
  begin(WINDOW, 0);
  add_node(66, HEARD_ROLE_treeitem, 0, 0);
  add_int(HEARD_LEVEL, 1);
  IDS(HEARD_CHILDREN, 68);
  add_node(68, HEARD_ROLE_treeitem, 0, 0);
  add_int(HEARD_LEVEL, 2);
  give(w);
  IS(under(w, 68), "66");
  // A table that is in itself comes to an end.
  begin(WINDOW, 0);
  add_node(GROUP, HEARD_ROLE_rowgroup, 0, 0);
  IDS(HEARD_CHILDREN, GROUP);
  give(w);
  IS(has_property(w, TABLE, "Table", "NRows"), "1000");
  IS(has_property(w, TABLE, "Selection", "NSelectedChildren"), "0");
  vui_window_close(w);
  notices();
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
                "ChildrenChanged add 0 of 30064771081 node 7; AddAccessible 7; StateChanged selected 0 of 5; "
                "SelectionChanged 0 of 30064771081");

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
  HOLDS(vui_test_ask(w, FRUIT, VUI_ASK_SCROLL, VUI_EDIT_PAGE_DOWN, 0, 0, NULL));
  HOLDS(vui_test_ask(w, PEAR, VUI_ASK_SHOW, 0, 0, 0, NULL));
  HOLDS(!vui_test_ask(w, FRUIT, VUI_ASK_SCROLL, VUI_EDIT_RIGHT, 0, 0, NULL)); // there is nothing more that way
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
  for (int i = 0; i < 5; i++) gone(all[i] ? all[i] : FRUIT);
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

  changes_of_a_text();
  fields();
  tables();
  keys();
  return wrong;
}
