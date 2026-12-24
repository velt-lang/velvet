// platform (internal): native/win/uia.c with a reader of the test's own on a real window that is never shown: the first
// question, where things are in the screen's pixels, what is asked for in other ways than the common test does, and that
// nothing is left of a node or a window that is gone. What a whole tree sounds like is the common test's.
// win.test.velt builds and runs it, with all of native/common and native/win.
#include "../../native/win/uia_test.c"

static int wrong;
#define HOLDS(what) ((what) ? (void)0 : (void)(wrong = 1, printf("line %d: not %s\n", __LINE__, #what)))
static void is_text(int line, const char *got, const char *want) {
  if (!strcmp(got, want)) return;
  wrong = 1;
  printf("line %d: %s\n     not %s\n", line, got, want);
}
#define IS(got, want) is_text(__LINE__, got, want)

// --- An update, node by node, its parts in the order of their bits.
static struct { _Alignas(8) char all[1 << 14]; size_t length, node; } out;
static void put(const void *what, size_t bytes) {
  memcpy(out.all + out.length, what, bytes);
  out.length += bytes;
}
static heard_node *last(void) { return (heard_node *)(void *)(out.all + out.node); }
static heard_update *head(void) { return (heard_update *)(void *)out.all; }
static void begin(int64_t root, int64_t focus) {
  memset(&out, 0, sizeof out);
  put(&(heard_update){.version = HEARD_VERSION, .root = root, .focus = focus}, sizeof(heard_update));
}
static void node(int64_t id, uint32_t role, uint32_t states, int32_t can) {
  out.node = out.length;
  heard_node n = {.size = sizeof n, .role = role, .id = id, .states = states, .can = can};
  n.x = 10, n.y = 20, n.width = 100, n.height = 50;
  put(&n, sizeof n);
  head()->nodes++;
}
static void part(uint32_t bit) {
  while (out.length % 8) out.all[out.length++] = 0;
  last()->parts |= bit;
  last()->size = (uint32_t)(out.length - out.node);
}
static void text(uint32_t bit, const char *what) {
  uint32_t bytes = (uint32_t)strlen(what);
  put(&bytes, 4);
  put(what, bytes + 1);
  part(bit);
}
static void real_part(uint32_t bit, double v) { put(&v, 8), part(bit); }
static void ids(uint32_t bit, int count, const int64_t *them) {
  put((uint32_t[]){(uint32_t)count, 0}, 8);
  put(them, 8 * (size_t)count);
  part(bit);
}
#define IDS(bit, ...) ids(bit, sizeof((int64_t[]){__VA_ARGS__}) / 8, (int64_t[]){__VA_ARGS__})
static void gone(int64_t id) { put(&id, 8), head()->gone++; }

static vui_window *w;
static HWND hwnd;
static void give(void) { vui_window_heard(w, out.all, (int64_t)out.length); }

// What the program is told of readers.
static const char *told(void) {
  static char all[1024];
  all[0] = 0;
  for (vui_event e; (e = vui_next_event()).kind;) {
    size_t n = strlen(all);
    long long id = (long long)((uint64_t)(uint32_t)e.d << 32 | (uint32_t)e.c);
    if (e.kind == VUI_HEARD) snprintf(all + n, sizeof all - n, "heard %d; ", e.a);
    if (e.kind == VUI_ASK) snprintf(all + n, sizeof all - n, "ask %d %d of %lld x %g; ", e.a, e.b, id, e.x);
  }
  return all;
}
static int asks(int64_t id, int32_t what, int32_t which, double x) { return vui_test_ask(w, id, what, which, x, 0, ""); }

// One more thing for the reader's thread: a property that is another node, or several, by their names.
static PROPERTYID wanted;
static char found[256];
static RECT place;
static void look_up(void) {
  VARIANT v;
  found[0] = 0;
  IUIAutomationElement *e = held(now.id), *one = NULL;
  IUIAutomationElementArray *some = NULL;
  VariantInit(&v);
  now.done = e && SUCCEEDED(IUIAutomationElement_GetCurrentPropertyValue(e, wanted, &v));
  if (now.done && v.vt == VT_BOOL) strcpy(found, v.boolVal ? "yes" : "no");
  if (now.done && v.vt == VT_UNKNOWN && v.punkVal) {
    static const GUID element = {0xd22108aa, 0x8ac5, 0x49a5, {0x83, 0x7b, 0x37, 0xbb, 0xb3, 0xd7, 0x59, 0x1e}},
                      array = {0x14314595, 0xb4bc, 0x4055, {0x95, 0xf2, 0x58, 0xf2, 0xe4, 0x2c, 0x98, 0x55}};
    IUnknown_QueryInterface(v.punkVal, &element, (void **)&one);
    IUnknown_QueryInterface(v.punkVal, &array, (void **)&some);
  }
  int count = one != NULL;
  if (some) IUIAutomationElementArray_get_Length(some, &count);
  for (int i = 0; i < count; i++) {
    if (some) IUIAutomationElementArray_GetElement(some, i, &one);
    char *name = one ? words(one, UIA_NamePropertyId) : NULL;
    snprintf(found + strlen(found), sizeof found - strlen(found), "%s, ", name ? name : "nothing");
    free(name);
    if (one) IUIAutomationElement_Release(one);
    one = NULL;
  }
  if (some) IUIAutomationElementArray_Release(some);
  VariantClear(&v);
}
static const char *property(int64_t id, PROPERTYID what) {
  now.id = id;
  wanted = what;
  do_it(look_up);
  return now.done ? found : "refused";
}
static void measure(void) {
  place = (RECT){0};
  IUIAutomationElement *e = held(now.id);
  now.done = e && SUCCEEDED(IUIAutomationElement_get_CurrentBoundingRectangle(e, &place));
}
// Objects that COM lets go of come back while this thread answers.
static int objects_become(long many) {
  HANDLE never = CreateEventW(NULL, TRUE, FALSE, NULL);
  for (double until = vui_now() + 10; uia_objects() != many && vui_now() < until;) wait_for(never, 0.02);
  CloseHandle(never);
  if (uia_objects() == many) return 1;
  printf("  %ld objects\n", uia_objects());
  return 0;
}

enum { TOP = 1, LIST, FIRST, SECOND, COUNTER, BOX, AWAY, GROUP, BIG = 1LL << 40 | 9 };
#define STATE(name, value) ((uint32_t)(value) << HEARD_##name)
static void list(int second) {
  node(LIST, HEARD_ROLE_listbox, 0, HEARD_CAN_SCROLL);
  put((float[]){0, 0, 0, 300}, 16), part(HEARD_SCROLL);
  text(HEARD_LABEL, "Fruits");
  IDS(HEARD_CHILDREN, FIRST, SECOND, GROUP);
  node(FIRST, HEARD_ROLE_option, STATE(SELECTED, second ? 1 : 2), HEARD_CAN_PRESS);
  text(HEARD_LABEL, "Pear");
  node(SECOND, HEARD_ROLE_option, STATE(SELECTED, second ? 2 : 1), HEARD_CAN_PRESS);
  text(HEARD_LABEL, "Plum");
}
static void whole_tree(void) {
  begin(TOP, LIST);
  node(TOP, HEARD_ROLE_window, 0, 0);
  last()->x = last()->y = 0, last()->width = 300, last()->height = 200;
  text(HEARD_LABEL, "Shop");
  IDS(HEARD_CHILDREN, LIST, COUNTER, BOX, BIG);
  list(0);
  node(GROUP, HEARD_ROLE_group, 0, 0);
  last()->x = last()->y = 0;
  IDS(HEARD_CHILDREN, AWAY);
  node(AWAY, HEARD_ROLE_option, STATE(SELECTED, 1), HEARD_CAN_PRESS | HEARD_CAN_SHOW);
  last()->y = 90; // below the list's edge, not the window's
  text(HEARD_LABEL, "Quince");
  node(COUNTER, HEARD_ROLE_spinbutton, 0, HEARD_CAN_STEP);
  last()->x = 160;
  text(HEARD_LABEL, "Copies");
  real_part(HEARD_VALUE, 2);
  node(BOX, HEARD_ROLE_combobox, STATE(EXPANDED, 2), HEARD_CAN_FOCUS | HEARD_CAN_CLOSE);
  last()->x = 150, last()->y = 100;
  text(HEARD_LABEL, "Fruit");
  int64_t active = SECOND;
  put(&active, 8), part(HEARD_ACTIVE);
  node(BIG, HEARD_ROLE_button, 0, HEARD_CAN_PRESS);
  last()->x = 150, last()->y = 150;
  text(HEARD_LABEL, "Buy");
  give();
}

// Waits as the program's loop does. Nothing of COM has begun on this thread when the first question comes.
static int wait_as_a_program(HANDLE what) {
  for (double until = vui_now() + 30; vui_now() < until;) {
    if (MsgWaitForMultipleObjects(1, &what, FALSE, 500, QS_ALLINPUT) == WAIT_OBJECT_0) return 1;
    for (MSG m; PeekMessageW(&m, NULL, 0, 0, PM_REMOVE);) DispatchMessageW(&m);
  }
  return 0;
}
static void the_first_question(void) {
  // Nobody asked: nothing is kept, whatever the program says.
  HOLDS(!w->heard && uia_objects() == 0);
  whole_tree();
  vui_window_announce(w, "Nobody listens", 0);
  HOLDS(!w->heard && uia_objects() == 0 && uia_said() == 0);
  // Another question than UI Automation's.
  SendMessageW(hwnd, WM_GETOBJECT, 0, (LPARAM)(DWORD)OBJID_CLIENT);
  HOLDS(!w->heard);
  IS(told(), "");
  HOLDS(begin_reader());
  set_up(w);
  now.hwnd = hwnd;
  now.run = walk_all;
  SetEvent(begins);
  HOLDS(wait_as_a_program(ends));
  // It hears an empty window, and the program that somebody is there.
  IS(now.out.text ? now.out.text : "", "");
  HOLDS(w->heard != NULL);
  IS(told(), "heard 1; ");
  HOLDS(objects_become(1));
  whole_tree();
  const char *all = vui_test_hears(w);
  HOLDS(strstr(all, "window \"Shop\"\n  listbox \"Fruits\"") == all);
  HOLDS(strstr(all, "\n  button \"Buy\"") != NULL);
}

static void the_places(void) {
  POINT at = {0, 0};
  ClientToScreen(hwnd, &at);
  HOLDS(at.x > 0 && at.y > 0);
  double had = w->scale;
  w->scale = 1.25; // a screen at 125 %
  now.id = COUNTER;
  do_it(measure);
  HOLDS(now.done && place.left == at.x + 200 && place.top == at.y + 25 && place.right == at.x + 325);
  // And the other way: from the screen's pixels to what is there.
  {
    IRawElementProviderFragmentRoot *top = uia_top(w);
    IRawElementProviderFragment *there = NULL;
    IRawElementProviderSimple *simple = NULL;
    static const GUID face = {0xd6dd68d1, 0x86fd, 0x4332, {0x86, 0x66, 0x9a, 0xbe, 0xde, 0xa2, 0xd2, 0x4c}};
    VARIANT name;
    VariantInit(&name);
    IRawElementProviderFragmentRoot_ElementProviderFromPoint(top, at.x + 320, at.y + 60, &there);
    if (there) IRawElementProviderFragment_QueryInterface(there, &face, (void **)&simple);
    if (simple) IRawElementProviderSimple_GetPropertyValue(simple, UIA_NamePropertyId, &name);
    HOLDS(name.vt == VT_BSTR && !wcscmp(name.bstrVal, L"Copies"));
    VariantClear(&name);
    if (simple) IRawElementProviderSimple_Release(simple);
    if (there) IRawElementProviderFragment_Release(there);
    IRawElementProviderFragmentRoot_Release(top);
  }
  w->scale = had;
  // What was scrolled away can't be seen; nothing can while the window isn't there.
  IS(property(FIRST, UIA_IsOffscreenPropertyId), "yes");
  w->visible = 1;
  IS(property(FIRST, UIA_IsOffscreenPropertyId), "no");
  IS(property(AWAY, UIA_IsOffscreenPropertyId), "yes");
  w->visible = 0;
}

static void what_is_selected(void) {
  IS(property(LIST, UIA_SelectionSelectionPropertyId), "Pear, ");
  IS(property(SECOND, UIA_SelectionItemSelectionContainerPropertyId), "Fruits, ");
  IS(property(AWAY, UIA_SelectionItemSelectionContainerPropertyId), "Fruits, "); // through the group it is in
  IS(property(BOX, UIA_ControllerForPropertyId), "Plum, ");
  told();
  HOLDS(asks(SECOND, VUI_ASK_PRESS, 0, 0));
  IS(told(), "ask 1 0 of 4 x 0; ");
  HOLDS(asks(FIRST, VUI_ASK_PRESS, 0, 0)); // it is already
  IS(told(), "");
}

static void what_is_asked(void) {
  told();
  // It can only go up and down: a step that way.
  HOLDS(asks(COUNTER, VUI_ASK_SET_NUMBER, 0, 9) && asks(COUNTER, VUI_ASK_SET_NUMBER, 0, 1));
  IS(told(), "ask 4 1 of 5 x 0; ask 4 -1 of 5 x 0; ");
  HOLDS(asks(COUNTER, VUI_ASK_SET_NUMBER, 0, 2));
  HOLDS(!asks(COUNTER, VUI_ASK_SET_NUMBER, 0, INFINITY));
  IS(told(), "");
  // The ids are of 64 bits.
  HOLDS(asks(BIG, VUI_ASK_PRESS, 0, 0));
  IS(told(), "ask 1 0 of 1099511627785 x 0; ");
  // It scrolls down, not to the side.
  HOLDS(asks(LIST, VUI_ASK_SCROLL, VUI_EDIT_PAGE_DOWN, 0) && !asks(LIST, VUI_ASK_SCROLL, VUI_EDIT_RIGHT, 0));
  IS(told(), "ask 2048 12 of 2 x 0; ");
}

static void what_changes(void) {
  free(uia_notices());
  begin(TOP, LIST);
  list(1);
  give();
  char *lines = uia_notices();
  IS(lines, "selected option \"Plum\"");
  free(lines);
  // The focus goes into the combobox: a reader is told of the item in question there. Without the keyboard: of nothing.
  begin(TOP, BOX);
  give();
  IS(lines = uia_notices(), "");
  free(lines);
  int had = w->focused;
  w->focused = 1;
  vui_os_heard(w, VUI_HEARD_FOCUS);
  IS(lines = uia_notices(), "focus option \"Plum\"");
  free(lines);
  IS(property(SECOND, UIA_HasKeyboardFocusPropertyId), "yes");
  IS(property(BOX, UIA_HasKeyboardFocusPropertyId), "no");
  w->focused = had;
}

static void what_is_gone(void) {
  long before = uia_objects();
  HOLDS(!strcmp(property(COUNTER, UIA_IsEnabledPropertyId), "yes"));
  begin(TOP, BOX);
  node(TOP, HEARD_ROLE_window, 0, 0);
  text(HEARD_LABEL, "Shop");
  IDS(HEARD_CHILDREN, LIST, BOX, BIG);
  gone(COUNTER);
  give();
  // The reader holds on to it, and is told that it isn't there; then nothing of it is left.
  IS(property(COUNTER, UIA_IsEnabledPropertyId), "refused");
  told();
  HOLDS(!asks(COUNTER, VUI_ASK_SET_NUMBER, 0, 9));
  IS(told(), "");
  HOLDS(objects_become(before - 1));
  // The tree's root becomes another: the window's object stays.
  begin(LIST, LIST);
  gone(TOP), gone(BOX), gone(BIG);
  give();
  const char *all = vui_test_hears(w);
  HOLDS(strstr(all, "listbox \"Fruits\"") == all);
}

static void the_end(void) {
  vui_window_close(w);
  HOLDS(!IsWindow(hwnd));
  IS(property(SECOND, UIA_NamePropertyId), "refused");
  HOLDS(objects_become(0)); // though the reader still holds on to them
  do_it(let_go_of_all);
}

int main(void) {
  HOLDS(vui_begin() == 0);
  w = vui_window_open("Shop", 40, 50, 300, 200, 1, 0);
  if (!w) return printf("no window\n"), 1;
  hwnd = vui_window_surface(w);
  HOLDS(IsWindow(hwnd) && !IsWindowVisible(hwnd));
  told();
  the_first_question();
  the_places();
  what_is_selected();
  what_is_asked();
  what_changes();
  what_is_gone();
  the_end();
  HOLDS(!IsWindowVisible(hwnd));
  vui_end();
  return wrong;
}
