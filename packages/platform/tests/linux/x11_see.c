// platform (internal): native/linux/x11_see.c and the window's place above others, on an X server of the test's own (Xvfb),
// with another program that says it is the compositor and the window manager. linux.test.velt builds and runs it with the
// rest of native/common and native/linux.
#define _GNU_SOURCE
#include "../../native/linux/x11_see.c"

#include "server.h"

#include "other.h"

// How many times the windows heard that the ground came or went.
static int changes(void) {
  int n = 0;
  settle();
  for (vui_event e; (e = vui_next_event()).kind;) n += e.kind == VUI_WINDOW_FLAGS;
  return n;
}
static int depth_of(vui_window *w) {
  XWindowAttributes a = {0};
  settle();
  o_XGetWindowAttributes(other, window_in(w), &a);
  return a.depth;
}
// The pointer goes there, for real; what the windows hear of it.
static void go(int x, int y) {
  o_XWarpPointer(other, None, desk, 0, 0, 0, 0, x, y);
  settle();
}
static vui_window *above;
static char where[256];
static void look(void) {
  where[0] = 0;
  for (vui_event e; (e = vui_next_event()).kind;) {
    size_t n = strlen(where);
    const char *who = e.window == above ? "above" : "below";
    if (e.kind == VUI_MOUSE_MOVE) snprintf(where + n, sizeof where - n, "%s %g,%g; ", who, e.x, e.y);
    if (e.kind == VUI_MOUSE_LEAVE) snprintf(where + n, sizeof where - n, "%s left; ", who);
  }
}
#define WHERE(what) (look(), strcmp(where, what) ? (void)(wrong = 1, printf("line %d: %s\n     not %s\n", __LINE__, where, what)) : (void)0)
static int states(vui_window *w, Atom *first) {
  Atom type;
  int format;
  unsigned long n = 0, rest;
  unsigned char *data = NULL;
  settle();
  o_XGetWindowProperty(other, window_in(w), named("_NET_WM_STATE"), 0, 9, False, XA_ATOM, &type, &format, &n, &rest, &data);
  *first = n ? *(Atom *)(void *)data : None;
  if (data) o_XFree(data);
  return (int)n;
}
static int asked_above(void) { // 0, 1 as it was asked; -1: it wasn't
  int is = -1;
  settle();
  while (o_XPending(other)) {
    XEvent e;
    o_XNextEvent(other, &e);
    if (e.type == ClientMessage && e.xclient.message_type == named("_NET_WM_STATE") &&
        (Atom)e.xclient.data.l[1] == named("_NET_WM_STATE_ABOVE")) is = (int)e.xclient.data.l[0];
  }
  return is;
}

int main(void) {
  alarm(60);
  start_xvfb();
  vui_begin();
  vui_window *below = vui_window_open("below", 100, 100, 200, 100, 2, 0);
  vui_window *w = vui_window_open("above", 100, 100, 200, 100, 2, VUI_WINDOW_CLEAR | VUI_WINDOW_ON_TOP);
  if (!below || !w) return puts("no window"), 1;
  start_other(w);
  vui_window_set_visible(below, 1);
  vui_window_set_visible(w, 1);
  HOLDS(depth_of(w) == 32 && depth_of(below) == 24);

  // Clear only while a compositor runs; the other window hears nothing of it.
  HOLDS(!vui_window_flags(w) && !changes());
  Atom held = named("_NET_WM_CM_S0");
  o_XSetSelectionOwner(other, held, their, CurrentTime);
  HOLDS(changes() == 1 && vui_window_flags(w) == VUI_WINDOW_CLEAR && !vui_window_flags(below));
  vui_window *second = vui_window_open("", 0, 0, 10, 10, 2, VUI_WINDOW_CLEAR);
  HOLDS(vui_window_flags(second) == VUI_WINDOW_CLEAR);
  vui_window_close(second);
  o_XSetSelectionOwner(other, held, None, CurrentTime);
  HOLDS(changes() == 1 && !vui_window_flags(w));
  o_XSetSelectionOwner(other, held, their, CurrentTime);
  HOLDS(changes() == 1);
  o_XDestroyWindow(other, their); // it ended
  HOLDS(changes() == 1 && !vui_window_flags(w));
  their = o_XCreateSimpleWindow(other, desk, 0, 0, 1, 1, 0, 0, 0);

  // Beside the solid parts the pointer is the window's behind.
  above = w;
  go(110, 110);
  WHERE("above 10,10; ");
  vui_window_set_solid(w, (double[]){0, 0, 50, 100, 50, 50, 20.4, 20}, 2);
  go(120, 110);
  WHERE("above 20,10; ");
  go(160, 110);
  WHERE("above left; below 60,10; ");
  go(169, 165);
  WHERE("below left; above 69,65; ");
  go(170, 165);
  WHERE("above left; below 70,65; ");
  vui_window_set_solid(w, NULL, -1); // all of it: it is there under a pointer that stands still
  settle();
  WHERE("below left; above 70,65; ");
  vui_window_set_solid(w, NULL, 0); // none
  settle();
  WHERE("above left; below 70,65; ");
  vui_window_set_solid(w, NULL, -1);
  settle();
  look();

  // Set before it shows, they are said again once it does: a window manager listens only from then on.
  vui_window_set_visible(w, 0);
  vui_window_set_solid(w, (double[]){0, 0, 50, 100}, 1);
  settle();
  int major = 2, minor = 0;
  x_XFixesQueryVersion(other, &major, &minor);
  x_XFixesSetWindowShapeRegion(other, window_in(w), SHAPE_INPUT, 0, 0, None); // as if nobody had heard of them
  settle();
  vui_window_set_visible(w, 1);
  settle();
  settle();
  look();
  go(120, 110);
  WHERE("below left; above 20,10; ");
  go(170, 110);
  WHERE("above left; below 70,10; ");
  vui_window_set_solid(w, NULL, -1);
  settle();
  look();

  // Without a window manager nobody keeps it above.
  HOLDS(!vui_window_set_on_top(w, 1) && !vui_window_flags(w));
  Atom can[] = {named("_NET_WM_STATE_ABOVE")}, first;
  o_XChangeProperty(other, desk, named("_NET_SUPPORTING_WM_CHECK"), XA_WINDOW, 32, PropModeReplace, (unsigned char *)&their, 1);
  o_XChangeProperty(other, desk, named("_NET_SUPPORTED"), XA_ATOM, 32, PropModeReplace, (unsigned char *)can, 1);
  o_XSelectInput(other, desk, SubstructureNotifyMask);
  settle();
  asked_above();
  HOLDS(vui_window_set_on_top(w, 1) == 1 && vui_window_flags(w) == VUI_WINDOW_ON_TOP && asked_above() == 1);
  HOLDS(vui_window_set_on_top(w, 0) == 0 && !vui_window_flags(w) && asked_above() == 0);
  // Before it shows it is written on it; hidden, its states are taken away by the window manager, and come back with it.
  vui_window *top = vui_window_open("", 0, 0, 10, 10, 2, VUI_WINDOW_ON_TOP);
  HOLDS(vui_window_flags(top) == VUI_WINDOW_ON_TOP && states(top, &first) == 1 && first == can[0]);
  vui_window_set_visible(top, 1);
  settle();
  vui_window_set_visible(top, 0);
  settle();
  o_XDeleteProperty(other, window_in(top), named("_NET_WM_STATE"));
  settle();
  HOLDS(vui_window_flags(top) == VUI_WINDOW_ON_TOP);
  vui_window_set_visible(top, 1);
  HOLDS(states(top, &first) == 1 && first == can[0]);
  // The user takes it back by the window manager's own menu.
  o_XDeleteProperty(other, window_in(top), named("_NET_WM_STATE"));
  settle();
  HOLDS(!vui_window_flags(top) && !changes());

  // Minimised by the window manager, which hears of it and says when it is so; shown by the program it is back.
  while (o_XPending(other)) {
    XEvent e;
    o_XNextEvent(other, &e);
  }
  vui_window_minimise(below);
  settle();
  int asked = 0;
  while (o_XPending(other)) {
    XEvent e;
    o_XNextEvent(other, &e);
    asked += e.type == ClientMessage && e.xclient.message_type == named("WM_CHANGE_STATE") &&
             e.xclient.window == window_in(below) && e.xclient.data.l[0] == 3 /* iconic */;
  }
  HOLDS(asked == 1 && vui_window_visible(below)); // not yet
  Atom hidden = named("_NET_WM_STATE_HIDDEN");
  o_XChangeProperty(other, window_in(below), named("_NET_WM_STATE"), XA_ATOM, 32, PropModeReplace, (unsigned char *)&hidden, 1);
  settle();
  HOLDS(!vui_window_visible(below));
  vui_window_set_visible(below, 1);
  HOLDS(vui_window_visible(below));
  o_XDeleteProperty(other, window_in(below), named("_NET_WM_STATE"));
  settle();
  HOLDS(vui_window_visible(below));

  vui_window_close(top);
  vui_window_close(w);
  vui_window_close(below);
  vui_end();
  return wrong;
}
