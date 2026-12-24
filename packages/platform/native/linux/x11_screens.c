// How fast the screens are on X11, by RandR. (The frames themselves come by the clock: X11 tells of no refresh without
// the Present extension.)
#include <X11/Xlib.h>
#include <X11/extensions/Xrandr.h>
#include <dlfcn.h>

#include "linux.h"
#include "x11.h"

#define FUNCTIONS(X) \
  X(XRRQueryExtension) X(XRRSelectInput) X(XRRGetScreenResourcesCurrent) X(XRRFreeScreenResources) X(XRRGetCrtcInfo) \
  X(XRRFreeCrtcInfo) X(XRRUpdateConfiguration) X(XRRGetOutputPrimary) X(XRRGetOutputInfo) X(XRRFreeOutputInfo)
#define DEFINE(name) static __typeof__(name) *x_##name;
FUNCTIONS(DEFINE)

static Display *display;
static Window root;
static int events; // the number of RandR's first event
static struct {
  int left, top, right, bottom; // in pixels
  double interval; // 0: it says nothing of it
} screens[16]; // the main one first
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
static RRCrtc main_one(XRRScreenResources *all) {
  RROutput first = all ? x_XRRGetOutputPrimary(display, root) : 0;
  XRROutputInfo *o = first ? x_XRRGetOutputInfo(display, all, first) : NULL;
  RRCrtc is = o ? o->crtc : 0;
  if (o) x_XRRFreeOutputInfo(o);
  return is;
}
static void look(void) {
  count = 0;
  XRRScreenResources *all = x_XRRGetScreenResourcesCurrent(display, root);
  RRCrtc first = main_one(all);
  for (int i = 0; all && i < all->ncrtc && count < 16; i++) {
    XRRCrtcInfo *c = x_XRRGetCrtcInfo(display, all, all->crtcs[i]);
    if (!c) continue;
    if (c->mode && c->width && c->height) {
      screens[count].left = c->x;
      screens[count].top = c->y;
      screens[count].right = c->x + (int)c->width;
      screens[count].bottom = c->y + (int)c->height;
      screens[count].interval = interval_of(all, c->mode);
      if (all->crtcs[i] == first && count) {
        __typeof__(screens[0]) was = screens[0];
        screens[0] = screens[count];
        screens[count] = was;
      }
      count++;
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
    if (!screens[i].interval || left >= screens[i].right || top >= screens[i].bottom || left + wide <= screens[i].left ||
        top + high <= screens[i].top) continue;
    if (screens[i].interval < fastest) fastest = screens[i].interval;
  }
  return fastest < 1 ? fastest : 1 / 60.0;
}

int32_t vui_x11_screens(vui_screen *all, int32_t most, const long area[4]) {
  for (int i = 0; i < count && i < most; i++) {
    // The panels of all screens are counted off one rectangle around them: a screen beside it is taken whole.
    long left = screens[i].left, top = screens[i].top, right = screens[i].right, bottom = screens[i].bottom;
    long l = left > area[0] ? left : area[0], r = right < area[0] + area[2] ? right : area[0] + area[2];
    long t = top > area[1] ? top : area[1], b = bottom < area[1] + area[3] ? bottom : area[1] + area[3];
    if (l < r && t < b) left = l, top = t, right = r, bottom = b;
    all[i] = (vui_screen){(double)left, (double)top, (double)(right - left), (double)(bottom - top), 1};
  }
  return count;
}
