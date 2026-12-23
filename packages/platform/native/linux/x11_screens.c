// How fast the screens are on X11, by RandR. (The frames themselves come by the clock: X11 tells of no refresh without
// the Present extension.)
#include <X11/Xlib.h>
#include <X11/extensions/Xrandr.h>
#include <dlfcn.h>

#include "linux.h"
#include "x11.h"

#define FUNCTIONS(X) \
  X(XRRQueryExtension) X(XRRSelectInput) X(XRRGetScreenResourcesCurrent) X(XRRFreeScreenResources) X(XRRGetCrtcInfo) \
  X(XRRFreeCrtcInfo) X(XRRUpdateConfiguration)
#define DEFINE(name) static __typeof__(name) *x_##name;
FUNCTIONS(DEFINE)

static Display *display;
static Window root;
static int events; // the number of RandR's first event
static struct {
  int left, top, right, bottom; // in pixels
  double interval;
} screens[16];
static int count;

static double interval_of(const XRRScreenResources *all, RRMode mode) {
  for (int i = 0; i < all->nmode; i++) {
    const XRRModeInfo *m = &all->modes[i];
    if (m->id != mode || !m->dotClock || !m->hTotal || !m->vTotal) continue;
    double lines = m->vTotal * (m->modeFlags & RR_DoubleScan ? 2 : 1) / (m->modeFlags & RR_Interlace ? 2.0 : 1);
    double interval = m->hTotal * lines / (double)m->dotClock;
    return interval > 1 / 1000.0 && interval < 1 / 10.0 ? interval : 0;
  }
  return 0; // a virtual screen says nothing of it
}
static void look(void) {
  count = 0;
  XRRScreenResources *all = x_XRRGetScreenResourcesCurrent(display, root);
  for (int i = 0; all && i < all->ncrtc && count < 16; i++) {
    XRRCrtcInfo *c = x_XRRGetCrtcInfo(display, all, all->crtcs[i]);
    if (!c) continue;
    double interval = c->mode ? interval_of(all, c->mode) : 0;
    if (interval) {
      screens[count].left = c->x;
      screens[count].top = c->y;
      screens[count].right = c->x + (int)c->width;
      screens[count].bottom = c->y + (int)c->height;
      screens[count++].interval = interval;
    }
    x_XRRFreeCrtcInfo(c);
  }
  if (all) x_XRRFreeScreenResources(all);
}

void vui_x11_screens_start(Display *d, Window r) {
  void *lib = dlopen("libXrandr.so.2", RTLD_NOW | RTLD_LOCAL);
  int ok = lib != NULL, error;
#define FIND(name) ok = ok && (*(void **)&x_##name = dlsym(lib, #name)) != NULL;
  FUNCTIONS(FIND)
  if (!ok || !x_XRRQueryExtension(d, &events, &error)) return;
  display = d;
  root = r;
  x_XRRSelectInput(display, root, RRScreenChangeNotifyMask | RRCrtcChangeNotifyMask);
  look();
}
int vui_x11_screens_event(XEvent *e) {
  if (!display || (e->type != events + RRScreenChangeNotify && e->type != events + RRNotify)) return 0;
  x_XRRUpdateConfiguration(e);
  look();
  return 1;
}
double vui_x11_interval(int left, int top, int wide, int high) {
  double fastest = 1;
  for (int i = 0; i < count; i++) {
    if (left >= screens[i].right || top >= screens[i].bottom || left + wide <= screens[i].left ||
        top + high <= screens[i].top) continue;
    if (screens[i].interval < fastest) fastest = screens[i].interval;
  }
  return fastest < 1 ? fastest : 1 / 60.0;
}
