// What a screen reader hears of the windows, over UI Automation: Windows asks a window for its object (WM_GETOBJECT), and
// from there for those in it. All answers come from the copy of the tree (native/common/heard.c); what is asked for goes into
// the queue as a VUI_ASK. While nobody has asked for a window it has none of this, and the library isn't loaded.
//
// One object for each node that somebody asked for, with nothing in it but the node's id: `thing`. It has a face for each
// interface, and says by GetPatternProvider which of them fit its node. The calls come on the first thread
// (UseComThreading), while that takes its messages, so perhaps in the middle of a turn; only AddRef and Release may come from
// any. Not here yet: the text of fields (ITextProvider), grids, and rows that don't exist yet.
//
// Once somebody has asked, a window is kept up to date until it closes: `UiaClientsAreListening` stays true when all have gone.
#include "uia.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { SIMPLE, FRAGMENT, TOP, INVOKE, TOGGLE, EXPAND, ITEM, SELECTION, RANGE, VALUE, SHOW, SCROLL, DIALOG, FACES };
typedef struct thing thing;
typedef struct {
  const void *does; // the interface's functions: COM's pointer points here
  thing *of;
} face;
struct thing {
  face faces[FACES];
  LONG users;
  vui_window *w; // NULL: its node is gone, or the window is
  int64_t id;
  int top; // the window's own: it stays when the tree's root becomes another
};
// Something to be told once the tree is as it is now, and nobody can be in the middle of it.
typedef struct {
  int64_t id;
  uint32_t changes;
  char *text; // it is said
  int urgent;
} note;
// A window that somebody listens to: `w->heard`.
typedef struct {
  heard_tree *tree;
  HWND hwnd;
  int ours; // the HWND was made for this
  int closes;
  thing *top;
  note *notes;
  size_t many, room;
  thing **gone;
  size_t many_gone, room_gone;
} heard;

static int only_tests;
static heard_words lines; // for tests: what was told
static long said;
static LONG objects;

// --- The library, which is there from Windows 7 on, and notifications from Windows 10's autumn of 2017.

static struct {
  LRESULT(WINAPI *answer)(HWND, WPARAM, LPARAM, IRawElementProviderSimple *);
  HRESULT(WINAPI *host)(HWND, IRawElementProviderSimple **);
  HRESULT(WINAPI *event)(IRawElementProviderSimple *, EVENTID);
  HRESULT(WINAPI *property)(IRawElementProviderSimple *, PROPERTYID, VARIANT, VARIANT);
  HRESULT(WINAPI *structure)(IRawElementProviderSimple *, enum StructureChangeType, int *, int);
  HRESULT(WINAPI *notice)(IRawElementProviderSimple *, enum NotificationKind, enum NotificationProcessing, BSTR, BSTR);
  HRESULT(WINAPI *disconnect)(IRawElementProviderSimple *);
  BOOL(WINAPI *listening)(void);
} uia;
static int load(void) {
  static int tried, there;
  if (tried) return there;
  tried = 1;
  HMODULE m = LoadLibraryExW(L"uiautomationcore.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
  if (!m) return 0;
#define GET(field, name) (uia.field = (void *)GetProcAddress(m, name))
  GET(notice, "UiaRaiseNotificationEvent");
  GET(disconnect, "UiaDisconnectProvider");
  if (!GET(answer, "UiaReturnRawElementProvider") || !GET(host, "UiaHostProviderFromHwnd") ||
      !GET(event, "UiaRaiseAutomationEvent") || !GET(property, "UiaRaiseAutomationPropertyChangedEvent") ||
      !GET(structure, "UiaRaiseStructureChangedEvent") || !GET(listening, "UiaClientsAreListening")) return 0;
#undef GET
  // The calls find this thread by its apartment. Where somebody made it one of COM's shared ones they would come on any.
  APTTYPE type;
  APTTYPEQUALIFIER more;
  if (FAILED(OleInitialize(NULL))) return 0;
  there = SUCCEEDED(CoGetApartmentType(&type, &more)) && (type == APTTYPE_STA || type == APTTYPE_MAINSTA);
  return there;
}

// --- Objects

static const void *const faces[FACES];
static const GUID ids[FACES] = {
    [SIMPLE] = {0xd6dd68d1, 0x86fd, 0x4332, {0x86, 0x66, 0x9a, 0xbe, 0xde, 0xa2, 0xd2, 0x4c}},
    [FRAGMENT] = {0xf7063da8, 0x8359, 0x439c, {0x92, 0x97, 0xbb, 0xc5, 0x29, 0x9a, 0x7d, 0x87}},
    [TOP] = {0x620ce2a5, 0xab8f, 0x40a9, {0x86, 0xcb, 0xde, 0x3c, 0x75, 0x59, 0x9b, 0x58}},
    [INVOKE] = {0x54fcb24b, 0xe18e, 0x47a2, {0xb4, 0xd3, 0xec, 0xcb, 0xe7, 0x75, 0x99, 0xa2}},
    [TOGGLE] = {0x56d00bd0, 0xc4f4, 0x433c, {0xa8, 0x36, 0x1a, 0x52, 0xa5, 0x7e, 0x08, 0x92}},
    [EXPAND] = {0xd847d3a5, 0xcab0, 0x4a98, {0x8c, 0x32, 0xec, 0xb4, 0x5c, 0x59, 0xad, 0x24}},
    [ITEM] = {0x2acad808, 0xb2d4, 0x452d, {0xa4, 0x07, 0x91, 0xff, 0x1a, 0xd1, 0x67, 0xb2}},
    [SELECTION] = {0xfb8b03af, 0x3bdf, 0x48d4, {0xbd, 0x36, 0x1a, 0x65, 0x79, 0x3b, 0xe1, 0x68}},
    [RANGE] = {0x36dc7aef, 0x33e6, 0x4691, {0xaf, 0xe1, 0x2b, 0xe7, 0x27, 0x4b, 0x3d, 0x33}},
    [VALUE] = {0xc7935180, 0x6fb3, 0x4201, {0xb1, 0x74, 0x7d, 0xf7, 0x3a, 0xdb, 0xf6, 0x4a}},
    [SHOW] = {0x2360c714, 0x4bf1, 0x4b26, {0xba, 0x65, 0x9b, 0x21, 0x31, 0x61, 0x27, 0xeb}},
    [SCROLL] = {0xb38b8077, 0x1fc3, 0x42a5, {0x8c, 0xae, 0xd4, 0x0c, 0x22, 0x15, 0x05, 0x5a}},
    [DIALOG] = {0x987df77b, 0xdb06, 0x4d77, {0x8f, 0x8a, 0x86, 0xa9, 0xc3, 0xbb, 0x90, 0xb9}}};
static const GUID unknown = {0, 0, 0, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}},
                  simple2 = {0xa0a839a9, 0x8da1, 0x4a82, {0x80, 0x6a, 0x8e, 0x0d, 0x44, 0xe7, 0x9f, 0x56}};

#define CALL static HRESULT STDMETHODCALLTYPE
CALL thing_ask(void *p, REFIID id, void **out) {
  thing *t = ((face *)p)->of;
  int which = IsEqualGUID(id, &unknown) || IsEqualGUID(id, &simple2) ? SIMPLE : -1;
  *out = NULL;
  for (int i = 0; i < FACES; i++) if (IsEqualGUID(id, &ids[i])) which = i;
  if (which < 0 || (which == TOP && !t->top)) return E_NOINTERFACE;
  InterlockedIncrement(&t->users);
  *out = &t->faces[which];
  return S_OK;
}
static ULONG STDMETHODCALLTYPE thing_add(void *p) { return (ULONG)InterlockedIncrement(&((face *)p)->of->users); }
static ULONG STDMETHODCALLTYPE thing_release(void *p) {
  thing *t = ((face *)p)->of;
  LONG users = InterlockedDecrement(&t->users);
  if (!users) {
    InterlockedDecrement(&objects);
    free(t);
  }
  return (ULONG)users;
}
static IRawElementProviderSimple *simple_of(thing *t) { return (IRawElementProviderSimple *)&t->faces[SIMPLE]; }
static thing *new_thing(vui_window *w, int64_t id, int top) {
  thing *t = calloc(1, sizeof *t);
  if (!t) abort();
  for (int i = 0; i < FACES; i++) t->faces[i] = (face){faces[i], t};
  t->users = 1;
  t->w = w;
  t->id = id;
  t->top = top;
  InterlockedIncrement(&objects);
  return t;
}
long uia_objects(void) { return objects; }
// That of a node, made if it isn't there; it is the tree's. NULL: there is no such node.
static thing *thing_at(vui_window *w, int64_t id) {
  heard *h = w->heard;
  if (id && id == heard_root(h->tree)) return h->top;
  void **keeps = heard_skin(h->tree, id);
  if (!keeps) return NULL;
  // While the window closes Windows may ask for one that was let go of already.
  if (!*keeps && !h->closes) *keeps = new_thing(w, id, 0);
  return *keeps;
}
// One reference more for whom it is given to, through that face.
static void *give(thing *t, int which) {
  if (!t) return NULL;
  InterlockedIncrement(&t->users);
  return &t->faces[which];
}

// What a call is about.
typedef struct {
  vui_window *w;
  heard *h;
  int64_t id;
  const heard_node *n; // NULL: the window, which is still empty
  int top;
} node;
static int find(void *p, node *o) {
  thing *t = ((face *)p)->of;
  if (!t->w) return 0;
  *o = (node){.w = t->w, .h = t->w->heard, .top = t->top};
  o->id = t->top ? heard_root(o->h->tree) : t->id;
  o->n = heard_get(o->h->tree, o->id);
  return o->n || t->top;
}
#define NODE(o) \
  node o; \
  if (!find(p, &o)) return UIA_E_ELEMENTNOTAVAILABLE

static double number(const node *o, uint32_t part) {
  const char *at = heard_part(o->n, part);
  return at ? *(const double *)(const void *)at : 0;
}
static int32_t whole(const heard_node *n, uint32_t part) {
  const char *at = heard_part(n, part);
  return at ? *(const int32_t *)(const void *)at : 0;
}
static int is_radio(const heard_node *n) { return n->role == HEARD_ROLE_radio || n->role == HEARD_ROLE_menuitemradio; }
static int is_field(const heard_node *n) { return n->role == HEARD_ROLE_textbox || n->role == HEARD_ROLE_searchbox; }
static int is_dialog(const heard_node *n) { return n->role == HEARD_ROLE_dialog || n->role == HEARD_ROLE_alertdialog; }
static int offers(const node *o, int which) {
  const heard_node *n = o->n;
  if (!n) return 0;
  switch (which) {
    case INVOKE: return n->can & HEARD_CAN_PRESS && !offers(o, TOGGLE) && !offers(o, ITEM);
    case TOGGLE: return HEARD_STATE(n, CHECKED) && !is_radio(n);
    case EXPAND: return HEARD_STATE(n, EXPANDED) != 0;
    case ITEM: return HEARD_STATE(n, SELECTED) || (is_radio(n) && HEARD_STATE(n, CHECKED));
    case SELECTION:
      return HEARD_STATE(n, MULTIPLE) || n->role == HEARD_ROLE_listbox || n->role == HEARD_ROLE_tree ||
             n->role == HEARD_ROLE_grid || n->role == HEARD_ROLE_treegrid || n->role == HEARD_ROLE_tablist ||
             n->role == HEARD_ROLE_radiogroup;
    case RANGE: return heard_part(n, HEARD_VALUE) != NULL;
    case VALUE: return is_field(n) || n->role == HEARD_ROLE_combobox || heard_part(n, HEARD_VALUE_TEXT);
    case SHOW: return (n->can & HEARD_CAN_SHOW) != 0;
    case SCROLL: return (n->can & HEARD_CAN_SCROLL) != 0;
    case DIALOG: return is_dialog(n);
    default: return 0;
  }
}
static int is_selected(const heard_node *n) {
  return is_radio(n) ? HEARD_STATE(n, CHECKED) == 2 : HEARD_STATE(n, SELECTED) == 2;
}
// While the focus stays in a combobox or a list, its item in question is what a reader is told has it.
static int64_t focus_of(const heard *h) {
  int64_t id = heard_focus(h->tree);
  const heard_node *n = heard_get(h->tree, id);
  const char *active = n ? heard_part(n, HEARD_ACTIVE) : NULL;
  int64_t item = active ? *(const int64_t *)(const void *)active : 0;
  return heard_get(h->tree, item) ? item : id;
}

// Puts it into the queue.
static HRESULT ask_with(const node *o, int32_t what, int32_t which, double x, char *text) {
  if (!o->n) return UIA_E_INVALIDOPERATION;
  if (!heard_may(o->h->tree, o->id, what, which)) {
    free(text);
    return HEARD_STATE(o->n, DISABLED) ? UIA_E_ELEMENTNOTENABLED : UIA_E_INVALIDOPERATION;
  }
  vui_event e = vui_event_of(o->w, VUI_ASK);
  e.a = what;
  e.b = which;
  e.c = (int32_t)(uint32_t)o->id;
  e.d = (int32_t)(uint32_t)((uint64_t)o->id >> 32);
  e.x = x;
  e.text = text;
  vui_push(e);
  vui_wake(NULL);
  return S_OK;
}
static HRESULT ask(const node *o, int32_t what, int32_t which, double x) { return ask_with(o, what, which, x, NULL); }

// --- Where it is: in the screen's pixels, whatever the window's scale.

static POINT corner(const heard *h) {
  POINT at = {0, 0};
  ClientToScreen(h->hwnd, &at);
  return at;
}
static struct UiaRect box_of(const node *o) {
  double box[4] = {0, 0, o->w->width, o->w->height}, scale = o->w->scale;
  POINT at = corner(o->h);
  if (o->n) heard_box(o->h->tree, o->id, box);
  return (struct UiaRect){at.x + box[0] * scale, at.y + box[1] * scale, box[2] * scale, box[3] * scale};
}
// Nothing of it can be seen, though one can go there: it was scrolled away, or the window isn't shown.
static int is_away(const node *o) {
  double box[4], of[4];
  if (!vui_window_visible(o->w)) return 1;
  if (!o->n) return 0;
  heard_box(o->h->tree, o->id, box);
  double left = fmax(box[0], 0), top = fmax(box[1], 0);
  double right = fmin(box[0] + box[2], o->w->width), below = fmin(box[1] + box[3], o->w->height);
  size_t left_to_do = heard_size(o->h->tree); // a tree with a loop in it would have no end
  for (int64_t up = heard_parent(o->h->tree, o->id); up && left_to_do--; up = heard_parent(o->h->tree, up)) {
    if (!heard_part(heard_get(o->h->tree, up), HEARD_SCROLL)) continue;
    heard_box(o->h->tree, up, of);
    left = fmax(left, of[0]);
    top = fmax(top, of[1]);
    right = fmin(right, of[0] + of[2]);
    below = fmin(below, of[1] + of[3]);
  }
  return right <= left || below <= top;
}

// --- What every object answers

static void put_bool(VARIANT *v, int yes) {
  v->vt = VT_BOOL;
  v->boolVal = yes ? VARIANT_TRUE : VARIANT_FALSE;
}
static void put_int(VARIANT *v, int32_t n) {
  v->vt = VT_I4;
  v->lVal = n;
}
static void put_text(VARIANT *v, const char *text) {
  v->vt = VT_BSTR;
  v->bstrVal = uia_text(text);
}
// `text` is from malloc. An empty one isn't said: Windows then looks elsewhere.
static void put_given(VARIANT *v, char *text) {
  if (text && text[0]) put_text(v, text);
  free(text);
}
static SAFEARRAY *things(vui_window *w, const int64_t *all, uint32_t many) {
  SAFEARRAY *to = SafeArrayCreateVector(VT_UNKNOWN, 0, many);
  LONG at = 0;
  for (uint32_t i = 0; to && i < many; i++) {
    thing *t = thing_at(w, all[i]);
    if (t) SafeArrayPutElement(to, &at, (IUnknown *)simple_of(t)); // takes a reference of its own
    at += t != NULL;
  }
  if (to && (uint32_t)at < many) SafeArrayRedim(to, &(SAFEARRAYBOUND){(ULONG)at, 0});
  return to;
}
static void put_things(VARIANT *v, vui_window *w, const int64_t *all, uint32_t many) {
  if (!many) return;
  v->vt = VT_ARRAY | VT_UNKNOWN;
  v->parray = things(w, all, many);
}

CALL options(IRawElementProviderSimple2 *p, enum ProviderOptions *to) {
  (void)p;
  *to = ProviderOptions_ServerSideProvider | ProviderOptions_UseComThreading;
  return S_OK;
}
CALL pattern(IRawElementProviderSimple2 *p, PATTERNID id, IUnknown **to) {
  static const PATTERNID patterns[FACES] = {
      [INVOKE] = UIA_InvokePatternId, [TOGGLE] = UIA_TogglePatternId, [EXPAND] = UIA_ExpandCollapsePatternId,
      [ITEM] = UIA_SelectionItemPatternId, [SELECTION] = UIA_SelectionPatternId, [RANGE] = UIA_RangeValuePatternId,
      [VALUE] = UIA_ValuePatternId, [SHOW] = UIA_ScrollItemPatternId, [SCROLL] = UIA_ScrollPatternId,
      [DIALOG] = UIA_WindowPatternId};
  *to = NULL;
  NODE(o);
  for (int i = INVOKE; i < FACES; i++) {
    if (patterns[i] == id && offers(&o, i)) *to = give(((face *)p)->of, i);
  }
  return S_OK;
}
static void property_of(const node *o, PROPERTYID id, VARIANT *v) {
  const heard_node *n = o->n;
  uint32_t bytes, many;
  switch (id) {
    case UIA_ControlTypePropertyId: put_int(v, uia_type(n)); break;
    case UIA_NamePropertyId: put_given(v, heard_name(o->h->tree, o->id)); break;
    case UIA_FullDescriptionPropertyId: put_given(v, heard_description(o->h->tree, o->id)); break;
    case UIA_HelpTextPropertyId: {
      const char *text = heard_text(n, HEARD_PLACEHOLDER, &bytes);
      if (text) put_text(v, text);
      break;
    }
    case UIA_AcceleratorKeyPropertyId: put_given(v, uia_keys(n)); break;
    case UIA_AriaRolePropertyId: put_text(v, heard_role_name(n->role)); break;
    case UIA_AriaPropertiesPropertyId: put_given(v, uia_attributes(n)); break;
    case UIA_FrameworkIdPropertyId: put_text(v, "Velvet"); break;
    case UIA_IsEnabledPropertyId: put_bool(v, !HEARD_STATE(n, DISABLED)); break;
    case UIA_IsKeyboardFocusablePropertyId: put_bool(v, n->can & HEARD_CAN_FOCUS || o->id == focus_of(o->h)); break;
    case UIA_HasKeyboardFocusPropertyId: put_bool(v, o->w->focused && o->id == focus_of(o->h)); break;
    case UIA_IsOffscreenPropertyId: put_bool(v, is_away(o)); break;
    case UIA_IsPasswordPropertyId: put_bool(v, HEARD_STATE(n, SECRET)); break;
    case UIA_IsRequiredForFormPropertyId: put_bool(v, HEARD_STATE(n, REQUIRED)); break;
    case UIA_IsDataValidForFormPropertyId: put_bool(v, !HEARD_STATE(n, INVALID)); break;
    case UIA_IsDialogPropertyId: put_bool(v, is_dialog(n)); break;
    // One that is nothing by itself is left out where a reader goes.
    case UIA_IsControlElementPropertyId:
    case UIA_IsContentElementPropertyId: put_bool(v, n->role != HEARD_ROLE_none); break;
    case UIA_OrientationPropertyId: put_int(v, (int32_t)HEARD_STATE(n, TURNED)); break;
    case UIA_LiveSettingPropertyId: put_int(v, (int32_t)HEARD_STATE(n, LIVE)); break;
    case UIA_LevelPropertyId:
      if (heard_part(n, HEARD_LEVEL)) put_int(v, whole(n, HEARD_LEVEL));
      break;
    case UIA_HeadingLevelPropertyId: {
      int32_t level = whole(n, HEARD_LEVEL);
      if (n->role == HEARD_ROLE_heading && level > 0 && level < 10) put_int(v, NO_HEADING + level);
      break;
    }
    case UIA_LandmarkTypePropertyId:
      if (uia_landmark(n)) put_int(v, uia_landmark(n));
      break;
    case UIA_PositionInSetPropertyId:
      if (heard_part(n, HEARD_INDEX)) put_int(v, whole(n, HEARD_INDEX) + 1);
      break;
    case UIA_SizeOfSetPropertyId: {
      // How many there are of it, which only the one around it says.
      const heard_node *around = heard_get(o->h->tree, heard_parent(o->h->tree, o->id));
      if (around && heard_part(n, HEARD_INDEX) && heard_part(around, HEARD_COUNT)) put_int(v, whole(around, HEARD_COUNT));
      break;
    }
    case UIA_LabeledByPropertyId: {
      const int64_t *all = heard_list(n, HEARD_LABELLED_BY, &many);
      thing *t = many ? thing_at(o->w, all[0]) : NULL;
      if (t) v->vt = VT_UNKNOWN, v->punkVal = give(t, SIMPLE);
      break;
    }
    case UIA_DescribedByPropertyId: {
      const int64_t *all = heard_list(n, HEARD_DESCRIBED_BY, &many);
      put_things(v, o->w, all, many);
      break;
    }
    case UIA_ControllerForPropertyId: {
      const char *active = heard_part(n, HEARD_ACTIVE);
      put_things(v, o->w, (const int64_t *)(const void *)active, active != NULL);
      break;
    }
    default: break; // Windows has its own answer
  }
}
CALL property(IRawElementProviderSimple2 *p, PROPERTYID id, VARIANT *v) {
  VariantInit(v);
  NODE(o);
  if (o.n) property_of(&o, id, v);
  if (o.top && v->vt == VT_EMPTY && id == UIA_NamePropertyId && o.w->title) put_text(v, o.w->title);
  if (o.top && v->vt == VT_EMPTY && id == UIA_ControlTypePropertyId) put_int(v, UIA_WindowControlTypeId);
  return S_OK;
}
CALL host(IRawElementProviderSimple2 *p, IRawElementProviderSimple **to) {
  *to = NULL;
  NODE(o);
  return o.top ? uia.host(o.h->hwnd, to) : S_OK;
}
CALL show_menu(IRawElementProviderSimple2 *p) {
  NODE(o);
  return ask(&o, VUI_ASK_MENU, 0, 0);
}

CALL navigate(IRawElementProviderFragment *p, enum NavigateDirection to, IRawElementProviderFragment **out) {
  *out = NULL;
  NODE(o);
  uint32_t many;
  int64_t found = 0;
  int within = to == NavigateDirection_FirstChild || to == NavigateDirection_LastChild;
  if (!o.n || (o.top && !within)) return S_OK; // what is around a window is Windows'
  int64_t around = heard_parent(o.h->tree, o.id);
  if (to == NavigateDirection_Parent) return *out = give(thing_at(o.w, around), FRAGMENT), S_OK;
  int64_t *in = heard_shown(o.h->tree, within ? o.id : around, &many);
  if (many && to == NavigateDirection_FirstChild) found = in[0];
  if (many && to == NavigateDirection_LastChild) found = in[many - 1];
  for (uint32_t i = 0; i < many && !within; i++) {
    if (in[i] != o.id) continue;
    if (to == NavigateDirection_NextSibling && i + 1 < many) found = in[i + 1];
    if (to == NavigateDirection_PreviousSibling && i > 0) found = in[i - 1];
    break;
  }
  free(in);
  *out = give(thing_at(o.w, found), FRAGMENT);
  return S_OK;
}
// This and `top_of` answer for a node that is gone too: by them `UiaDisconnectProvider` finds who holds it.
CALL runtime_id(IRawElementProviderFragment *p, SAFEARRAY **to) {
  const thing *t = ((face *)(void *)p)->of;
  *to = NULL;
  if (t->top) return S_OK; // it is its window's
  int32_t id[3] = {UiaAppendRuntimeId, (int32_t)(uint32_t)t->id, (int32_t)(uint32_t)((uint64_t)t->id >> 32)};
  *to = SafeArrayCreateVector(VT_I4, 0, 3);
  for (LONG i = 0; *to && i < 3; i++) SafeArrayPutElement(*to, &i, &id[i]);
  return *to ? S_OK : E_OUTOFMEMORY;
}
CALL rectangle(IRawElementProviderFragment *p, struct UiaRect *to) {
  *to = (struct UiaRect){0};
  NODE(o);
  *to = box_of(&o);
  return S_OK;
}
CALL other_roots(IRawElementProviderFragment *p, SAFEARRAY **to) {
  (void)p;
  *to = NULL;
  return S_OK;
}
CALL set_focus(IRawElementProviderFragment *p) {
  NODE(o);
  if (!o.top) return ask(&o, VUI_ASK_FOCUS, 0, 0);
  vui_window_focus(o.w);
  return S_OK;
}
CALL top_of(IRawElementProviderFragment *p, IRawElementProviderFragmentRoot **to) {
  vui_window *w = ((face *)(void *)p)->of->w;
  *to = w ? give(((heard *)w->heard)->top, TOP) : NULL;
  return w ? S_OK : UIA_E_ELEMENTNOTAVAILABLE;
}
CALL from_point(IRawElementProviderFragmentRoot *p, double x, double y, IRawElementProviderFragment **to) {
  *to = NULL;
  NODE(o);
  POINT at = corner(o.h);
  int64_t id = heard_at(o.h->tree, (x - at.x) / o.w->scale, (y - at.y) / o.w->scale);
  *to = give(id ? thing_at(o.w, id) : o.h->top, FRAGMENT);
  return S_OK;
}
CALL focused(IRawElementProviderFragmentRoot *p, IRawElementProviderFragment **to) {
  *to = NULL;
  NODE(o);
  *to = give(thing_at(o.w, focus_of(o.h)), FRAGMENT);
  return S_OK;
}

// --- What fits only some

// Nothing of this fits any more: a reader held on to it while the node became another.
#define FITTING(o, which) \
  NODE(o); \
  if (!offers(&o, which)) return UIA_E_INVALIDOPERATION

CALL invoke(IInvokeProvider *p) {
  FITTING(o, INVOKE);
  return ask(&o, VUI_ASK_PRESS, 0, 0);
}
CALL toggle(IToggleProvider *p) {
  FITTING(o, TOGGLE);
  return ask(&o, VUI_ASK_PRESS, 0, 0);
}
static enum ToggleState toggled(const heard_node *n) {
  uint32_t is = HEARD_STATE(n, CHECKED);
  return is == 3 ? ToggleState_Indeterminate : is == 2 ? ToggleState_On : ToggleState_Off;
}
CALL toggle_state(IToggleProvider *p, enum ToggleState *to) {
  FITTING(o, TOGGLE);
  *to = toggled(o.n);
  return S_OK;
}
CALL expand(IExpandCollapseProvider *p) {
  FITTING(o, EXPAND);
  return ask(&o, VUI_ASK_OPEN, 0, 0);
}
CALL collapse(IExpandCollapseProvider *p) {
  FITTING(o, EXPAND);
  return ask(&o, VUI_ASK_CLOSE, 0, 0);
}
static enum ExpandCollapseState expanded(const heard_node *n) {
  return HEARD_STATE(n, EXPANDED) == 2 ? ExpandCollapseState_Expanded : ExpandCollapseState_Collapsed;
}
CALL expand_state(IExpandCollapseProvider *p, enum ExpandCollapseState *to) {
  FITTING(o, EXPAND);
  *to = expanded(o.n);
  return S_OK;
}

// An item is selected by pressing it, as by the pointer.
static HRESULT press_unless(void *p, int is) {
  FITTING(o, ITEM);
  return is_selected(o.n) == is ? S_OK : ask(&o, VUI_ASK_PRESS, 0, 0);
}
CALL item_select(ISelectionItemProvider *p) { return press_unless(p, 1); }
CALL item_add(ISelectionItemProvider *p) { return press_unless(p, 1); }
// Of those of which one is always chosen, only another one can be.
CALL item_remove(ISelectionItemProvider *p) {
  FITTING(o, ITEM);
  int one_is = is_radio(o.n) || o.n->role == HEARD_ROLE_tab;
  return one_is && is_selected(o.n) ? UIA_E_INVALIDOPERATION : press_unless(p, 0);
}
CALL item_is(ISelectionItemProvider *p, BOOL *to) {
  FITTING(o, ITEM);
  *to = is_selected(o.n);
  return S_OK;
}
CALL item_in(ISelectionItemProvider *p, IRawElementProviderSimple **to) {
  *to = NULL;
  FITTING(o, ITEM);
  size_t left = heard_size(o.h->tree);
  for (int64_t up = heard_parent(o.h->tree, o.id); up && left--; up = heard_parent(o.h->tree, up)) {
    node around = {.w = o.w, .h = o.h, .id = up, .n = heard_get(o.h->tree, up)};
    if (!offers(&around, SELECTION)) continue;
    *to = give(thing_at(o.w, up), SIMPLE);
    break;
  }
  return S_OK;
}
// The selected ones in it, also those deeper: a tree's, or a grid's cells. `room`: how many there may be.
static uint32_t selected_in(const node *o, int64_t id, int64_t *all, uint32_t many, int depth) {
  uint32_t shown;
  int64_t *in = heard_shown(o->h->tree, id, &shown);
  for (uint32_t i = 0; i < shown; i++) {
    node item = {.w = o->w, .h = o->h, .id = in[i], .n = heard_get(o->h->tree, in[i])};
    if (offers(&item, ITEM) && is_selected(item.n) && many < heard_size(o->h->tree)) all[many++] = in[i];
    if (depth < 64 && !offers(&item, SELECTION)) many = selected_in(o, in[i], all, many, depth + 1);
  }
  free(in);
  return many;
}
CALL selection(ISelectionProvider *p, SAFEARRAY **to) {
  *to = NULL;
  FITTING(o, SELECTION);
  int64_t *all = malloc(heard_size(o.h->tree) * sizeof *all);
  if (!all) return E_OUTOFMEMORY;
  uint32_t many = selected_in(&o, o.id, all, 0, 0);
  *to = things(o.w, all, many);
  free(all);
  return S_OK;
}
CALL selects_many(ISelectionProvider *p, BOOL *to) {
  FITTING(o, SELECTION);
  *to = HEARD_STATE(o.n, MULTIPLE) != 0;
  return S_OK;
}
CALL selects_always(ISelectionProvider *p, BOOL *to) {
  FITTING(o, SELECTION);
  *to = o.n->role == HEARD_ROLE_tablist;
  return S_OK;
}

CALL range_set(IRangeValueProvider *p, double v) {
  FITTING(o, RANGE);
  if (!isfinite(v)) return E_INVALIDARG;
  // A reader steps by giving the value one step on. What can only go up and down goes a step that way, whatever it is given.
  double is = number(&o, HEARD_VALUE), by = number(&o, HEARD_STEP);
  int steps = o.n->can & HEARD_CAN_STEP, sets = o.n->can & HEARD_CAN_SET_NUMBER;
  if (steps && !sets && v == is) return S_OK;
  if (steps && (!sets || (by > 0 && fabs(fabs(v - is) - by) < by * 1e-6))) return ask(&o, VUI_ASK_STEP, v > is ? 1 : -1, 0);
  return ask(&o, VUI_ASK_SET_NUMBER, 0, v);
}
CALL range_value(IRangeValueProvider *p, double *to) {
  FITTING(o, RANGE);
  *to = number(&o, HEARD_VALUE);
  return S_OK;
}
CALL range_fixed(IRangeValueProvider *p, BOOL *to) {
  FITTING(o, RANGE);
  *to = !(o.n->can & (HEARD_CAN_SET_NUMBER | HEARD_CAN_STEP));
  return S_OK;
}
CALL range_max(IRangeValueProvider *p, double *to) {
  FITTING(o, RANGE);
  *to = number(&o, HEARD_MAX);
  return S_OK;
}
CALL range_min(IRangeValueProvider *p, double *to) {
  FITTING(o, RANGE);
  *to = number(&o, HEARD_MIN);
  return S_OK;
}
CALL range_step(IRangeValueProvider *p, double *to) {
  FITTING(o, RANGE);
  *to = number(&o, HEARD_STEP);
  return S_OK;
}

CALL value_set(IValueProvider *p, LPCWSTR text) {
  FITTING(o, VALUE);
  if (HEARD_STATE(o.n, READ_ONLY)) return UIA_E_INVALIDOPERATION;
  return ask_with(&o, VUI_ASK_SET_TEXT, 0, 0, vui_narrow(text ? text : L"", text ? (int)wcslen(text) : 0));
}
static BSTR value_of(const node *o) {
  uint32_t bytes;
  char *field = heard_field(o->h->tree, o->id);
  const char *shows = heard_shows(o->h->tree, o->id);
  if (!shows) shows = heard_text(o->n, HEARD_VALUE_TEXT, &bytes);
  BSTR text = uia_text(field ? field : shows ? shows : "");
  free(field);
  return text;
}
CALL value_value(IValueProvider *p, BSTR *to) {
  *to = NULL;
  FITTING(o, VALUE);
  *to = value_of(&o);
  return S_OK;
}
CALL value_fixed(IValueProvider *p, BOOL *to) {
  FITTING(o, VALUE);
  *to = !(o.n->can & HEARD_CAN_SET_TEXT) || HEARD_STATE(o.n, READ_ONLY);
  return S_OK;
}

CALL into_view(IScrollItemProvider *p) {
  FITTING(o, SHOW);
  return ask(&o, VUI_ASK_SHOW, 0, 0);
}

static const float *scroll_of(const node *o) {
  static const float none[4];
  const char *at = heard_part(o->n, HEARD_SCROLL);
  return at ? (const float *)(const void *)at : none;
}
static HRESULT scroll_by(const node *o, enum ScrollAmount by, int back, int on) {
  if (by == ScrollAmount_NoAmount) return S_OK;
  return ask(o, VUI_ASK_SCROLL, by == ScrollAmount_LargeDecrement || by == ScrollAmount_SmallDecrement ? back : on, 0);
}
CALL scroll(IScrollProvider *p, enum ScrollAmount x, enum ScrollAmount y) {
  FITTING(o, SCROLL);
  // Only the ways in which there is more.
  if ((x != ScrollAmount_NoAmount && scroll_of(&o)[2] <= 0) || (y != ScrollAmount_NoAmount && scroll_of(&o)[3] <= 0)) {
    return UIA_E_INVALIDOPERATION;
  }
  HRESULT done = scroll_by(&o, x, VUI_EDIT_LEFT, VUI_EDIT_RIGHT);
  return FAILED(done) ? done : scroll_by(&o, y, VUI_EDIT_PAGE_UP, VUI_EDIT_PAGE_DOWN);
}
CALL scroll_to(IScrollProvider *p, double x, double y) {
  (void)x, (void)y;
  FITTING(o, SCROLL);
  return UIA_E_INVALIDOPERATION; // it goes a page at a time
}
static double percent(const node *o, int up) {
  const float *s = scroll_of(o);
  return s[2 + up] > 0 ? fmin(fmax(100.0 * s[up] / s[2 + up], 0), 100) : -1;
}
static double part_seen(const node *o, int up) {
  double is = up ? o->n->height : o->n->width, more = scroll_of(o)[2 + up];
  return more > 0 && is > 0 ? 100 * is / (is + more) : 100;
}
CALL scroll_x(IScrollProvider *p, double *to) {
  FITTING(o, SCROLL);
  *to = percent(&o, 0);
  return S_OK;
}
CALL scroll_y(IScrollProvider *p, double *to) {
  FITTING(o, SCROLL);
  *to = percent(&o, 1);
  return S_OK;
}
CALL scroll_width(IScrollProvider *p, double *to) {
  FITTING(o, SCROLL);
  *to = part_seen(&o, 0);
  return S_OK;
}
CALL scroll_height(IScrollProvider *p, double *to) {
  FITTING(o, SCROLL);
  *to = part_seen(&o, 1);
  return S_OK;
}
CALL scrolls_x(IScrollProvider *p, BOOL *to) {
  FITTING(o, SCROLL);
  *to = scroll_of(&o)[2] > 0;
  return S_OK;
}
CALL scrolls_y(IScrollProvider *p, BOOL *to) {
  FITTING(o, SCROLL);
  *to = scroll_of(&o)[3] > 0;
  return S_OK;
}

CALL dialog_state(IWindowProvider *p, enum WindowVisualState to) {
  FITTING(o, DIALOG);
  return to == WindowVisualState_Normal ? S_OK : UIA_E_INVALIDOPERATION;
}
CALL dialog_close(IWindowProvider *p) {
  FITTING(o, DIALOG);
  return ask(&o, VUI_ASK_DISMISS, 0, 0);
}
CALL dialog_idle(IWindowProvider *p, int most, BOOL *to) {
  (void)most;
  FITTING(o, DIALOG);
  *to = TRUE;
  return S_OK;
}
CALL dialog_never(IWindowProvider *p, BOOL *to) {
  FITTING(o, DIALOG);
  *to = FALSE;
  return S_OK;
}
CALL dialog_modal(IWindowProvider *p, BOOL *to) {
  FITTING(o, DIALOG);
  *to = HEARD_STATE(o.n, MODAL) != 0;
  return S_OK;
}
CALL dialog_is(IWindowProvider *p, enum WindowVisualState *to) {
  FITTING(o, DIALOG);
  *to = WindowVisualState_Normal;
  return S_OK;
}
CALL dialog_ready(IWindowProvider *p, enum WindowInteractionState *to) {
  FITTING(o, DIALOG);
  *to = WindowInteractionState_ReadyForUserInteraction;
  return S_OK;
}

#define COM (void *)thing_ask, (void *)thing_add, (void *)thing_release
static const IRawElementProviderSimple2Vtbl does_simple = {COM, options, pattern, property, host, show_menu};
static const IRawElementProviderFragmentVtbl does_fragment = {COM,         navigate,  runtime_id, rectangle,
                                                              other_roots, set_focus, top_of};
static const IRawElementProviderFragmentRootVtbl does_top = {COM, from_point, focused};
static const IInvokeProviderVtbl does_invoke = {COM, invoke};
static const IToggleProviderVtbl does_toggle = {COM, toggle, toggle_state};
static const IExpandCollapseProviderVtbl does_expand = {COM, expand, collapse, expand_state};
static const ISelectionItemProviderVtbl does_item = {COM, item_select, item_add, item_remove, item_is, item_in};
static const ISelectionProviderVtbl does_selection = {COM, selection, selects_many, selects_always};
static const IRangeValueProviderVtbl does_range = {COM,       range_set, range_value, range_fixed,
                                                   range_max, range_min, range_step,  range_step};
static const IValueProviderVtbl does_value = {COM, value_set, value_value, value_fixed};
static const IScrollItemProviderVtbl does_show = {COM, into_view};
static const IScrollProviderVtbl does_scroll = {COM,      scroll,       scroll_to,     scroll_x, scroll_y,
                                                scroll_width, scroll_height, scrolls_x, scrolls_y};
static const IWindowProviderVtbl does_dialog = {COM,          dialog_state, dialog_close, dialog_idle,  dialog_never,
                                                dialog_never, dialog_modal, dialog_is,    dialog_ready, dialog_never};
static const void *const faces[FACES] = {
    [SIMPLE] = &does_simple, [FRAGMENT] = &does_fragment, [TOP] = &does_top,     [INVOKE] = &does_invoke,
    [TOGGLE] = &does_toggle, [EXPAND] = &does_expand,     [ITEM] = &does_item,   [SELECTION] = &does_selection,
    [RANGE] = &does_range,   [VALUE] = &does_value,       [SHOW] = &does_show,   [SCROLL] = &does_scroll,
    [DIALOG] = &does_dialog};

// --- Notices. Those of a node that nobody asked for are left out: nobody can know of it.

// The word that all systems' tests share for a notice; NULL: they have none.
static const char *word_for(int id) {
  switch (id) {
    case UIA_AutomationFocusChangedEventId: return "focus";
    case UIA_StructureChangedEventId: return "children";
    case UIA_SelectionItem_ElementSelectedEventId: return "selected";
    case UIA_NamePropertyId: return "name";
    case UIA_ExpandCollapseExpandCollapseStatePropertyId: return "expanded";
    case UIA_ToggleToggleStatePropertyId:
    case UIA_RangeValueValuePropertyId:
    case UIA_ValueValuePropertyId: return "value";
    default: return NULL;
  }
}
static void write_down(vui_window *w, int64_t id, int what) {
  const char *word = word_for(what);
  if (only_tests && word) heard_notice(&lines, ((heard *)w->heard)->tree, word, id);
}
char *uia_notices(void) {
  char *all = lines.text;
  lines = (heard_words){0};
  return all ? all : calloc(1, 1);
}
long uia_said(void) { return said; }

static void tell_event(vui_window *w, int64_t id, EVENTID what) {
  thing *t = thing_at(w, id);
  if (t && SUCCEEDED(uia.event(simple_of(t), what))) write_down(w, id, what);
}
// Its value now goes with it. What it was before isn't said: nobody keeps it.
static void tell_property(vui_window *w, int64_t id, PROPERTYID what, VARIANT is) {
  thing *t = thing_at(w, id);
  VARIANT was;
  VariantInit(&was);
  if (t && SUCCEEDED(uia.property(simple_of(t), what, was, is))) write_down(w, id, what);
  VariantClear(&is);
}
static void tell_children(vui_window *w, int64_t id) {
  thing *t = thing_at(w, id);
  if (t && SUCCEEDED(uia.structure(simple_of(t), StructureChangeType_ChildrenInvalidated, NULL, 0))) {
    write_down(w, id, UIA_StructureChangedEventId);
  }
}
static void announce(vui_window *w, const char *text, int urgent) {
  heard *h = w->heard;
  if (!uia.notice) return;
  wchar_t which[32] = L"velvet";
  if (only_tests) _snwprintf(which, 31, L"%ld", said + 1);
  BSTR words = uia_text(text), kind = SysAllocString(which);
  // The urgent one is said at once, the other when what is being said is over; none pushes out another.
  HRESULT done = uia.notice(simple_of(h->top), NotificationKind_Other,
                            urgent ? NotificationProcessing_ImportantAll : NotificationProcessing_All, words, kind);
  SysFreeString(words);
  SysFreeString(kind);
  if (FAILED(done)) return;
  said++;
  if (only_tests) heard_announced(&lines, text, urgent);
}
static void tell_focus(vui_window *w) {
  int64_t id = focus_of(w->heard);
  if (id && w->focused) tell_event(w, id, UIA_AutomationFocusChangedEventId);
}

// --- What an update did

static note *new_note(heard *h) {
  if (h->many == h->room) {
    h->room = h->room ? h->room * 2 : 16;
    h->notes = realloc(h->notes, h->room * sizeof *h->notes);
    if (!h->notes) abort();
  }
  h->notes[h->many] = (note){0};
  return &h->notes[h->many++];
}
// The tree has no more use for it. What a reader still holds of it says that it is gone.
static void let_go(thing *t) {
  if (t->users > 1 && uia.disconnect) uia.disconnect(simple_of(t));
  t->w = NULL;
  thing_release(&t->faces[SIMPLE]);
}
static void told(void *context, int64_t id, uint32_t changes, void **keeps) {
  heard *h = ((vui_window *)context)->heard;
  if (changes & HEARD_IS_GONE) {
    thing *t = *keeps;
    if (!t) return;
    *keeps = NULL;
    if (h->closes) return let_go(t);
    if (h->many_gone == h->room_gone) {
      h->room_gone = h->room_gone ? h->room_gone * 2 : 16;
      h->gone = realloc(h->gone, h->room_gone * sizeof *h->gone);
      if (!h->gone) abort();
    }
    h->gone[h->many_gone++] = t;
    return;
  }
  if (!(changes & HEARD_NEW_FOCUS) && !*keeps && id != heard_root(h->tree)) return;
  note *n = new_note(h);
  n->id = id;
  n->changes = changes;
}
static void spoken(void *context, const char *text, int urgent) {
  note *n = new_note(((vui_window *)context)->heard);
  n->text = malloc(strlen(text) + 1);
  if (!n->text) abort();
  strcpy(n->text, text);
  n->urgent = urgent;
}
static void tell_node(vui_window *w, int64_t id, uint32_t changes) {
  heard *h = w->heard;
  node o = {.w = w, .h = h, .id = id, .n = heard_get(h->tree, id), .top = id == heard_root(h->tree)};
  VARIANT v;
  if (!o.n) return;
  VariantInit(&v);
  // A text is its name.
  if (changes & HEARD_NEW_NAME || (changes & HEARD_NEW_VALUE && o.n->role == HEARD_ROLE_text)) {
    property_of(&o, UIA_NamePropertyId, &v);
    if (v.vt == VT_EMPTY) put_text(&v, "");
    tell_property(w, id, UIA_NamePropertyId, v);
  }
  if (changes & HEARD_NEW_VALUE && offers(&o, TOGGLE)) {
    put_int(&v, toggled(o.n));
    tell_property(w, id, UIA_ToggleToggleStatePropertyId, v);
  }
  if (changes & HEARD_NEW_VALUE && offers(&o, RANGE)) {
    v.vt = VT_R8;
    v.dblVal = number(&o, HEARD_VALUE);
    tell_property(w, id, UIA_RangeValueValuePropertyId, v);
  }
  if (changes & HEARD_NEW_VALUE && offers(&o, VALUE)) {
    v.vt = VT_BSTR;
    v.bstrVal = value_of(&o);
    tell_property(w, id, UIA_ValueValuePropertyId, v);
  }
  if (changes & HEARD_NEW_EXPANDED && offers(&o, EXPAND)) {
    put_int(&v, expanded(o.n));
    tell_property(w, id, UIA_ExpandCollapseExpandCollapseStatePropertyId, v);
  }
  if (changes & (is_radio(o.n) ? HEARD_NEW_VALUE : HEARD_NEW_SELECTED) && offers(&o, ITEM)) {
    put_bool(&v, is_selected(o.n));
    tell_property(w, id, UIA_SelectionItemIsSelectedPropertyId, v);
    if (is_selected(o.n)) tell_event(w, id, UIA_SelectionItem_ElementSelectedEventId);
  }
  if (changes & HEARD_NEW_STATE) {
    put_bool(&v, !HEARD_STATE(o.n, DISABLED));
    tell_property(w, id, UIA_IsEnabledPropertyId, v);
  }
  if (changes & HEARD_NEW_CHILDREN) tell_children(w, id);
}
static void tell_all(vui_window *w, int all) {
  heard *h = w->heard;
  int focus = 0;
  for (size_t i = 0; i < h->many_gone; i++) let_go(h->gone[i]);
  h->many_gone = 0;
  int listening = uia.listening();
  if (listening && all) tell_children(w, heard_root(h->tree));
  for (size_t i = 0; i < h->many; i++) {
    note n = h->notes[i];
    focus |= (n.changes & HEARD_NEW_FOCUS) != 0;
    if (n.changes & HEARD_NEW_ACTIVE && n.id == heard_focus(h->tree)) focus = 1;
    if (listening && n.text) announce(w, n.text, n.urgent);
    else if (listening && !(n.changes & HEARD_NEW_FOCUS) && !all) tell_node(w, n.id, n.changes);
    free(n.text);
  }
  h->many = 0;
  if (listening && focus) tell_focus(w);
}
void vui_window_heard(vui_window *w, const void *bytes, int64_t length) {
  heard *h = w->heard;
  if (!h || length <= 0) return;
  int64_t had = heard_root(h->tree);
  if (!heard_take(h->tree, bytes, (size_t)length, told, spoken, w)) return;
  // What Windows sends while it hears of this is no reason for a turn: we are in one.
  vui_ours++;
  tell_all(w, had != heard_root(h->tree));
  vui_ours--;
}
void vui_window_announce(vui_window *w, const char *text, int32_t urgent) {
  heard *h = w->heard;
  if (!h || !heard_root(h->tree) || !uia.listening()) return;
  vui_ours++;
  announce(w, text, urgent);
  vui_ours--;
}

// --- A window comes and goes

int uia_only_tests(void) {
  only_tests = 1;
  return load();
}
HWND uia_window(vui_window *w) { return w->heard ? ((heard *)w->heard)->hwnd : NULL; }
void uia_listen(vui_window *w, HWND hwnd, int ours) {
  if (w->heard) return;
  heard *h = calloc(1, sizeof *h);
  if (!h) return;
  h->tree = heard_open();
  h->hwnd = hwnd;
  h->ours = ours;
  h->top = new_thing(w, 0, 1);
  w->heard = h;
  vui_event e = vui_event_of(w, VUI_HEARD);
  e.a = 1;
  vui_push(e);
  vui_wake(NULL);
}
static void ignore(vui_window *w) {
  heard *h = w->heard;
  if (!h) return;
  // All that UI Automation has of this HWND goes, the window last: the nodes are let go of while the tree is there.
  vui_ours++;
  h->closes = 1;
  heard_close(h->tree, told, w);
  h->tree = heard_open();
  uia.answer(h->hwnd, 0, 0, NULL);
  let_go(h->top);
  heard_close(h->tree, told, w);
  vui_ours--;
  if (h->ours) DestroyWindow(h->hwnd);
  free(h->notes);
  free(h->gone);
  free(h);
  w->heard = NULL;
}
void uia_ignore(vui_window *w) {
  if (!w->heard) return;
  ignore(w);
  vui_push(vui_event_of(w, VUI_HEARD));
  vui_wake(NULL);
}
IRawElementProviderFragmentRoot *uia_top(vui_window *w) { return give(((heard *)w->heard)->top, TOP); }
int uia_message(vui_window *w, HWND hwnd, WPARAM wp, LPARAM lp, LRESULT *result) {
  if ((DWORD)lp != (DWORD)UiaRootObjectId || (only_tests && !w->heard) || !load()) return 0;
  // One that closes takes messages yet, and a new object would outlive it.
  win_window *o = vui_win_of(w);
  if ((o && o->closes) || (w->heard && ((heard *)w->heard)->closes)) return 0;
  // The first question is answered with an empty window: the program can't be called now. The tree follows in this turn.
  uia_listen(w, hwnd, 0);
  heard *h = w->heard;
  if (!h) return 0;
  *result = uia.answer(hwnd, wp, lp, simple_of(h->top));
  return 1;
}
void vui_os_heard(vui_window *w, int32_t what) {
  heard *h = w->heard;
  win_window *o = vui_win_of(w);
  if (o && what == VUI_HEARD_CLOSED) o->closes = 1;
  if (!h) return;
  if (what == VUI_HEARD_CLOSED) return ignore(w);
  if (!heard_root(h->tree) || !uia.listening()) return;
  vui_ours++;
  // A reader that comes with the keyboard has not heard what has the focus in it.
  if (what == VUI_HEARD_FOCUS) tell_focus(w);
  vui_ours--;
}
