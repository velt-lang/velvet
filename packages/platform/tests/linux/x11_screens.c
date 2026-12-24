// platform (internal): which screen is the main one on X11, with RandR played: an X server for tests has one screen.
// linux.test.velt builds and runs it with the rest of native/common and native/linux.
#include <stdio.h>
#include "../../native/linux/x11_screens.c"

static int wrong;
#define HOLDS(what) ((what) ? (void)0 : (void)(wrong = 1, printf("line %d: not %s\n", __LINE__, #what)))

// Three: one that is off, one in the middle, and one at its left.
static XRRCrtcInfo is[] = {{.width = 0}, {.x = 1920, .width = 2560, .height = 1440, .mode = 1}, {.width = 1920, .height = 1080, .mode = 1}};
static RRCrtc crtcs[] = {10, 11, 12};
static XRRScreenResources played = {.ncrtc = 3, .crtcs = crtcs};
static XRROutputInfo output;
static XRRScreenResources *all_of(Display *d, Window r) { return (void)d, (void)r, &played; }
static void no_all(XRRScreenResources *all) { (void)all; }
static XRRCrtcInfo *info(Display *d, XRRScreenResources *all, RRCrtc which) { return (void)d, (void)all, &is[which - 10]; }
static void no_info(XRRCrtcInfo *c) { (void)c; }
static RROutput primary(Display *d, Window r) { return (void)d, (void)r, output.crtc ? 5 : 0; }
static XRROutputInfo *output_is(Display *d, XRRScreenResources *all, RROutput o) { return (void)d, (void)all, (void)o, &output; }
static void no_output(XRROutputInfo *o) { (void)o; }

int main(void) {
  x_XRRGetScreenResourcesCurrent = all_of;
  x_XRRFreeScreenResources = no_all;
  x_XRRGetCrtcInfo = info;
  x_XRRFreeCrtcInfo = no_info;
  x_XRRGetOutputPrimary = primary;
  x_XRRGetOutputInfo = output_is;
  x_XRRFreeOutputInfo = no_output;
  const long area[4] = {0, 30, 4480, 1410};
  vui_screen s[2];
  look();
  HOLDS(vui_x11_screens(s, 2, area) == 2);
  HOLDS(s[0].x == 1920 && s[0].y == 30 && s[0].width == 2560 && s[0].height == 1410);
  output.crtc = 12;
  look();
  HOLDS(vui_x11_screens(s, 1, area) == 2);
  HOLDS(s[0].x == 0 && s[0].y == 30 && s[0].width == 1920 && s[0].height == 1050);
  HOLDS(vui_x11_interval(0, 0, 10, 10) == 1 / 60.0);
  return wrong;
}
