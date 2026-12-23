// See-through windows on X11: the kind of surface that has an alpha, the program that lays windows over each other by it
// (the compositor, which comes and goes as it likes), and the parts that take the pointer.
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/Xfixes.h>
#include <dlfcn.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "linux.h"
#include "x11.h"

#define X11_FUNCTIONS(X) X(XInternAtom) X(XGetSelectionOwner) X(XMatchVisualInfo) X(XCreateColormap)
#define FIXES_FUNCTIONS(X) \
  X(XFixesQueryExtension) X(XFixesQueryVersion) X(XFixesSelectSelectionInput) X(XFixesCreateRegion) \
  X(XFixesDestroyRegion) X(XFixesSetWindowShapeRegion)
#define DEFINE(name) static __typeof__(name) *x_##name;
X11_FUNCTIONS(DEFINE)
FIXES_FUNCTIONS(DEFINE)

static Display *display;
static Atom compositor; // the selection that it holds while it runs
static XVisualInfo kind;
static Colormap colours; // of that kind; 0: there is none with an alpha
static int event_base;   // XFixes'; 0: there is none, or an old one
enum { SHAPE_INPUT = 2 }; // <X11/extensions/shape.h>

void vui_x11_see_start(Display *d, Window root, int screen) {
  void *lib = dlopen("libX11.so.6", RTLD_NOW | RTLD_LOCAL);
  int ok = lib != NULL, error, major = 2, minor = 0;
#define FIND(name) ok = ok && (*(void **)&x_##name = dlsym(lib, #name)) != NULL;
  X11_FUNCTIONS(FIND)
  if (!ok) return;
  display = d;
  char name[32];
  snprintf(name, sizeof name, "_NET_WM_CM_S%d", screen);
  compositor = x_XInternAtom(display, name, False);
  if (x_XMatchVisualInfo(display, screen, 32, TrueColor, &kind)) {
    colours = x_XCreateColormap(display, root, kind.visual, AllocNone);
  }
  lib = dlopen("libXfixes.so.3", RTLD_NOW | RTLD_LOCAL);
  ok = lib != NULL;
  FIXES_FUNCTIONS(FIND)
  // (The server takes the later requests only from who asked for its version.)
  if (!ok || !x_XFixesQueryExtension(display, &event_base, &error) || !x_XFixesQueryVersion(display, &major, &minor) ||
      major < 2) {
    event_base = 0;
    return;
  }
  x_XFixesSelectSelectionInput(display, root, compositor, XFixesSetSelectionOwnerNotifyMask |
                               XFixesSelectionWindowDestroyNotifyMask | XFixesSelectionClientCloseNotifyMask);
}
// Without a compositor what is clear would be black.
int vui_x11_sees(void) { return colours && x_XGetSelectionOwner(display, compositor) != None; }
int vui_x11_see_kind(XVisualInfo *is, Colormap *its) {
  *is = kind;
  *its = colours;
  return colours != 0;
}
int vui_x11_see_event(const XEvent *e) {
  if (!event_base || e->type != event_base + XFixesSelectionNotify) return 0;
  int sees = vui_x11_sees();
  for (vui_window *w = vui_windows; w; w = w->next) {
    if (w->on != &vui_x11.windows || !(w->wanted & VUI_WINDOW_CLEAR)) continue;
    vui_told_flags(w, sees ? w->flags | VUI_WINDOW_CLEAR : w->flags & ~VUI_WINDOW_CLEAR);
  }
  return 1;
}

static int16_t within(double pixels) { return (int16_t)fmin(fmax(round(pixels), 0), INT16_MAX); }
void vui_x11_solid(vui_window *w, Window window, double scale) {
  if (!event_base || !colours) return;
  XserverRegion region = None; // all of it
  if (w->solids >= 0) {
    XRectangle *parts = malloc((size_t)(w->solids + 1) * sizeof *parts);
    for (int32_t i = 0; i < w->solids; i++) {
      // Its edges, and not its size, to whole pixels: parts that meet leave no gap.
      const double *p = w->solid + 4 * i;
      int16_t left = within(p[0] * scale), top = within(p[1] * scale);
      int16_t right = within((p[0] + p[2]) * scale), bottom = within((p[1] + p[3]) * scale);
      parts[i] = (XRectangle){left, top, (unsigned short)(right > left ? right - left : 0),
                              (unsigned short)(bottom > top ? bottom - top : 0)};
    }
    region = x_XFixesCreateRegion(display, parts, w->solids);
    free(parts);
  }
  x_XFixesSetWindowShapeRegion(display, window, SHAPE_INPUT, 0, 0, region);
  if (region) x_XFixesDestroyRegion(display, region);
}
