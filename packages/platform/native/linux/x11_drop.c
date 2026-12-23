// Files dragged over a window on X11: Xdnd, as programs agreed on it (version 5). The other program sends messages with
// the place, each is answered with whether the window takes them there, and hands them over as a selection.
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <dlfcn.h>
#include <stdlib.h>
#include <string.h>

#include "linux.h"
#include "x11.h"

#define FUNCTIONS(X) \
  X(XInternAtom) X(XSelectInput) X(XChangeProperty) X(XDeleteProperty) X(XGetWindowProperty) X(XTranslateCoordinates) \
  X(XSendEvent) X(XFree)
#define DEFINE(name) static __typeof__(name) *x_##name;
FUNCTIONS(DEFINE)

static const double PATIENCE = 5; // seconds, for a program that never hands over what it promised
enum { VERSION = 5 };

static Display *display; // NULL: there is no such thing here
static Window root;
static double scale;
enum { AWARE, ENTER, POSITION, STATUS, LEAVE, DROP, FINISHED, TYPES, SELECTION, COPY, URIS, PLACE, ATOMS };
static Atom atoms[ATOMS];

static struct {
  Window source; // 0: nothing is over a window
  vui_window *w;
  double x, y;
  int files, takes, landed;
  int32_t round;
} drag;
static void came(const char *uris);
static struct vui_x11_haul haul = {.done = came};

void vui_x11_drop_start(Display *d, Window r, double s) {
  void *lib = dlopen("libX11.so.6", RTLD_NOW | RTLD_LOCAL);
  int ok = lib != NULL;
#define FIND(name) ok = ok && (*(void **)&x_##name = dlsym(lib, #name)) != NULL;
  FUNCTIONS(FIND)
  if (!ok) return;
  display = d;
  root = r;
  scale = s;
  static const char *const names[ATOMS] = {"XdndAware", "XdndEnter", "XdndPosition", "XdndStatus", "XdndLeave", "XdndDrop",
                                           "XdndFinished", "XdndTypeList", "XdndSelection", "XdndActionCopy",
                                           "text/uri-list", "VELVET_DROP"};
  for (int i = 0; i < ATOMS; i++) atoms[i] = x_XInternAtom(display, names[i], False);
}
// Without the property other programs show that nothing can be let go here.
void vui_x11_drop_changed(vui_window *w, Window window) {
  long version = VERSION;
  if (!display) return;
  if (!w->takes_files) x_XDeleteProperty(display, window, atoms[AWARE]);
  else x_XChangeProperty(display, window, atoms[AWARE], XA_ATOM, 32, PropModeReplace, (unsigned char *)&version, 1);
}

static void say(int what, Window from, long a, long b, long c, long d) {
  XEvent m = {.xclient = {.type = ClientMessage, .window = drag.source, .message_type = atoms[what], .format = 32,
                          .data.l = {(long)from, a, b, c, d}}};
  x_XSendEvent(display, drag.source, False, NoEventMask, &m);
}
static void forget(void) {
  if (drag.source) x_XSelectInput(display, drag.source, NoEventMask);
  vui_x11_haul_stop(&haul);
  drag.source = 0;
  drag.w = NULL;
  drag.files = drag.takes = drag.landed = 0;
  drag.round++;
}
// It is over without files. One that let them go waits for a word.
static void give_up(void) {
  if (!drag.source) return;
  if (drag.w) vui_told_drop(drag.w, VUI_DROP_LEAVE, drag.x, drag.y, NULL);
  if (drag.landed) say(FINISHED, haul.into, 0, None, 0, 0);
  forget();
}
static void late(vui_window *w, int32_t round) {
  (void)w;
  if (round == drag.round) give_up();
}
static void came(const char *uris) {
  char *paths = uris ? vui_paths_of(uris) : NULL;
  int took = vui_told_drop(drag.w, VUI_DROP_FILES, drag.x, drag.y, paths);
  free(paths);
  say(FINISHED, haul.into, took, took ? (long)atoms[COPY] : None, 0, 0);
  forget();
}

static int has_files(const XClientMessageEvent *e) {
  for (int i = 2; i < 5; i++) if ((Atom)e->data.l[i] == atoms[URIS]) return 1;
  if (!(e->data.l[1] & 1)) return 0;
  // It has more kinds than a message holds.
  Atom type;
  int format, found = 0;
  unsigned long n = 0, rest;
  unsigned char *data = NULL;
  if (x_XGetWindowProperty(display, (Window)e->data.l[0], atoms[TYPES], 0, 4096, False, XA_ATOM, &type, &format, &n, &rest,
                           &data)) return 0;
  for (unsigned long i = 0; format == 32 && i < n; i++) found |= ((Atom *)(void *)data)[i] == atoms[URIS];
  if (data) x_XFree(data);
  return found;
}
static void moved(vui_window *w, const XClientMessageEvent *e) {
  Window child;
  int x = 0, y = 0;
  x_XTranslateCoordinates(display, root, e->window, (int16_t)(e->data.l[2] >> 16), (int16_t)e->data.l[2], &x, &y, &child);
  drag.x = x / scale;
  drag.y = y / scale;
  drag.takes = drag.files && vui_told_drop(w, VUI_DROP_OVER, drag.x, drag.y, NULL);
  // 2: every movement is to be told, as there may be a hole at the next place.
  say(STATUS, e->window, drag.takes | 2, 0, 0, drag.takes ? (long)atoms[COPY] : None);
}
int vui_x11_drop_event(vui_window *w, XEvent *e) {
  if (!display) return 0;
  if (e->type == DestroyNotify && drag.source && e->xdestroywindow.window == drag.source) {
    give_up(); // the other program ended
    return 1;
  }
  if (!w) return 0;
  if (drag.landed && drag.w == w && vui_x11_haul_event(&haul, e)) return 1;
  if (e->type != ClientMessage) return 0;
  const XClientMessageEvent *m = &e->xclient;
  Window source = (Window)m->data.l[0];
  if (m->message_type == atoms[ENTER]) {
    give_up(); // one before, which nobody finished
    drag.source = source;
    drag.w = w;
    drag.files = has_files(m);
    x_XSelectInput(display, source, StructureNotifyMask); // it may end without a word
    return 1;
  }
  int its = drag.source && source == drag.source && drag.w == w && !drag.landed;
  if (m->message_type == atoms[POSITION]) {
    if (its) moved(w, m);
    return 1;
  }
  if (m->message_type == atoms[LEAVE]) {
    if (its) give_up();
    return 1;
  }
  if (m->message_type != atoms[DROP]) return 0;
  if (!its) return 1;
  drag.landed = 1;
  haul.into = m->window;
  if (!drag.takes) {
    give_up();
    return 1;
  }
  haul.selection = atoms[SELECTION];
  haul.kind = atoms[URIS];
  haul.place = atoms[PLACE];
  haul.at = (Time)m->data.l[2];
  vui_x11_haul_ask(&haul);
  vui_after(PATIENCE, w, late, drag.round);
  return 1;
}
void vui_x11_drop_closed(vui_window *w) { if (drag.w == w) give_up(); }
