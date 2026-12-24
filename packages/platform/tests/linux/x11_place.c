// platform (internal): where a window is on X11: the screens, the frame, maximised. On an X server of the test's own (Xvfb),
// with the test as the window manager. linux.test.velt builds and runs it with the rest of native/common and native/linux.
#define _GNU_SOURCE
#include "../../native/linux/x11.c"

#include "server.h"

// What a window asks its window manager for.
static char asked[256];
static Status heard(Display *d, Window to, Bool all, long mask, XEvent *e) {
  (void)d; (void)to; (void)all; (void)mask;
  const char *name = e->xclient.message_type == atoms[NET_WM_STATE] ? "_NET_WM_STATE" : e->xclient.message_type == atoms[NET_REQUEST_FRAME_EXTENTS] ? "_NET_REQUEST_FRAME_EXTENTS" : "another";
  snprintf(asked + strlen(asked), sizeof asked - strlen(asked), "%s %ld; ", name, e->xclient.data.l[0]);
  return 1;
}
static void settle_all(void) {
  x_XSync(display, False);
  prepare();
}
// The sizes and places a window told since: "~" before one that isn't its own.
static const char *places(void) {
  static char all[512];
  all[0] = 0;
  settle_all();
  for (vui_event e; (e = vui_next_event()).kind;) {
    size_t n = strlen(all);
    if (e.kind == VUI_RESIZE) snprintf(all + n, sizeof all - n, "%s%gx%g; ", e.a ? "" : "~", e.x, e.y);
    if (e.kind == VUI_MOVE) snprintf(all + n, sizeof all - n, "%sat %g,%g; ", e.a ? "" : "~", e.x, e.y);
    if (e.kind == VUI_MAXIMISED) snprintf(all + n, sizeof all - n, "maximised %d; ", e.a);
  }
  return all;
}
static void are(int line, const char *what) {
  const char *is_so = places();
  if (strcmp(is_so, what)) wrong = 1, printf("line %d: told  %s\n          not  %s\n", line, is_so, what);
}
#define PLACES(what) are(__LINE__, what)

static void set(Window of_it, int atom, Atom type, const unsigned long *all, int n) {
  x_XChangeProperty(display, of_it, atoms[atom], type, 32, PropModeReplace, (const unsigned char *)all, n);
}
static void states(vui_window *w, int n) {
  set(of(w)->window, NET_WM_STATE, XA_ATOM, (unsigned long[]){atoms[MAX_VERT], atoms[MAX_HORZ]}, n);
}
static int screen_is(double x, double y, double wide, double high) {
  vui_screen s = {0};
  return vui_screens(&s, 1) == 1 && s.x == x && s.y == y && s.width == wide && s.height == high && s.point == 1;
}

int main(void) {
  start_xvfb();
  vui_begin();
  HOLDS(vui_screens(NULL, 0) == 1);
  HOLDS(screen_is(0, 0, 800, 600));
  double sides[4] = {9, 9, 9, 9};
  vui_frame_around(0, sides);
  HOLDS(!sides[0] && !sides[1] && !sides[2] && !sides[3]);

  // A window manager comes, with a panel above and one below.
  set(root, NET_SUPPORTING_WM_CHECK, XA_WINDOW, &root, 1);
  set(root, NET_SUPPORTED, XA_ATOM, (unsigned long[]){atoms[NET_REQUEST_FRAME_EXTENTS], atoms[MAX_VERT]}, 2);
  set(root, NET_WORKAREA, XA_CARDINAL, (unsigned long[]){0, 30, 800, 540, 0, 0, 800, 600}, 8);
  HOLDS(screen_is(0, 30, 800, 540));
  double before = scale;
  scale = 2;
  HOLDS(screen_is(0, 15, 400, 270));
  scale = before;
  // One whose rectangle is beside the screen can't be meant for it.
  set(root, NET_WORKAREA, XA_CARDINAL, (unsigned long[]){900, 0, 100, 100}, 4);
  HOLDS(screen_is(0, 0, 800, 600));
  set(root, NET_WORKAREA, XA_CARDINAL, (unsigned long[]){0, 30, 800, 540}, 4);

  // In the lower right corner, as large as its content: with the frame it would hang out. It asks how large that is, and is
  // moved once, before it is seen.
  x_XSendEvent = heard;
  vui_window *w = vui_window_open("one", 600, 470, 200, 100, 0, 0), *bare = vui_window_open("two", 600, 470, 200, 100, 2, 0);
  vui_window *middle = vui_window_open("three", NAN, NAN, 200, 100, 0, 0);
  if (!w || !bare || !middle) return puts("no window"), 1;
  HOLDS(!strcmp(asked, "_NET_REQUEST_FRAME_EXTENTS 0; "));
  places();
  set(of(w)->window, NET_FRAME_EXTENTS, XA_CARDINAL, (unsigned long[]){2, 2, 28, 2}, 4);
  PLACES("at 596,440; ");
  HOLDS(vui_window_x(w) == 596 && vui_window_y(w) == 440);
  set(of(w)->window, NET_FRAME_EXTENTS, XA_CARDINAL, (unsigned long[]){2, 2, 60, 2}, 4);
  PLACES("");
  // Nobody gave this one a place.
  set(of(middle)->window, NET_FRAME_EXTENTS, XA_CARDINAL, (unsigned long[]){2, 2, 400, 2}, 4);
  PLACES("");

  // Maximised before it is shown: written on it, for the window manager to see to.
  vui_window_set_maximised(bare, 1);
  asked[0] = 0;
  vui_window_set_visible(bare, 1);
  PLACES("maximised 1; ");
  HOLDS(!asked[0]);
  x_XMoveResizeWindow(display, of(bare)->window, 0, 30, 800, 540);
  PLACES("~800x540; ~at 0,30; ");
  // The user makes it smaller again; the states go first.
  states(bare, 0);
  x_XMoveResizeWindow(display, of(bare)->window, 600, 470, 200, 100);
  PLACES("maximised 0; 200x100; at 600,470; ");
  // While it is shown the window manager is asked. The size may come before its word: the states are there by then.
  vui_window_set_maximised(bare, 1);
  HOLDS(!strcmp(asked, "_NET_WM_STATE 1; "));
  states(bare, 2);
  x_XMoveResizeWindow(display, of(bare)->window, 0, 30, 800, 540);
  PLACES("maximised 1; ~800x540; ~at 0,30; ");
  asked[0] = 0;
  vui_window_set_maximised(bare, 1); // it is
  HOLDS(!asked[0]);
  // Only as high as the screen isn't maximised.
  states(bare, 1);
  PLACES("maximised 0; ");

  vui_window_close(middle);
  vui_window_close(bare);
  vui_window_close(w);
  vui_end();
  return wrong;
}
