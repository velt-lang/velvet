// Input methods on X11, by XIM, which IBus and Fcitx speak both. Without one Xlib composes accents itself. It can't
// ask for the text around the caret, so nothing typed before is converted again there.
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <dlfcn.h>
#include <locale.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#include "linux.h"
#include "x11.h"

#define FUNCTIONS(X) \
  X(XSetLocaleModifiers) X(XOpenIM) X(XGetIMValues) X(XSetIMValues) X(XCreateIC) X(XDestroyIC) X(XSetICFocus) \
  X(XUnsetICFocus) X(XSetICValues) X(XGetICValues) X(XVaCreateNestedList) X(XFilterEvent) X(Xutf8LookupString) \
  X(XRegisterIMInstantiateCallback) X(XSelectInput) X(XGetWindowAttributes) X(XFree)
#define DEFINE(name) static __typeof__(name) *x_##name;
FUNCTIONS(DEFINE)

static Display *display;
static double scale;
static XIM method;
static XIMStyle style;
static int looked;
// One window at a time composes. Its text comes in changes to what it was: code points, and how each is shown.
static vui_window *whose;
static wchar_t *shown;
static XIMFeedback *looks;
static int count, caret, changed;

static struct vui_x11_text *of(vui_window *w) { return vui_x11_text_of(w); }

static void nothing_composed(void) {
  count = caret = 0;
  changed = 1;
}
static int preedit_start(XIC c, XPointer data, XPointer call) {
  (void)c; (void)call;
  whose = (vui_window *)(void *)data;
  nothing_composed();
  return -1; // any length
}
static void preedit_done(XIC c, XPointer data, XPointer call) {
  (void)c; (void)data; (void)call;
  nothing_composed();
}
static void preedit_caret(XIC c, XPointer data, XPointer call) {
  (void)c; (void)data;
  XIMPreeditCaretCallbackStruct *to = (XIMPreeditCaretCallbackStruct *)(void *)call;
  if (to->direction != XIMAbsolutePosition) return;
  caret = to->position;
  changed = 1;
}
static void preedit_draw(XIC c, XPointer data, XPointer call) {
  (void)c;
  const XIMPreeditDrawCallbackStruct *d = (const XIMPreeditDrawCallbackStruct *)(void *)call;
  if (whose != (vui_window *)(void *)data) nothing_composed();
  whose = (vui_window *)(void *)data;
  int from = d->chg_first < 0 ? 0 : d->chg_first > count ? count : d->chg_first;
  int gone = d->chg_length < 0 ? 0 : d->chg_length > count - from ? count - from : d->chg_length;
  const XIMText *t = d->text;
  // `text` without a string changes the looks only.
  int looks_only = t && !t->string.multi_byte;
  int n = t && !looks_only ? t->length : looks_only ? gone : 0;
  wchar_t *text = calloc((size_t)(count - gone + n) + 1, sizeof *text);
  XIMFeedback *how = calloc((size_t)(count - gone + n) + 1, sizeof *how);
  for (int i = 0; i < from; i++) text[i] = shown[i], how[i] = looks[i];
  for (int i = from + gone; i < count; i++) text[i - gone + n] = shown[i], how[i - gone + n] = looks[i];
  mbstate_t state = {0};
  const char *bytes = t && !looks_only && !t->encoding_is_wchar ? t->string.multi_byte : NULL;
  for (int i = 0; i < n; i++) {
    if (looks_only) text[from + i] = shown[from + i];
    else if (!bytes) text[from + i] = t->string.wide_char[i];
    else {
      size_t took = mbrtowc(&text[from + i], bytes, MB_CUR_MAX, &state);
      if (took == 0 || took > 8) text[from + i] = 0xFFFD;
      else bytes += took;
    }
    if (t->feedback) how[from + i] = t->feedback[i];
  }
  free(shown);
  free(looks);
  shown = text;
  looks = how;
  count += n - gone;
  caret = d->caret;
  changed = 1;
}

// The input method went; it may come again.
static void method_gone(XIM m, XPointer data, XPointer call) {
  (void)m; (void)data; (void)call;
  method = NULL;
  for (vui_window *w = vui_windows; w; w = w->next) {
    struct vui_x11_text *t = of(w);
    // The next one is told anew of who listens, and where the caret is.
    if (t) *t = (struct vui_x11_text){.window = t->window};
  }
  nothing_composed();
}
static void method_came(Display *d, XPointer data, XPointer call) {
  (void)d; (void)data; (void)call;
  if (method) return;
  method = x_XOpenIM(display, NULL, NULL, NULL);
  if (!method) return;
  XIMCallback gone = {.callback = method_gone};
  x_XSetIMValues(method, XNDestroyCallback, &gone, NULL);
  XIMStyles *all = NULL;
  x_XGetIMValues(method, XNQueryInputStyle, &all, NULL);
  style = 0;
  // What is composed stands in our text; else the input method shows it in a window of its own.
  static const XIMStyle wanted[] = {XIMPreeditCallbacks | XIMStatusNothing, XIMPreeditCallbacks | XIMStatusNone,
                                    XIMPreeditNothing | XIMStatusNothing, XIMPreeditNone | XIMStatusNone};
  for (int i = 0; i < 4 && !style; i++) {
    for (int k = 0; all && k < all->count_styles; k++) if (all->supported_styles[k] == wanted[i]) style = wanted[i];
  }
  if (all) x_XFree(all);
  if (vui_keyed()) vui_x11_text(vui_keyed());
}

static int load(void) {
  void *lib = dlopen("libX11.so.6", RTLD_NOW | RTLD_LOCAL);
  int ok = lib != NULL;
#define FIND(name) ok = ok && (*(void **)&x_##name = dlsym(lib, #name)) != NULL;
  FUNCTIONS(FIND)
  return ok;
}
static void look(void) {
  looked = 1;
  if (!load()) return;
  // Xlib asks the process for its characters. In "C", which every program starts with, it has only ASCII.
  const char *now = setlocale(LC_CTYPE, NULL);
  if (now && (!strcmp(now, "C") || !strcmp(now, "POSIX"))) {
    if (!setlocale(LC_CTYPE, "") || MB_CUR_MAX < 4) setlocale(LC_CTYPE, "C.UTF-8");
  }
  x_XSetLocaleModifiers("");
  method_came(display, NULL, NULL);
  x_XRegisterIMInstantiateCallback(display, NULL, NULL, NULL, method_came, NULL);
}

static void make_context(vui_window *w) {
  struct vui_x11_text *t = of(w);
  XPointer me = (XPointer)w;
  XIMCallback start = {me, (XIMProc)(void *)preedit_start}, end = {me, (XIMProc)preedit_done};
  XIMCallback draw = {me, (XIMProc)preedit_draw}, move = {me, (XIMProc)preedit_caret};
  XPoint at = {0, 0};
  XVaNestedList preedit = x_XVaCreateNestedList(0, XNSpotLocation, &at, XNPreeditStartCallback, &start,
                                                XNPreeditDoneCallback, &end, XNPreeditDrawCallback, &draw,
                                                XNPreeditCaretCallback, &move, NULL);
  t->context = style & XIMPreeditCallbacks
                   ? x_XCreateIC(method, XNInputStyle, style, XNClientWindow, t->window, XNFocusWindow, t->window,
                                 XNPreeditAttributes, preedit, NULL)
                   : x_XCreateIC(method, XNInputStyle, style, XNClientWindow, t->window, XNFocusWindow, t->window, NULL);
  x_XFree(preedit);
  if (!t->context) return;
  // The events that the input method needs as well.
  long wants = 0;
  XWindowAttributes a;
  x_XGetICValues(t->context, XNFilterEvents, &wants, NULL);
  if (x_XGetWindowAttributes(display, t->window, &a)) x_XSelectInput(display, t->window, a.your_event_mask | wants);
}

// Characters, as UTF-16 counts them.
static int64_t units(const wchar_t *text, int n) {
  int64_t all = 0;
  for (int i = 0; i < n; i++) all += text[i] > 0xFFFF ? 2 : 1;
  return all;
}
static char *composed(void) {
  char *text = malloc((size_t)count * 4 + 1), *t = text;
  for (int i = 0; i < count; i++, t += strlen(t)) vui_utf8((uint32_t)shown[i], t);
  *t = 0;
  return text;
}
// The text input is over, and what was being composed with it. Some input methods send that as typed text now, which
// may come when the next text input is on already: it is known by what it says. (Xutf8ResetIC is there for this, but
// waits for an answer, and for ever if a key is on its way to the input method.)
static char *over;
static double over_at;
static void let_go(XIC context, vui_window *w) {
  free(over);
  over = whose == w && count ? composed() : NULL;
  over_at = vui_now();
  x_XUnsetICFocus(context);
  nothing_composed();
  changed = 0;
}
static int is_over(const char *text) {
  int is = over && !strcmp(over, text) && vui_now() - over_at < 0.5;
  free(over);
  over = NULL;
  return is;
}

void vui_x11_text_start(Display *d, double dots) {
  display = d;
  scale = dots;
}
void vui_x11_text(vui_window *w) {
  struct vui_x11_text *t = of(w);
  int on = vui_ime_on(w);
  if (!t || (!on && !t->context)) return;
  if (!looked) look();
  if (!method || !style) return;
  if (on && !t->context) make_context(w);
  if (!t->context) return;
  if (on != t->on) {
    t->on = on;
    if (on) x_XSetICFocus(t->context);
    else let_go(t->context, w);
  }
  if ( !(style & (XIMPreeditCallbacks | XIMPreeditNothing))) return;
  // The candidates' window goes under the caret: a spot is on the letters' base line.
  XPoint at = {(short)round(w->caret[0] * scale), (short)round((w->caret[1] + w->caret[3]) * scale)};
  if (at.x == t->at.x && at.y == t->at.y) return;
  t->at = at;
  XVaNestedList preedit = x_XVaCreateNestedList(0, XNSpotLocation, &at, NULL);
  x_XSetICValues(t->context, XNPreeditAttributes, preedit, NULL);
  x_XFree(preedit);
}
void vui_x11_text_focus(vui_window *w, int has) {
  struct vui_x11_text *t = of(w);
  if (has && !t->context) vui_x11_text(w); // the input method came while another window had the keyboard
  if (!t->context || !t->on) return;
  if (has) x_XSetICFocus(t->context);
  else x_XUnsetICFocus(t->context);
}
void vui_x11_text_closed(vui_window *w) {
  struct vui_x11_text *t = of(w);
  if (t->context) x_XDestroyIC(t->context);
  t->context = NULL;
  if (whose != w) return;
  whose = NULL;
  nothing_composed();
  changed = 0;
}

int vui_x11_text_takes(XEvent *e, vui_window *w) {
  if (!method) return 0;
  // Without a text input the keys are the program's, whatever the input method thinks.
  if (w && (e->type == KeyPress || e->type == KeyRelease) && !of(w)->on) return 0;
  return x_XFilterEvent(e, None);
}
int vui_x11_text_typed(vui_window *w, XKeyEvent *e, char *text, int room) {
  struct vui_x11_text *t = of(w);
  if (e->type == KeyPress && !e->keycode && e->send_event) return 2; // another program's: Xlib would look for what isn't there
  if ((!t->on && e->keycode) || !t->context || e->type != KeyPress) return 0;
  KeySym sym;
  Status how = 0;
  int n = x_Xutf8LookupString(t->context, e, text, room - 1, &sym, &how);
  if (how == XBufferOverflow) {
    // A whole sentence: at once and here.
    char *all = malloc((size_t)n + 1);
    n = x_Xutf8LookupString(t->context, e, all, n, &sym, &how);
    all[n] = 0;
    vui_told_insert(w, all, (vui_span){-1, -1});
    free(all);
    n = 0;
  }
  text[how == XLookupChars || how == XLookupBoth ? n : 0] = 0;
  if (e->keycode) return 1;
  // No key: it is what the input method made of several, and takes the place of what was composed. What it composes
  // since then it may have told already, and `changed` says so.
  if (text[0] && !is_over(text)) vui_told_insert(w, text, (vui_span){-1, -1});
  return 2;
}
void vui_x11_text_tell(void) {
  vui_window *w = whose;
  if (!changed || !w) return;
  changed = 0;
  char *text = composed();
  vui_span clause = {-1, -1};
  for (int i = 0; i < count; i++) {
    if (!(looks[i] & (XIMReverse | XIMHighlight))) continue;
    if (clause.from < 0) clause.from = units(shown, i);
    clause.to = units(shown, i + 1);
  }
  int64_t at = units(shown, caret < 0 ? 0 : caret > count ? count : caret);
  vui_told_mark(w, text, (vui_span){at, at}, clause, (vui_span){-1, -1});
  free(text);
}
