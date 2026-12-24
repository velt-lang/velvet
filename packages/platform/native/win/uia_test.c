// Tests: a reader that asks as Narrator does, through UI Automation's own client, on a thread of its own. The first thread
// waits for it, and answers what it is asked meanwhile, without a turn. A ghost has no HWND to be asked through: it gets one
// that is never shown.
#include "uia.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const GUID client_class = {0xe22ad333, 0xb25f, 0x460c, {0x83, 0xd0, 0x05, 0x81, 0x10, 0x73, 0x95, 0xc9}},
                  client_face = {0x25f700c8, 0xd816, 0x4057, {0xa9, 0xdc, 0x3c, 0xbd, 0xee, 0x77, 0xe2, 0x56}},
                  element3 = {0x8471df34, 0xaee0, 0x4a01, {0xa7, 0xde, 0x7d, 0xb9, 0xaf, 0x12, 0xc2, 0x96}},
                  of_invoke = {0xfb377fbe, 0x8ea6, 0x46d5, {0x9c, 0x73, 0x64, 0x99, 0x64, 0x2d, 0x30, 0x59}},
                  of_toggle = {0x94cf8058, 0x9b8d, 0x4ab9, {0x8b, 0xfd, 0x4c, 0xd0, 0xa3, 0x3c, 0x8c, 0x70}},
                  of_expand = {0x619be086, 0x1f4e, 0x4ee4, {0xba, 0xfa, 0x21, 0x01, 0x28, 0x73, 0x87, 0x30}},
                  of_item = {0xa8efa66a, 0x0fda, 0x421a, {0x91, 0x94, 0x38, 0x02, 0x1f, 0x35, 0x78, 0xea}},
                  of_range = {0x59213f4f, 0x7346, 0x49e5, {0xb1, 0x20, 0x80, 0x55, 0x59, 0x87, 0xa1, 0x48}},
                  of_value = {0xa94cd8b1, 0x0844, 0x4cd6, {0x9d, 0x2d, 0x64, 0x05, 0x37, 0xab, 0x39, 0xe9}},
                  of_show = {0xb488300f, 0xd015, 0x4f19, {0x9c, 0x29, 0xbb, 0x59, 0x5e, 0x36, 0x45, 0xef}},
                  of_scroll = {0x88f4d42a, 0xe881, 0x459d, {0xa7, 0x7c, 0x73, 0xbb, 0xbb, 0x7e, 0x02, 0xdc}},
                  of_dialog = {0x0faef453, 0x9208, 0x43ef, {0xbb, 0xb2, 0x3b, 0x48, 0x51, 0x77, 0x86, 0x4f}};

// --- The reader's thread, which does one thing after another.

typedef struct {
  void (*run)(void);
  HWND hwnd;
  POINT corner;
  double scale;
  int boxes;
  heard_words out;
  int64_t id;
  int32_t what, which;
  double x;
  const char *text;
  int done;
} job;
static job now;
static HANDLE begins, ends, came;
static IUIAutomation5 *client;
static IUIAutomationTreeWalker *walker;

static DWORD WINAPI reader(void *context) {
  (void)context;
  CoInitializeEx(NULL, COINIT_MULTITHREADED);
  if (SUCCEEDED(CoCreateInstance(&client_class, NULL, CLSCTX_INPROC_SERVER, &client_face, (void **)&client))) {
    IUIAutomation5_get_RawViewWalker(client, &walker);
    IUIAutomation5_put_AutoSetFocus(client, FALSE); // else it asks for the focus before most of what it asks for
  }
  for (;;) {
    SetEvent(ends);
    WaitForSingleObject(begins, INFINITE);
    if (now.run) now.run();
  }
}
// COM's calls and what other threads send to our windows are answered; what was posted stays for later: no turn comes.
static int wait_for(HANDLE what, double seconds) {
  DWORD which;
  return CoWaitForMultipleHandles(COWAIT_DISPATCH_CALLS, (DWORD)(seconds * 1000), 1, &what, &which) == S_OK;
}
static void do_it(void (*run)(void)) {
  now.run = run;
  SetEvent(begins);
  if (wait_for(ends, 60)) return;
  fprintf(stderr, "velvet: the test's reader got no answer for a minute\n");
  abort();
}
static int begin_reader(void) {
  static int tried;
  if (!tried) {
    tried = 1;
    begins = CreateEventW(NULL, FALSE, FALSE, NULL);
    ends = CreateEventW(NULL, FALSE, FALSE, NULL);
    came = CreateEventW(NULL, FALSE, FALSE, NULL);
    HANDLE thread = CreateThread(NULL, 0, reader, NULL, 0, NULL);
    if (!thread || !wait_for(ends, 60) || !walker) fprintf(stderr, "velvet: no UI Automation for a test's reader\n");
    if (thread) CloseHandle(thread);
  }
  return walker != NULL;
}
static int has_reader(void) { return uia_only_tests() && begin_reader(); }

// --- What is announced comes on threads of UI Automation's: in any order, and at times twice though it was sent once. So
// each has a number. The adapter's own second one would have another.

static SRWLOCK lock = SRWLOCK_INIT;
enum { MOST = 256 };
static char *spoken[MOST]; // by their numbers
static long told_of;       // up to this one all were asked for

static HRESULT STDMETHODCALLTYPE ear_ask(IUIAutomationNotificationEventHandler *p, REFIID id, void **out) {
  static const GUID unknown = {0, 0, 0, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}},
                    ear = {0xc7cb2637, 0xe6c2, 0x4d0c, {0x85, 0xde, 0x49, 0x48, 0xc0, 0x21, 0x75, 0xc7}};
  *out = IsEqualGUID(id, &unknown) || IsEqualGUID(id, &ear) ? p : NULL;
  return *out ? S_OK : E_NOINTERFACE;
}
static ULONG STDMETHODCALLTYPE ear_count(IUIAutomationNotificationEventHandler *p) { return (void)p, 1; }
static HRESULT STDMETHODCALLTYPE ear_hears(IUIAutomationNotificationEventHandler *p, IUIAutomationElement *from,
                                           enum NotificationKind kind, enum NotificationProcessing how, BSTR text, BSTR id) {
  (void)p, (void)from, (void)kind;
  char *words = vui_narrow(text ? text : L"", text ? (int)SysStringLen(text) : 0);
  heard_words line = {0};
  if (how == NotificationProcessing_ImportantAll) heard_write(&line, "! ");
  heard_write(&line, words);
  free(words);
  long which = id ? wcstol(id, NULL, 10) : 0;
  AcquireSRWLockExclusive(&lock);
  if (which > 0 && which < MOST && !spoken[which]) spoken[which] = line.text;
  else free(line.text);
  ReleaseSRWLockExclusive(&lock);
  SetEvent(came);
  return S_OK;
}
static IUIAutomationNotificationEventHandlerVtbl ear_does = {ear_ask, ear_count, ear_count, ear_hears};
static IUIAutomationNotificationEventHandler ear = {&ear_does};

// --- The nodes it has come to: it holds on to them, as a reader does, also when they are gone.

typedef struct {
  int64_t id;
  IUIAutomationElement *is;
} known;
static known *all;
static size_t many, room;
static IUIAutomationElement *held(int64_t id) {
  for (size_t i = 0; i < many; i++) if (all[i].id == id) return all[i].is;
  return NULL;
}
static void hold(IUIAutomationElement *e) {
  SAFEARRAY *ids = NULL;
  int32_t *id;
  int64_t is = 0;
  if (FAILED(IUIAutomationElement_GetRuntimeId(e, &ids)) || !ids) return;
  LONG last = 0;
  SafeArrayGetUBound(ids, 1, &last);
  if (last >= 1 && SUCCEEDED(SafeArrayAccessData(ids, (void **)&id))) {
    is = (int64_t)((uint64_t)(uint32_t)id[last] << 32 | (uint32_t)id[last - 1]);
    SafeArrayUnaccessData(ids);
  }
  SafeArrayDestroy(ids);
  if (held(is)) return;
  if (many == room) {
    room = room ? room * 2 : 64;
    all = realloc(all, room * sizeof *all);
    if (!all) abort();
  }
  IUIAutomationElement_AddRef(e);
  all[many++] = (known){is, e};
}
static void let_go_of_all(void) {
  for (size_t i = 0; i < many; i++) IUIAutomationElement_Release(all[i].is);
  many = 0;
}

static IUIAutomationElement *window_element(void) {
  IUIAutomationElement *e = NULL;
  return now.hwnd && SUCCEEDED(IUIAutomation5_ElementFromHandle(client, now.hwnd, &e)) ? e : NULL;
}
static void begin_to_listen(void) {
  let_go_of_all();
  IUIAutomationElement *top = window_element();
  now.done = top && SUCCEEDED(IUIAutomation5_AddNotificationEventHandler(client, top, TreeScope_Subtree, NULL, &ear));
  if (top) IUIAutomationElement_Release(top);
}
static void stop_listening(void) {
  let_go_of_all();
  IUIAutomation5_RemoveAllEventHandlers(client);
}

// --- A node in the words of packages/a11y

// 0: it hasn't got that.
static int get(IUIAutomationElement *e, PROPERTYID id, VARIANT *v) {
  VariantInit(v);
  if (FAILED(IUIAutomationElement_GetCurrentPropertyValueEx(e, id, TRUE, v))) return 0;
  if (v->vt != VT_UNKNOWN && v->vt != VT_EMPTY) return 1;
  VariantClear(v);
  return 0;
}
static int is(IUIAutomationElement *e, PROPERTYID id) {
  VARIANT v;
  return get(e, id, &v) && v.vt == VT_BOOL && v.boolVal != VARIANT_FALSE;
}
static int number(IUIAutomationElement *e, PROPERTYID id, int without) {
  VARIANT v;
  return get(e, id, &v) && v.vt == VT_I4 ? v.lVal : without;
}
static int real(IUIAutomationElement *e, PROPERTYID id, double *to) {
  VARIANT v;
  if (!get(e, id, &v) || v.vt != VT_R8) return 0;
  *to = v.dblVal;
  return 1;
}
// From malloc; NULL: none, or an empty one.
static char *words(IUIAutomationElement *e, PROPERTYID id) {
  VARIANT v;
  char *text = NULL;
  if (!get(e, id, &v)) return NULL;
  if (v.vt == VT_BSTR && SysStringLen(v.bstrVal)) text = vui_narrow(v.bstrVal, (int)SysStringLen(v.bstrVal));
  VariantClear(&v);
  return text;
}
// The one that the focus is said to be on in it.
static char *active_in(IUIAutomationElement *e) {
  IUIAutomationElementArray *in = NULL;
  IUIAutomationElement *one = NULL;
  char *name = NULL;
  IUIAutomationElement_get_CurrentControllerFor(e, &in);
  if (in && SUCCEEDED(IUIAutomationElementArray_GetElement(in, 0, &one)) && one) name = words(one, UIA_NamePropertyId);
  if (one) IUIAutomationElement_Release(one);
  if (in) IUIAutomationElementArray_Release(in);
  return name;
}
static void learn(heard_said *s, char *attributes) {
  for (char *at = strtok(attributes, ";"); at; at = strtok(NULL, ";")) {
    char *value = strchr(at, '=');
    if (!value) continue;
    *value++ = 0;
    if (!strcmp(at, "haspopup")) s->popup = value;
    if (!strcmp(at, "sort")) s->sorted = value;
    if (!strcmp(at, "busy")) s->busy = 1;
    if (!strcmp(at, "modal")) s->modal = 1;
    if (!strcmp(at, "multiline")) s->multiline = 1;
    if (!strcmp(at, "multiselectable")) s->multiple = 1;
    if (!strcmp(at, "readonly")) s->read_only = 1;
    if (!strcmp(at, "valuemin")) s->has_min = 1;
    if (!strcmp(at, "valuemax")) s->has_max = 1;
    if (!strcmp(at, "rowcount") || !strcmp(at, "colcount") || !strcmp(at, "setsize")) s->has_count = 1, s->count = atoi(value);
  }
}
// Writes its line, and gives how many are in it, as it says; -1: it doesn't.
static int look(IUIAutomationElement *e, int depth, const char *role, int around) {
  static const char *const turned[] = {NULL, "horizontal", "vertical"}, *const live[] = {NULL, "polite", "assertive"};
  heard_said s = {.role = role};
  char *name = words(e, UIA_NamePropertyId), *value = words(e, UIA_ValueValuePropertyId);
  char *help = words(e, UIA_HelpTextPropertyId), *more = words(e, UIA_FullDescriptionPropertyId);
  char *attributes = words(e, UIA_AriaPropertiesPropertyId), *active = active_in(e);
  char *written = words(e, UIA_AcceleratorKeyPropertyId), *keys = uia_keys_back(written);
  int chosen = -1, open = number(e, UIA_ExpandCollapseExpandCollapseStatePropertyId, -1);
  int radio = !strcmp(role, "radio") || !strcmp(role, "menuitemradio");
  VARIANT v;
  if (attributes) learn(&s, attributes);
  s.name = name;
  s.placeholder = help;
  s.description = more;
  s.active = active;
  s.keys = keys;
  if (!strcmp(role, "textbox") || !strcmp(role, "searchbox")) s.text = value;
  else s.said = value;
  switch (number(e, UIA_ToggleToggleStatePropertyId, -1)) {
    case ToggleState_Off: s.checked = 1; break;
    case ToggleState_On: s.checked = 2; break;
    case ToggleState_Indeterminate: s.checked = 3; break;
  }
  int both = radio && s.checked;
  if (get(e, UIA_SelectionItemIsSelectedPropertyId, &v)) chosen = v.boolVal != VARIANT_FALSE;
  *(radio ? &s.checked : &s.selected) = chosen + 1;
  s.expanded = open == ExpandCollapseState_Expanded ? 2 : open == ExpandCollapseState_Collapsed ? 1 : 0;
  s.has_value = real(e, UIA_RangeValueValuePropertyId, &s.value);
  real(e, UIA_RangeValueMinimumPropertyId, &s.min);
  real(e, UIA_RangeValueMaximumPropertyId, &s.max);
  s.has_step = real(e, UIA_RangeValueSmallChangePropertyId, &s.step) && s.step != 0;
  s.level = number(e, UIA_LevelPropertyId, 0);
  s.has_level = s.level != 0;
  s.index = number(e, UIA_PositionInSetPropertyId, 0) - 1;
  s.has_index = s.index >= 0;
  s.turned = turned[number(e, UIA_OrientationPropertyId, 0)];
  s.live = live[number(e, UIA_LiveSettingPropertyId, 0)];
  s.disabled = !is(e, UIA_IsEnabledPropertyId);
  s.invalid = !is(e, UIA_IsDataValidForFormPropertyId);
  s.required = is(e, UIA_IsRequiredForFormPropertyId);
  s.secret = is(e, UIA_IsPasswordPropertyId);
  s.focused = is(e, UIA_HasKeyboardFocusPropertyId);
  heard_line(&now.out, depth, &s);
  // What is said twice has to be the same.
  int size = number(e, UIA_SizeOfSetPropertyId, -1), heading = number(e, UIA_HeadingLevelPropertyId, 0);
  int multiple = is(e, UIA_SelectionCanSelectMultiplePropertyId), modal = is(e, UIA_WindowIsModalPropertyId);
  if (s.has_index && size != around) heard_write(&now.out, " BUT ANOTHER SIZE OF THE SET");
  if (!strcmp(role, "heading") && heading != NO_HEADING + s.level) heard_write(&now.out, " BUT ANOTHER LEVEL");
  if (multiple != s.multiple) heard_write(&now.out, " BUT ANOTHER SELECTION");
  if (both) heard_write(&now.out, " BUT ALSO A SWITCH");
  if (modal != s.modal) heard_write(&now.out, " BUT NOT AS MODAL");
  if (!number(e, UIA_ControlTypePropertyId, 0)) heard_write(&now.out, " BUT NO TYPE");
  free(name), free(value), free(help), free(more), free(attributes), free(active), free(written), free(keys);
  return s.has_count ? s.count : -1;
}
static void walk(IUIAutomationElement *e, int depth, int around) {
  char *role = words(e, UIA_AriaRolePropertyId);
  IUIAutomationElement *child = NULL, *next = NULL;
  int count = -1;
  if (!role) return; // Windows' own title bar, or a window that is still empty
  hold(e);
  if (now.boxes) {
    RECT r = {0};
    char *name = words(e, UIA_NamePropertyId);
    IUIAutomationElement_get_CurrentBoundingRectangle(e, &r);
    double box[4] = {(r.left - now.corner.x) / now.scale, (r.top - now.corner.y) / now.scale,
                     (r.right - r.left) / now.scale, (r.bottom - r.top) / now.scale};
    heard_box_line(&now.out, depth, role, name ? name : "", box);
    free(name);
  } else {
    count = look(e, depth, role, around);
  }
  free(role);
  IUIAutomationTreeWalker_GetFirstChildElement(walker, e, &child);
  for (; child; child = next) {
    next = NULL;
    walk(child, depth + 1, count);
    IUIAutomationTreeWalker_GetNextSiblingElement(walker, child, &next);
    IUIAutomationElement_Release(child);
  }
}
static void walk_all(void) {
  IUIAutomationElement *top = window_element();
  if (!top) return;
  walk(top, 0, -1);
  IUIAutomationElement_Release(top);
}

// --- What it asks for

static HRESULT step(IUIAutomationRangeValuePattern *of) {
  double is = 0, by = 0;
  IUIAutomationRangeValuePattern_get_CurrentValue(of, &is);
  IUIAutomationRangeValuePattern_get_CurrentSmallChange(of, &by);
  return IUIAutomationRangeValuePattern_SetValue(of, is + now.which * by);
}
static HRESULT scroll(IUIAutomationScrollPattern *of) {
  enum ScrollAmount none = ScrollAmount_NoAmount, less = ScrollAmount_LargeDecrement, more = ScrollAmount_LargeIncrement;
  int across = now.which == VUI_EDIT_LEFT || now.which == VUI_EDIT_RIGHT;
  enum ScrollAmount by = now.which == VUI_EDIT_LEFT || now.which == VUI_EDIT_PAGE_UP ? less : more;
  return IUIAutomationScrollPattern_Scroll(of, across ? by : none, across ? none : by);
}
static HRESULT set_text(IUIAutomationValuePattern *of) {
  BSTR text = uia_text(now.text);
  HRESULT done = IUIAutomationValuePattern_SetValue(of, text);
  SysFreeString(text);
  return done;
}
static HRESULT ask_with(IUIAutomationElement *e, PATTERNID id, const GUID *face) {
  void *of = NULL;
  IUIAutomationElement_GetCurrentPatternAs(e, id, face, &of);
  if (!of) return E_NOINTERFACE;
  HRESULT done = E_NOTIMPL;
  switch (id) {
    case UIA_InvokePatternId: done = IUIAutomationInvokePattern_Invoke((IUIAutomationInvokePattern *)of); break;
    case UIA_TogglePatternId: done = IUIAutomationTogglePattern_Toggle((IUIAutomationTogglePattern *)of); break;
    case UIA_SelectionItemPatternId:
      done = IUIAutomationSelectionItemPattern_Select((IUIAutomationSelectionItemPattern *)of);
      break;
    case UIA_ExpandCollapsePatternId:
      done = now.what == VUI_ASK_OPEN ? IUIAutomationExpandCollapsePattern_Expand((IUIAutomationExpandCollapsePattern *)of)
                                      : IUIAutomationExpandCollapsePattern_Collapse((IUIAutomationExpandCollapsePattern *)of);
      break;
    case UIA_RangeValuePatternId:
      done = now.what == VUI_ASK_STEP ? step(of) : IUIAutomationRangeValuePattern_SetValue((IUIAutomationRangeValuePattern *)of, now.x);
      break;
    case UIA_ValuePatternId: done = set_text(of); break;
    case UIA_ScrollItemPatternId: done = IUIAutomationScrollItemPattern_ScrollIntoView((IUIAutomationScrollItemPattern *)of); break;
    case UIA_ScrollPatternId: done = scroll(of); break;
    case UIA_WindowPatternId: done = IUIAutomationWindowPattern_Close((IUIAutomationWindowPattern *)of); break;
  }
  IUnknown_Release((IUnknown *)of);
  return done;
}
static HRESULT menu(IUIAutomationElement *e) {
  IUIAutomationElement3 *more = NULL;
  if (FAILED(IUIAutomationElement_QueryInterface(e, &element3, (void **)&more))) return E_NOINTERFACE;
  HRESULT done = IUIAutomationElement3_ShowContextMenu(more);
  IUIAutomationElement3_Release(more);
  return done;
}
static HRESULT ask(IUIAutomationElement *e) {
  switch (now.what) {
    case VUI_ASK_PRESS: {
      HRESULT done = ask_with(e, UIA_InvokePatternId, &of_invoke);
      if (done == E_NOINTERFACE) done = ask_with(e, UIA_TogglePatternId, &of_toggle);
      return done == E_NOINTERFACE ? ask_with(e, UIA_SelectionItemPatternId, &of_item) : done;
    }
    case VUI_ASK_FOCUS: return IUIAutomationElement_SetFocus(e);
    case VUI_ASK_STEP:
    case VUI_ASK_SET_NUMBER: return ask_with(e, UIA_RangeValuePatternId, &of_range);
    case VUI_ASK_SET_TEXT: return ask_with(e, UIA_ValuePatternId, &of_value);
    case VUI_ASK_OPEN:
    case VUI_ASK_CLOSE: return ask_with(e, UIA_ExpandCollapsePatternId, &of_expand);
    case VUI_ASK_SHOW: return ask_with(e, UIA_ScrollItemPatternId, &of_show);
    case VUI_ASK_DISMISS: return ask_with(e, UIA_WindowPatternId, &of_dialog);
    case VUI_ASK_MENU: return menu(e);
    case VUI_ASK_SCROLL: return ask_with(e, UIA_ScrollPatternId, &of_scroll);
    default: return E_NOTIMPL; // SELECT and REPLACE come with the text; for NAMED there is no word
  }
}
static void ask_one(void) {
  if (!held(now.id)) walk_all();
  IUIAutomationElement *e = held(now.id);
  now.done = e && SUCCEEDED(ask(e));
}

// --- vui.h's

static LRESULT CALLBACK proc(HWND hwnd, UINT m, WPARAM wp, LPARAM lp) {
  LRESULT result = 0;
  vui_window *w = (vui_window *)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
  if (m == WM_GETOBJECT && w && uia_message(w, hwnd, wp, lp, &result)) return result;
  return DefWindowProcW(hwnd, m, wp, lp);
}
static HWND open_hidden(vui_window *w) {
  HINSTANCE us = GetModuleHandleW(NULL);
  WNDCLASSW c = {.lpfnWndProc = proc, .hInstance = us, .lpszClassName = L"velvet-heard"};
  RegisterClassW(&c); // again: it is there already
  // It never takes the keyboard from whoever sits there.
  HWND hwnd = CreateWindowExW(WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, c.lpszClassName, NULL, WS_POPUP, 40, 30, 200, 100, NULL,
                              NULL, us, NULL);
  if (hwnd) SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)w);
  return hwnd;
}
static void set_up(vui_window *w) {
  free(now.out.text);
  now = (job){.hwnd = uia_window(w), .scale = w->scale};
  if (now.hwnd) ClientToScreen(now.hwnd, &now.corner);
}
void vui_test_reader(vui_window *w, int32_t on) {
  if (!has_reader() || on == (w->heard != NULL)) return;
  if (!on) {
    do_it(stop_listening);
    uia_ignore(w);
    return;
  }
  win_window *o = vui_win_of(w);
  uia_listen(w, o ? o->hwnd : open_hidden(w), !o);
  set_up(w);
  do_it(begin_to_listen);
  if (!now.done) fprintf(stderr, "velvet: the test's reader can't listen\n");
  // Nothing is left over from a window before.
  free(uia_notices());
  told_of = uia_said();
}
static const char *hears(vui_window *w, int boxes) {
  if (!has_reader()) return NULL;
  set_up(w);
  now.boxes = boxes;
  do_it(walk_all);
  return now.out.text ? now.out.text : "";
}
const char *vui_test_hears(vui_window *w) { return hears(w, 0); }
const char *vui_test_hears_boxes(vui_window *w) { return hears(w, 1); }
const char *vui_test_notices(vui_window *w) {
  static char *last;
  (void)w;
  if (!has_reader()) return NULL;
  free(last);
  return last = uia_notices();
}
const char *vui_test_announced(vui_window *w) {
  static heard_words last;
  (void)w;
  if (!has_reader()) return NULL;
  free(last.text);
  last = (heard_words){0};
  // Each that was sent has to come.
  double until = vui_now() + 10;
  while (told_of < uia_said()) {
    long next = told_of + 1;
    AcquireSRWLockShared(&lock);
    const char *line = next < MOST ? spoken[next] : "MORE THAN THE TEST'S READER CAN KEEP";
    ReleaseSRWLockShared(&lock);
    if (!line && vui_now() < until) {
      wait_for(came, 1);
      continue;
    }
    if (last.length) heard_write(&last, "\n");
    heard_write(&last, line ? line : "NEVER CAME");
    told_of = next;
  }
  return last.text ? last.text : "";
}
int32_t vui_test_ask(vui_window *w, int64_t id, int32_t what, int32_t which, double x, double y, const char *text) {
  (void)y;
  if (!has_reader() || !w->heard) return 0;
  set_up(w);
  now.id = id;
  now.what = what;
  now.which = which;
  now.x = x;
  now.text = text ? text : "";
  do_it(ask_one);
  return now.done;
}
