// platform (internal): what x11_drop.c and x11_see.c beside this share: another program on the X server, played by a second
// connection to it.
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <dlfcn.h>

#define OTHER_FUNCTIONS(X) \
  X(XOpenDisplay) X(XCloseDisplay) X(XInternAtom) X(XCreateSimpleWindow) X(XDestroyWindow) X(XSetSelectionOwner) \
  X(XChangeProperty) X(XGetWindowProperty) X(XDeleteProperty) X(XSendEvent) X(XPending) X(XNextEvent) X(XSelectInput) \
  X(XSync) X(XFree) X(XWarpPointer) X(XGetWindowAttributes)
#define DEFINE_OTHER(name) static __typeof__(name) *o_##name;
OTHER_FUNCTIONS(DEFINE_OTHER)

static Display *other, *ours;
static Window desk, their;
static Atom named(const char *name) { return o_XInternAtom(other, name, False); }
static void start_other(vui_window *w) {
  void *lib = dlopen("libX11.so.6", RTLD_NOW);
#define FIND_OTHER(name) *(void **)&o_##name = dlsym(lib, #name);
  OTHER_FUNCTIONS(FIND_OTHER)
  other = o_XOpenDisplay(NULL);
  if (!other) puts("no second connection"), exit(1);
  desk = DefaultRootWindow(other);
  their = o_XCreateSimpleWindow(other, desk, 0, 0, 1, 1, 0, 0, 0);
  ours = ((vui_handle *)vui_window_surface(w))->display;
}
// All that either said until now has come to the other. (An answer is an answer of the next time.)
static void settle(void) {
  o_XSync(other, False);
  o_XSync(ours, False);
  vui_x11.prepare();
  o_XSync(ours, False);
  o_XSync(other, False);
}
static Window window_in(vui_window *w) { return (Window)((vui_handle *)vui_window_surface(w))->window; }
