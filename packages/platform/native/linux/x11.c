// Windows on X11: where there is no Wayland. The window manager is asked by the rules that all of them follow (EWMH);
// where there is none (tests) a window has the keyboard and full screen by our own doing.
#define _GNU_SOURCE
#include <X11/XKBlib.h>
#include <X11/Xatom.h>
#include <X11/Xcursor/Xcursor.h>
#include <X11/Xlib.h>
#include <X11/Xresource.h>
#include <X11/Xutil.h>
#include <dlfcn.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "libs.h"
#include "linux.h"
#include "x11.h"

// Its libraries are opened at run time, as libs.h does it.
#define X_FUNCTIONS(X) \
  X(XOpenDisplay) X(XInternAtom) X(XSelectInput) X(XCreateWindow) X(XDestroyWindow) X(XMapRaised) \
  X(XWithdrawWindow) X(XIconifyWindow) X(XMoveWindow) X(XResizeWindow) X(XMoveResizeWindow) \
  X(XChangeProperty) X(XGetWindowProperty) X(XSetWMNormalHints) X(XSetWMProtocols) \
  X(XSendEvent) X(XPending) X(XNextEvent) X(XFlush) X(XSync) X(XFree) \
  X(XTranslateCoordinates) X(XSetInputFocus) X(XLookupString) X(XkbSetDetectableAutoRepeat) \
  X(XResourceManagerString) X(XrmInitialize) X(XrmGetStringDatabase) X(XrmGetResource) X(XrmDestroyDatabase) \
  X(XSetErrorHandler) X(XGrabPointer) X(XUngrabPointer) X(XWarpPointer) X(XDefineCursor) X(XFreeCursor) \
  X(XCreateFontCursor) X(XCreateBitmapFromData) X(XCreatePixmapCursor) X(XFreePixmap) X(XQueryExtension) \
  X(XGetEventData) X(XFreeEventData) X(XQueryPointer) X(XSetIOErrorHandler) X(XNextRequest)
#define DEFINE(name) static __typeof__(name) *x_##name;
X_FUNCTIONS(DEFINE)
static __typeof__(XcursorLibraryLoadCursor) *x_XcursorLibraryLoadCursor; // NULL: there is no such library
static __typeof__(XISelectEvents) *x_XISelectEvents;                     // the same
static __typeof__(XIQueryVersion) *x_XIQueryVersion;
static __typeof__(XIQueryDevice) *x_XIQueryDevice;
static __typeof__(XIFreeDeviceInfo) *x_XIFreeDeviceInfo;
// Since libX11 1.7. NULL: before that a server that goes ends the program, whatever we do.
static void (*x_XSetIOErrorExitHandler)(Display *, void (*)(Display *, void *), void *);

static int load(void) {
  void *lib = dlopen("libX11.so.6", RTLD_NOW | RTLD_LOCAL);
  int ok = lib != NULL;
#define FIND(name) ok = ok && (*(void **)&x_##name = dlsym(lib, #name)) != NULL;
  X_FUNCTIONS(FIND)
#undef FIND
  if (lib) *(void **)&x_XSetIOErrorExitHandler = dlsym(lib, "XSetIOErrorExitHandler");
  void *cursors = dlopen("libXcursor.so.1", RTLD_NOW | RTLD_LOCAL), *input = dlopen("libXi.so.6", RTLD_NOW | RTLD_LOCAL);
  if (cursors) *(void **)&x_XcursorLibraryLoadCursor = dlsym(cursors, "XcursorLibraryLoadCursor");
  if (input) *(void **)&x_XISelectEvents = dlsym(input, "XISelectEvents");
  if (input) *(void **)&x_XIQueryVersion = dlsym(input, "XIQueryVersion");
  if (input) *(void **)&x_XIQueryDevice = dlsym(input, "XIQueryDevice");
  if (input) *(void **)&x_XIFreeDeviceInfo = dlsym(input, "XIFreeDeviceInfo");
  return ok;
}

typedef struct {
  vui_handle handle;
  Window window;
  struct vui_x11_text text;
  Cursor cursor;
  int mapped, wants_keyboard, placed;
  int framed; // the window manager has said once how large its frame is
  int turning; // 1 + the full screen that is so, and told once its size has come
  int left, right, top, bottom;              // the frame around it, in pixels
  int32_t wide, high;                        // in pixels, as last told
  // The requests by which a window that isn't shown got its size and its place, which count at once: what the server or
  // the window manager said before them is out of date when it comes.
  unsigned long sized, moved;
  double back_x, back_y, back_wide, back_high; // without a window manager: before full screen
} land;
static land *of(vui_window *w) { return w->own; }
struct vui_x11_text *vui_x11_text_of(vui_window *w) { return w->on == &vui_x11.windows ? &of(w)->text : NULL; }

static Display *display;
static Window root;
static int screen;
static double scale = 1;
static int raw_events; // XInput's opcode, 0: there is none
static Cursor unseen;

enum { WM_PROTOCOLS, WM_DELETE_WINDOW, WM_STATE, NET_WM_PING, NET_WM_PID, NET_WM_NAME, UTF8_STRING, NET_WM_STATE, FULLSCREEN,
       MAX_VERT, MAX_HORZ, HIDDEN, NET_SUPPORTED, NET_ACTIVE_WINDOW, NET_WM_MOVERESIZE, NET_FRAME_EXTENTS,
       NET_SUPPORTING_WM_CHECK, MOTIF_WM_HINTS, ABOVE, NET_REQUEST_FRAME_EXTENTS, NET_WORKAREA,
       NET_CURRENT_DESKTOP, ATOMS };
static Atom atoms[ATOMS];

static vui_window *window_of(Window x) {
  for (vui_window *w = vui_windows; w; w = w->next) if (w->on == &vui_x11.windows && of(w)->window == x) return w;
  return NULL;
}

// A property's 32-bit parts, to be freed by XFree; `*count` 0: there is none.
static unsigned long *longs(Window x, Atom property, Atom type, unsigned long *count) {
  Atom got;
  int format;
  unsigned long rest;
  unsigned char *data = NULL;
  *count = 0;
  if (x_XGetWindowProperty(display, x, property, 0, 4096, False, type, &got, &format, count, &rest, &data)) return NULL;
  if (format != 32) *count = 0;
  return (unsigned long *)data;
}
// What the panels leave of all screens together, on the desktop that is shown. The server is asked only after it changed: a
// window asks at each step while it is dragged.
static long area[4];
static int area_known;
static void look_at_area(void) {
  if (area_known) return;
  area_known = 1;
  unsigned long n, m;
  unsigned long *now = longs(root, atoms[NET_CURRENT_DESKTOP], XA_CARDINAL, &m);
  unsigned long *is = longs(root, atoms[NET_WORKAREA], XA_CARDINAL, &n);
  unsigned long from = m && now[0] < n / 4 ? now[0] * 4 : 0;
  memcpy(area, (long[]){0, 0, DisplayWidth(display, screen), DisplayHeight(display, screen)}, sizeof area);
  for (unsigned long i = 0; n >= 4 && i < 4; i++) area[i] = (long)is[from + i];
  if (now) x_XFree(now);
  if (is) x_XFree(is);
}
// Whether the window manager follows a rule; without one none is.
static int supports(int atom) {
  unsigned long n, m;
  int found = 0;
  unsigned long *alive = longs(root, atoms[NET_SUPPORTING_WM_CHECK], XA_WINDOW, &m);
  unsigned long *all = m ? longs(root, atoms[NET_SUPPORTED], XA_ATOM, &n) : NULL;
  for (unsigned long i = 0; all && i < n; i++) found |= all[i] == atoms[atom];
  if (alive) x_XFree(alive);
  if (all) x_XFree(all);
  return found;
}
static void ask(vui_window *w, int atom, long a, long b, long c, long d, long e) {
  XEvent m = {.xclient = {.type = ClientMessage, .window = of(w)->window, .message_type = atoms[atom], .format = 32,
                          .data.l = {a, b, c, d, e}}};
  x_XSendEvent(display, root, False, SubstructureNotifyMask | SubstructureRedirectMask, &m);
}

// The server's complaints (a window that went a moment ago) are no reason to end the program, which Xlib would.
static int complaint(Display *d, XErrorEvent *e) {
  (void)d; (void)e;
  return 0;
}

// The server went. Xlib would end the program, by its handler of the one and by that of the other; now all that asks for
// something does nothing, and the program may save what it has.
static int gone;
static int broken(Display *d) {
  (void)d;
  if (!gone) fputs("velvet: the X server ended the connection\n", stderr);
  return 0;
}
static void ended(Display *d, void *none) {
  (void)d; (void)none;
  if (gone) return;
  gone = 1;
  for (vui_window *w = vui_windows; w; w = w->next) {
    if (w->on != &vui_x11.windows) continue;
    of(w)->handle.shown = 0;
    vui_told_lost(w);
  }
}

static int start(void) {
  if (!load()) return 0;
  display = x_XOpenDisplay(NULL);
  if (!display) return 0;
  x_XSetErrorHandler(complaint);
  if (x_XSetIOErrorExitHandler) {
    x_XSetIOErrorHandler(broken);
    x_XSetIOErrorExitHandler(display, ended, NULL);
  }
  vui_load_xkb();
  screen = DefaultScreen(display);
  root = RootWindow(display, screen);
  static const char *const names[ATOMS] = {
      "WM_PROTOCOLS", "WM_DELETE_WINDOW", "WM_STATE", "_NET_WM_PING", "_NET_WM_PID", "_NET_WM_NAME", "UTF8_STRING",
      "_NET_WM_STATE", "_NET_WM_STATE_FULLSCREEN", "_NET_WM_STATE_MAXIMIZED_VERT", "_NET_WM_STATE_MAXIMIZED_HORZ",
      "_NET_WM_STATE_HIDDEN", "_NET_SUPPORTED", "_NET_ACTIVE_WINDOW", "_NET_WM_MOVERESIZE", "_NET_FRAME_EXTENTS",
      "_NET_SUPPORTING_WM_CHECK", "_MOTIF_WM_HINTS", "_NET_WM_STATE_ABOVE",
      "_NET_REQUEST_FRAME_EXTENTS", "_NET_WORKAREA", "_NET_CURRENT_DESKTOP"};
  for (int i = 0; i < ATOMS; i++) atoms[i] = x_XInternAtom(display, names[i], False);
  // The desktop's scale is the letters' dots an inch: 96 is one pixel a point.
  char *resources = x_XResourceManagerString(display);
  if (resources) {
    x_XrmInitialize();
    XrmDatabase db = x_XrmGetStringDatabase(resources);
    char *type;
    XrmValue value;
    if (x_XrmGetResource(db, "Xft.dpi", "Xft.Dpi", &type, &value) && value.addr) {
      double dots = atof(value.addr);
      if (dots >= 48 && dots <= 768) scale = dots / 96;
    }
    x_XrmDestroyDatabase(db);
  }
  x_XkbSetDetectableAutoRepeat(display, True, NULL);
  int event, error, major = 2, minor = 2; // it answers with what it has, up to this
  if (x_XISelectEvents && x_XIQueryVersion && x_XQueryExtension(display, "XInputExtension", &raw_events, &event, &error) &&
      x_XIQueryVersion(display, &major, &minor) != Success) raw_events = 0;
  if (!x_XISelectEvents || !x_XIQueryVersion || !x_XIQueryDevice || !x_XIFreeDeviceInfo) raw_events = 0;
  int touches = raw_events && (major > 2 || (major == 2 && minor >= 2));
  vui_x11_touch_start(scale, touches ? x_XISelectEvents : NULL);
  vui_x11_text_start(display, scale);
  vui_x11_clip_start(display, root);
  vui_x11_screens_start(display, root);
  area_known = 0;
  x_XSelectInput(display, root, PropertyChangeMask);
  vui_x11_drop_start(display, root, scale);
  vui_x11_see_start(display, root, screen);
  return 1;
}

// --- input

static int32_t mods_of(unsigned state) {
  return (state & ShiftMask ? 1 : 0) | (state & ControlMask ? 2 : 0) | (state & Mod1Mask ? 4 : 0) |
         (state & Mod4Mask ? 8 : 0) | (state & LockMask ? 16 : 0) | (state & Mod2Mask ? 32 : 0);
}
void vui_utf8(uint32_t c, char *into) {
  int n = 0;
  if (c < 0x80) into[n++] = (char)c;
  else if (c < 0x800) into[n++] = (char)(0xC0 | c >> 6);
  else if (c < 0x10000) into[n++] = (char)(0xE0 | c >> 12), into[n++] = (char)(0x80 | (c >> 6 & 0x3F));
  else into[n++] = (char)(0xF0 | c >> 18), into[n++] = (char)(0x80 | (c >> 12 & 0x3F)), into[n++] = (char)(0x80 | (c >> 6 & 0x3F));
  if (c >= 0x80) into[n++] = (char)(0x80 | (c & 0x3F));
  into[n] = 0;
}
static uint32_t symbol(uint32_t mods, void *event) {
  XKeyEvent e = *(XKeyEvent *)event;
  char latin[8];
  KeySym sym = 0;
  e.state = mods;
  x_XLookupString(&e, latin, sizeof latin, &sym, NULL);
  return (uint32_t)sym;
}
static void on_key(vui_window *w, XKeyEvent *e) {
  int32_t code = (int32_t)e->keycode - 8; // evdev's, as every X server today has it
  char text[256] = "", latin[8];
  int on = e->type == KeyPress, typed = vui_x11_text_typed(w, e, text, sizeof text);
  if (typed == 2) return;
  if (on) vui_key_symbols(code, e->state, symbol, e);
  if (on && !typed) {
    KeySym sym = 0;
    x_XLookupString(e, latin, sizeof latin, &sym, NULL);
    uint32_t c = vui_xkb_keysym_to_utf32 ? vui_xkb_keysym_to_utf32((xkb_keysym_t)sym) : sym < 0x100 ? (uint32_t)sym : 0;
    if (c) vui_utf8(c, text);
  }
  int again = on && code >= 0 && code < VUI_KEYS && w->keys[code];
  vui_told_key(w, code, on ? (again ? 2 : 1) : 0, mods_of(e->state), text);
}

static struct {
  Time time;
  unsigned button;
  int x, y, count;
} press;
static void on_button(vui_window *w, XButtonEvent *e) {
  int on = e->type == ButtonPress;
  double x = e->x / scale, y = e->y / scale;
  if (e->button >= 4 && e->button <= 7) {
    // A wheel's step, which has no size here: three lines of 16 points.
    double by = e->button % 2 ? -48 : 48;
    if (on) vui_told_scroll(w, (vui_event){.x = e->button > 5 ? by : 0, .y = e->button < 6 ? by : 0, .z = vui_now(),
                                           .c = mods_of(e->state), .at_x = x, .at_y = y});
    return;
  }
  int32_t button = e->button == 1 ? 0 : e->button == 3 ? 1 : e->button == 2 ? 2 : (int32_t)e->button - 5;
  if (on) {
    int again = press.button == e->button && e->time - press.time < 400 && abs(press.x - e->x) < 4 && abs(press.y - e->y) < 4;
    press.count = again ? press.count + 1 : 1;
    press.time = e->time;
    press.button = e->button;
    press.x = e->x;
    press.y = e->y;
  }
  if (!vui_bar_button(w, button, on, x, y, press.count)) {
    vui_told_button(w, button, on, x, y, mods_of(e->state), press.count);
  }
}
static void on_pointer(vui_window *w, int x, int y, unsigned state) {
  int none = !(state & (Button1Mask | Button2Mask | Button3Mask));
  // `state` knows nothing of the buttons beside these.
  for (int32_t i = 3; i < VUI_BUTTONS; i++) if (w->buttons[i]) none = 0;
  if (!vui_bar_pointer(w, x / scale, y / scale)) vui_told_pointer(w, x / scale, y / scale, mods_of(state), none);
}
// What the last movement came from. A tablet, and the mouse of a virtual machine, tell where they are and not how far they
// went: `places`.
static struct {
  int device, places, known;
  double low[2], size[2], at[2]; // of its two directions; `at` in pixels of the screen, once it is `known`
} source;
static void look_at_source(int device) {
  int n = 0;
  memset(&source, 0, sizeof source);
  source.device = device;
  XIDeviceInfo *d = x_XIQueryDevice(display, device, &n);
  int found = 0;
  for (int i = 0; d && n > 0 && i < d->num_classes; i++) {
    const XIValuatorClassInfo *v = (const XIValuatorClassInfo *)(void *)d->classes[i];
    if (v->type != XIValuatorClass || v->number < 0 || v->number > 1 || v->mode != XIModeAbsolute || !(v->max > v->min)) continue;
    source.low[v->number] = v->min;
    source.size[v->number] = v->max - v->min;
    found++;
  }
  source.places = found == 2;
  if (d) x_XIFreeDeviceInfo(d);
}
static void on_raw(XIRawEvent *e) {
  vui_window *w = vui_keyed();
  if (!w || w->on != &vui_x11.windows) return;
  if (e->sourceid != source.device) look_at_source(e->sourceid);
  double by[2] = {0, 0}, raw[2] = {0, 0};
  const double *value = e->valuators.values, *measured = e->raw_values;
  for (int i = 0; i < e->valuators.mask_len * 8 && i < 2; i++) {
    if (!XIMaskIsSet(e->valuators.mask, i)) continue;
    by[i] = *value++ / scale;
    raw[i] = *measured++;
    if (!source.places) continue;
    // How far it is from the last place; what it measures has no size of its own.
    double at = (raw[i] - source.low[i]) / source.size[i] * (i ? DisplayHeight(display, screen) : DisplayWidth(display, screen));
    by[i] = source.known & 1 << i ? (at - source.at[i]) / scale : 0;
    source.at[i] = at;
    source.known |= 1 << i;
    raw[i] = 0;
  }
  if (by[0] || by[1]) vui_told_delta(w, by[0], by[1], raw[0], raw[1], 0);
}

// --- what the window manager says

static void is_at(vui_window *w, int x, int y) {
  if (of(w)->mapped) vui_told_place(w, (x - of(w)->left) / scale, (y - of(w)->top) / scale);
}
static void look_at_place(vui_window *w) {
  Window child;
  int x = 0, y = 0;
  if (!of(w)->mapped) return;
  x_XTranslateCoordinates(display, of(w)->window, root, 0, 0, &x, &y, &child);
  is_at(w, x, y);
}
void vui_x11_corner(vui_window *w, double *x, double *y) {
  *x = w->x + of(w)->left / scale;
  *y = w->y + of(w)->top / scale;
}
static void turned(vui_window *w, int32_t n) {
  (void)n;
  if (!of(w)->turning) return;
  int is_full = of(w)->turning - 1;
  of(w)->turning = 0;
  vui_told_full(w, is_full);
}
static void look_at_state(vui_window *w) {
  unsigned long n;
  int is_full = 0, tall = 0, broad = 0, hidden = 0, above = 0;
  unsigned long *all = longs(of(w)->window, atoms[NET_WM_STATE], XA_ATOM, &n);
  for (unsigned long i = 0; i < n; i++) {
    is_full |= all[i] == atoms[FULLSCREEN];
    tall |= all[i] == atoms[MAX_VERT];
    broad |= all[i] == atoms[MAX_HORZ];
    hidden |= all[i] == atoms[HIDDEN];
    above |= all[i] == atoms[ABOVE];
  }
  if (all) x_XFree(all);
  // (Hidden it has no states: what it was is kept for when it is shown again.)
  if (of(w)->handle.shown) vui_told_maximised(w, tall && broad);
  w->elsewhere = is_full;
  // (A window that hides loses its states: this one comes back with it.) The user may have asked the window manager.
  if (of(w)->mapped && of(w)->handle.shown) vui_told_flags(w, above ? w->flags | VUI_WINDOW_ON_TOP : w->flags & ~VUI_WINDOW_ON_TOP);
  if (hidden != w->minimised) vui_told_minimised(w, hidden);
  if (is_full == w->full || (w->changing && is_full != w->want_full)) return;
  // The state is told first and the size after it; ours comes after the resizes. (It may have the size already.)
  of(w)->turning = 1 + is_full;
  vui_after(0.1, w, turned, 0);
}
// Whether a new size may be another state's: only then is the server asked again. Its word of the state may come after the size.
static int may_be_large(vui_window *w, int wide, int high) {
  return w->maximised || w->elsewhere || w->full || (wide * 10 >= area[2] * 9 && high * 10 >= area[3] * 8);
}
static void place(vui_window *w, double x, double y);
static void look_at_frame(vui_window *w) {
  unsigned long n;
  unsigned long *sides = longs(of(w)->window, atoms[NET_FRAME_EXTENTS], XA_CARDINAL, &n);
  if (n == 4) {
    of(w)->left = (int)sides[0];
    of(w)->right = (int)sides[1];
    of(w)->top = (int)sides[2];
    of(w)->bottom = (int)sides[3];
  }
  if (sides) x_XFree(sides);
}

static int32_t screens(vui_screen *all, int32_t most) {
  if (!gone) look_at_area();
  int32_t count = gone ? 0 : vui_x11_screens(all, most, area);
  if (!count && !gone && most > 0) { // without RandR they are one
    all[0] = (vui_screen){(double)area[0], (double)area[1], (double)area[2], (double)area[3], 1};
    count = 1;
  }
  for (int32_t i = 0; i < count && i < most; i++) {
    all[i].x /= scale, all[i].y /= scale, all[i].width /= scale, all[i].height /= scale;
  }
  return count;
}
// The frame of a window that the program gave a place is known for the first time: it was placed without, and may hang out of its
// screen by as much.
static void frame_in(vui_window *w) {
  land *l = of(w);
  if (l->framed) return;
  l->framed = 1;
  if (!l->placed || w->full || w->maximised || w->want_max) return;
  double x = w->x, y = w->y;
  double wide = w->width + (l->left + l->right) / scale, high = w->height + (l->top + l->bottom) / scale;
  vui_screen all[16];
  int32_t count = screens(all, 16);
  for (int32_t i = 0; i < count && i < 16; i++) {
    const vui_screen *s = &all[i];
    if (x < s->x || y < s->y || x >= s->x + s->width || y >= s->y + s->height) continue;
    x = fmax(s->x, fmin(x, s->x + s->width - wide));
    y = fmax(s->y, fmin(y, s->y + s->height - high));
    break;
  }
  if (x != w->x || y != w->y) place(w, x, y);
}

static void take_keyboard(vui_window *w) {
  if (!of(w)->mapped) {
    of(w)->wants_keyboard = 1;
    return;
  }
  of(w)->wants_keyboard = 0;
  if (supports(NET_ACTIVE_WINDOW)) ask(w, NET_ACTIVE_WINDOW, 1, CurrentTime, 0, 0, 0);
  else x_XSetInputFocus(display, of(w)->window, RevertToPointerRoot, CurrentTime);
}

static void solid(vui_window *w) { vui_x11_solid(w, of(w)->window, scale); }

static void on_event(XEvent *e) {
  if (e->type == GenericEvent) {
    if (raw_events && e->xcookie.extension == raw_events && x_XGetEventData(display, &e->xcookie)) {
      if (e->xcookie.evtype == XI_RawMotion) on_raw(e->xcookie.data);
      if (e->xcookie.evtype >= XI_TouchBegin && e->xcookie.evtype <= XI_TouchEnd) {
        const XIDeviceEvent *touch = e->xcookie.data;
        vui_window *in = window_of(touch->event);
        if (touch->evtype != XI_TouchUpdate) vui_x11_clip_input(touch->time);
        if (in) vui_x11_touch(in, touch, mods_of((unsigned)touch->mods.effective));
      }
      x_XFreeEventData(display, &e->xcookie);
    }
    return;
  }
  if (vui_x11_clip_event(e) || vui_x11_screens_event(e) || vui_x11_see_event(e)) return;
  if (e->type == KeyPress || e->type == KeyRelease) vui_x11_clip_input(e->xkey.time);
  if (e->type == ButtonPress || e->type == ButtonRelease) vui_x11_clip_input(e->xbutton.time);
  if (e->type == PropertyNotify && e->xany.window == root) {
    if (e->xproperty.atom == atoms[NET_WORKAREA] || e->xproperty.atom == atoms[NET_CURRENT_DESKTOP]) area_known = 0;
    return;
  }
  vui_window *w = window_of(e->xany.window);
  if (vui_x11_drop_event(w, e) || !w) return;
  int changed;
  switch (e->type) {
    case KeyPress:
    case KeyRelease: on_key(w, &e->xkey); break;
    case ButtonPress:
    case ButtonRelease: on_button(w, &e->xbutton); break;
    case MotionNotify: on_pointer(w, e->xmotion.x, e->xmotion.y, e->xmotion.state); break;
    case EnterNotify:
      if (e->xcrossing.mode == NotifyNormal) on_pointer(w, e->xcrossing.x, e->xcrossing.y, e->xcrossing.state);
      break;
    case LeaveNotify:
      if (e->xcrossing.mode != NotifyNormal) break;
      vui_bar_left(w);
      vui_told_pointer_left(w);
      break;
    case FocusIn:
    case FocusOut:
      // A grab of the keyboard (a shortcut of the desktop's) takes it for a moment only.
      if (e->xfocus.mode == NotifyGrab || e->xfocus.mode == NotifyUngrab || e->xfocus.detail == NotifyPointer) break;
      vui_told_keyboard(w, e->type == FocusIn);
      vui_x11_text_focus(w, e->type == FocusIn);
      break;
    case MapNotify:
      of(w)->mapped = 1;
      look_at_place(w);
      // A window manager may hear of the parts for its frame around the window only from now on (Openbox).
      if (w->solids >= 0) solid(w);
      if (of(w)->wants_keyboard) take_keyboard(w);
      break;
    case UnmapNotify: of(w)->mapped = 0; break;
    case ConfigureNotify:
      changed = 0;
      look_at_area();
      if (e->xany.serial >= of(w)->sized) {
        changed = of(w)->wide != e->xconfigure.width || of(w)->high != e->xconfigure.height;
        of(w)->wide = e->xconfigure.width;
        of(w)->high = e->xconfigure.height;
        if (changed && may_be_large(w, of(w)->wide, of(w)->high)) look_at_state(w); // whether this is its own size
        vui_told_size(w, e->xconfigure.width / scale, e->xconfigure.height / scale, scale);
      }
      // The window manager's own word has the place on the screen, which is all that comes while a window is dragged. The
      // server's is counted from the frame around the window.
      if (!e->xconfigure.send_event) look_at_place(w);
      else if (e->xany.serial >= of(w)->moved) is_at(w, e->xconfigure.x, e->xconfigure.y);
      if (changed) turned(w, 0);
      break;
    case PropertyNotify:
      if (e->xproperty.atom == atoms[NET_WM_STATE]) look_at_state(w);
      if (e->xproperty.atom == atoms[NET_FRAME_EXTENTS]) {
        look_at_frame(w);
        look_at_place(w);
        frame_in(w);
      }
      break;
    case ClientMessage:
      if (e->xclient.message_type != atoms[WM_PROTOCOLS]) break;
      if ((Atom)e->xclient.data.l[0] == atoms[WM_DELETE_WINDOW]) vui_told_close(w);
      if ((Atom)e->xclient.data.l[0] == atoms[NET_WM_PING]) {
        e->xclient.window = root;
        x_XSendEvent(display, root, False, SubstructureNotifyMask | SubstructureRedirectMask, e);
      }
      break;
    default: break;
  }
}

static int file(void) { return gone ? -1 : ConnectionNumber(display); }
static void prepare(void) {
  double until = vui_now() + 0.01;
  while (!gone && x_XPending(display)) { // sends what waits, too
    if (vui_now() > until) {
      // Somebody sends as fast as we read: the loop comes back for the rest, and does other things between.
      vui_wake(NULL);
      break;
    }
    XEvent e;
    x_XNextEvent(display, &e);
    if (!vui_x11_text_takes(&e, window_of(e.xany.window))) on_event(&e);
  }
  vui_x11_text_tell();
}
static void take(int ready) { if (ready) prepare(); }

// --- windows

static int32_t pixels(double points) { return (int32_t)fmax(1, round(points * scale)); }

static void limits(vui_window *w) {
  XSizeHints h = {.flags = PMinSize | PWinGravity, .min_width = pixels(w->min_width), .min_height = pixels(w->min_height),
                  .win_gravity = NorthWestGravity};
  // Without it a window manager may put the window where it likes, which is fine when nobody asked.
  if (of(w)->placed) h.flags |= USPosition;
  x_XSetWMNormalHints(display, of(w)->window, &h);
}
static void title(vui_window *w) {
  x_XChangeProperty(display, of(w)->window, atoms[NET_WM_NAME], atoms[UTF8_STRING], 8, PropModeReplace,
                    (const unsigned char *)w->title, (int)strlen(w->title));
  x_XChangeProperty(display, of(w)->window, XA_WM_NAME, XA_STRING, 8, PropModeReplace, (const unsigned char *)w->title,
                    (int)strlen(w->title));
}
static int has_bar(vui_window *w) { return w->title_bar != 2 && !w->parts && supports(NET_FRAME_EXTENTS); }
// The window manager's bar, until the program has drawn one of its own.
static void parts(vui_window *w) {
  long hints[5] = {2, 0, w->title_bar != 2 && !w->parts, 0, 0};
  x_XChangeProperty(display, of(w)->window, atoms[MOTIF_WM_HINTS], atoms[MOTIF_WM_HINTS], 32, PropModeReplace,
                    (const unsigned char *)hints, 5);
}
static void *surface(vui_window *w) { return &of(w)->handle; }

// Before it shows, a window's states are written on it; after that the window manager is asked.
static void write_states(vui_window *w, int above) {
  Atom all[3];
  int n = 0;
  if (above) all[n++] = atoms[ABOVE];
  if (w->want_max) all[n++] = atoms[MAX_VERT], all[n++] = atoms[MAX_HORZ];
  x_XChangeProperty(display, of(w)->window, atoms[NET_WM_STATE], XA_ATOM, 32, PropModeReplace, (const unsigned char *)all, n);
}
static int top(vui_window *w, int on) {
  if (gone || !supports(ABOVE)) return 0;
  if (of(w)->handle.shown) ask(w, NET_WM_STATE, on, (long)atoms[ABOVE], 0, 1, 0);
  else write_states(w, on);
  return on;
}
static void files(vui_window *w) { vui_x11_drop_changed(w, of(w)->window); }

static int open(vui_window *w) {
  if (gone) return 0;
  int32_t wide = pixels(w->width), high = pixels(w->height);
  int placed = !isnan(w->x) || !isnan(w->y);
  if (isnan(w->x)) w->x = (DisplayWidth(display, screen) - wide) / 2 / scale;
  if (isnan(w->y)) w->y = (DisplayHeight(display, screen) - high) / 2 / scale;
  int x = (int)round(w->x * scale), y = (int)round(w->y * scale);
  XSetWindowAttributes a = {.event_mask = KeyPressMask | KeyReleaseMask | ButtonPressMask | ButtonReleaseMask |
                                          PointerMotionMask | EnterWindowMask | LeaveWindowMask | FocusChangeMask |
                                          StructureNotifyMask | PropertyChangeMask,
                            .bit_gravity = NorthWestGravity}; // the old picture stays put while a new one is drawn
  // A kind of its own for a clear one, for its whole life: the compositor may still come. It can't have its parent's
  // colours and border then.
  XVisualInfo kind = {.visual = CopyFromParent, .depth = CopyFromParent};
  int clear = w->wanted & VUI_WINDOW_CLEAR && vui_x11_see_kind(&kind, &a.colormap);
  Window made = x_XCreateWindow(display, root, x, y, (unsigned)wide, (unsigned)high, 0, kind.depth, InputOutput, kind.visual,
                                CWEventMask | CWBitGravity | (clear ? CWColormap | CWBorderPixel | CWBackPixel : 0), &a);
  if (!made) return 0;
  land *l = w->own = calloc(1, sizeof *l);
  l->window = l->text.window = made;
  l->placed = placed;
  l->wide = wide;
  l->high = high;
  l->handle = (vui_handle){.kind = VUI_HANDLE_X11, .display = display, .window = made};
  w->scale = scale;
  x_XSetWMProtocols(display, made, (Atom[]){atoms[WM_DELETE_WINDOW], atoms[NET_WM_PING]}, 2);
  long pid = getpid();
  x_XChangeProperty(display, made, atoms[NET_WM_PID], XA_CARDINAL, 32, PropModeReplace, (unsigned char *)&pid, 1);
  // Which program it is of (its instance and its class, a zero after each): by it a desktop finds the icon in the .desktop
  // file of that name. The same name as on Wayland.
  char class[2 * NAME_MAX + 2];
  int all = snprintf(class, sizeof class, "%s%c%s", program_invocation_short_name, 0, program_invocation_short_name) + 1;
  if (all <= (int)sizeof class) {
    x_XChangeProperty(display, made, XA_WM_CLASS, XA_STRING, 8, PropModeReplace, (unsigned char *)class, all);
  }
  vui_x11_touch_opened(display, made);
  title(w);
  limits(w);
  parts(w);
  if (clear && vui_x11_sees()) w->flags |= VUI_WINDOW_CLEAR;
  if (w->wanted & VUI_WINDOW_ON_TOP && top(w, 1)) w->flags |= VUI_WINDOW_ON_TOP;
  // So that its place is right before anybody sees it.
  if (placed && w->title_bar != 2 && supports(NET_REQUEST_FRAME_EXTENTS)) ask(w, NET_REQUEST_FRAME_EXTENTS, 0, 0, 0, 0, 0);
  return 1;
}
static void close_window(vui_window *w) {
  vui_x11_touch_closed(w);
  vui_bar_closed(w);
  vui_x11_text_closed(w);
  vui_x11_drop_closed(w);
  vui_choose_closed(w);
  if (of(w)->cursor) x_XFreeCursor(display, of(w)->cursor);
  x_XDestroyWindow(display, of(w)->window);
  x_XFlush(display);
  free(of(w));
}
static void show(vui_window *w, int visible) {
  land *l = of(w);
  if (visible && !l->handle.shown) write_states(w, w->flags & VUI_WINDOW_ON_TOP ? 1 : 0);
  l->handle.shown = visible && !gone;
  if (visible) {
    x_XMapRaised(display, l->window);
  } else {
    l->wants_keyboard = 0;
    x_XWithdrawWindow(display, l->window, screen);
  }
  x_XFlush(display);
}
static void size(vui_window *w, double width, double height) {
  int32_t wide = pixels(width), high = pixels(height);
  if (of(w)->mapped && w->full) return;
  unsigned long request = x_XNextRequest(display);
  x_XResizeWindow(display, of(w)->window, (unsigned)wide, (unsigned)high);
  if (of(w)->mapped) return; // the window manager has a word in it: it is told
  of(w)->sized = request;
  of(w)->wide = wide;
  of(w)->high = high;
  vui_told_size(w, wide / scale, high / scale, scale);
}
static void place(vui_window *w, double x, double y) {
  unsigned long request = x_XNextRequest(display);
  x_XMoveWindow(display, of(w)->window, (int)round(x * scale), (int)round(y * scale));
  if (of(w)->mapped) return;
  of(w)->moved = request;
  vui_told_place(w, x, y);
}

static void not_full(vui_window *w, int32_t on) {
  if (w->changing && w->want_full == on && !of(w)->turning) vui_told_full(w, w->full);
}
static void full(vui_window *w, int on) {
  land *l = of(w);
  if (supports(FULLSCREEN)) {
    ask(w, NET_WM_STATE, on, (long)atoms[FULLSCREEN], 0, 1, 0);
    vui_after(2, w, not_full, on);
    return;
  }
  if (on) {
    l->back_x = w->x, l->back_y = w->y, l->back_wide = l->wide, l->back_high = l->high;
    x_XMoveResizeWindow(display, l->window, 0, 0, (unsigned)DisplayWidth(display, screen),
                        (unsigned)DisplayHeight(display, screen));
  } else {
    x_XMoveResizeWindow(display, l->window, (int)round(l->back_x * scale), (int)round(l->back_y * scale),
                        (unsigned)l->back_wide, (unsigned)l->back_high);
  }
  x_XSync(display, False);
  prepare(); // the new size first
  vui_told_full(w, on);
}
// The window manager's to do, which says so by its state: `look_at_state`.
static void minimise(vui_window *w) {
  x_XIconifyWindow(display, of(w)->window, screen);
  x_XFlush(display);
}
static void maximise(vui_window *w, int on) {
  ask(w, NET_WM_STATE, on, (long)atoms[MAX_VERT], (long)atoms[MAX_HORZ], 1, 0);
}
static void drag(vui_window *w) {
  Window over_root, child;
  int x, y, in_x, in_y;
  unsigned mask;
  if (!vui_x11_touch_at(w, &x, &y) &&
      !x_XQueryPointer(display, root, &over_root, &child, &x, &y, &in_x, &in_y, &mask)) return;
  x_XUngrabPointer(display, CurrentTime); // the press's own grab, which the window manager needs
  ask(w, NET_WM_MOVERESIZE, x, y, 8 /* move */, Button1, 1);
}

static void cursor(vui_window *w) {
  land *l = of(w);
  static const struct { const char *css; unsigned font; } shapes[] = {
      {"pointer", 60}, {"text", 152}, {"crosshair", 34}, {"grab", 60}, {"grabbing", 52}, {"ew-resize", 108},
      {"ns-resize", 116}, {"nwse-resize", 14}, {"nesw-resize", 12}, {"not-allowed", 0}, {"copy", 68}};
  Cursor was = l->cursor;
  if (w->locked) {
    if (!unseen) {
      static const char none[1] = {0};
      Pixmap empty = x_XCreateBitmapFromData(display, l->window, none, 1, 1);
      XColor black = {0};
      unseen = x_XCreatePixmapCursor(display, empty, empty, &black, &black, 0, 0);
      x_XFreePixmap(display, empty);
    }
    x_XDefineCursor(display, l->window, unseen);
    return;
  }
  l->cursor = x_XcursorLibraryLoadCursor ? x_XcursorLibraryLoadCursor(display, w->cursor) : 0;
  for (size_t i = 0; !l->cursor && i < sizeof shapes / sizeof *shapes; i++) {
    if (!strcmp(shapes[i].css, w->cursor)) l->cursor = x_XCreateFontCursor(display, shapes[i].font);
  }
  x_XDefineCursor(display, l->window, l->cursor); // 0: the parent's, the arrow
  if (was) x_XFreeCursor(display, was);
}
static void lock(vui_window *w, int on) {
  source.known = 0; // where it was before is no movement
  if (raw_events) {
    unsigned char bits[XIMaskLen(XI_RawMotion)] = {0};
    if (on) XISetMask(bits, XI_RawMotion);
    XIEventMask m = {.deviceid = XIAllMasterDevices, .mask_len = sizeof bits, .mask = bits};
    x_XISelectEvents(display, root, &m, 1);
  }
  cursor(w);
  if (on) {
    x_XWarpPointer(display, None, of(w)->window, 0, 0, 0, 0, of(w)->wide / 2, of(w)->high / 2);
    x_XGrabPointer(display, of(w)->window, True, ButtonPressMask | ButtonReleaseMask | PointerMotionMask, GrabModeAsync,
                   GrabModeAsync, of(w)->window, unseen, CurrentTime);
  } else {
    x_XUngrabPointer(display, CurrentTime);
    x_XWarpPointer(display, None, of(w)->window, 0, 0, 0, 0, (int)round(w->pointer_x * scale),
                   (int)round(w->pointer_y * scale));
  }
  x_XFlush(display);
}

// By the clock, at the speed of the fastest screen it shows on.
static double interval_of(vui_window *w) {
  const land *l = of(w);
  // Its place is the frame's.
  return vui_x11_interval((int)round(w->x * scale) + l->left, (int)round(w->y * scale) + l->top, l->wide, l->high);
}
static void framed(vui_window *w, int32_t n) {
  (void)n;
  double interval = interval_of(w);
  vui_told_frame(w, vui_now() + interval, interval);
}
static void frame(vui_window *w) {
  double interval = interval_of(w);
  if (of(w)->mapped) vui_after(interval - fmod(vui_now(), interval), w, framed, 0);
}

static int choose(vui_window *w, int32_t flags, const char *title, const char *from) {
  char name[32];
  snprintf(name, sizeof name, "x11:%lx", of(w)->window);
  return vui_choose_over(w, flags, title, from, name);
}

const linux_system vui_x11 = {
    .windows = {.open = open, .close = close_window, .show = show, .focus = take_keyboard, .minimise = minimise, .title = title, .size = size,
                .limits = limits, .place = place, .full = full, .drag = drag, .cursor = cursor, .frame = frame,
                .lock = lock, .surface = surface, .has_bar = has_bar, .maximise = maximise, .screens = screens,
                .parts = parts, .top = top,
                .solid = solid, .files = files,
                .text = vui_x11_text, .set_clipboard = vui_x11_clip_set, .ask_clipboard = vui_x11_clip_ask,
                .clipboard_over = vui_x11_clip_over, .choose = choose},
    .start = start, .fd = file, .prepare = prepare, .read = take};
