// platform (internal): what X11 says late of a window's size and place. On an X server of the test's own (Xvfb), first
// without a window manager, then with one: the test, as a program of its own to the server, that asks and is asked.
#define _GNU_SOURCE
#include "../../native/linux/x11.c"

#include "server.h"

// The last size and the places a window told since: before or after it heard what the server has for it.
static void are(int line, int hears, const char *what) {
  char all[512] = "";
  if (hears) x_XSync(display, False), prepare();
  for (vui_event e; (e = vui_next_event()).kind;) {
    size_t n = strlen(all);
    if (e.kind == VUI_RESIZE) snprintf(all + n, sizeof all - n, "%gx%g; ", e.x, e.y);
    if (e.kind == VUI_MOVE) snprintf(all + n, sizeof all - n, "at %g,%g; ", e.x, e.y);
  }
  if (strcmp(all, what)) wrong = 1, printf("line %d: told  %s\n          not  %s\n", line, all, what);
}
#define AT_ONCE(what) are(__LINE__, 0, what)
#define LATER(what) are(__LINE__, 1, what)

static Display *manager;
// Its own word, which is all a program hears when it gets nothing of what it asked for.
static void says(vui_window *w, int x, int y, int wide, int high) {
  Window it = of(w)->window;
  XEvent e = {.xconfigure = {.type = ConfigureNotify, .display = manager, .event = it, .window = it,
                             .x = x, .y = y, .width = wide, .height = high}};
  x_XSendEvent(manager, it, False, StructureNotifyMask, &e);
  x_XSync(manager, False);
}
// What a window asked it for. The program makes no request here, so that the answer is to its last one.
static XConfigureRequestEvent asked(void) {
  XEvent e = {0};
  x_XFlush(display);
  do x_XNextEvent(manager, &e); while (e.type != ConfigureRequest);
  return e.xconfigurerequest;
}

// It is through with all that it was asked so far: else the next `asked` is given an old wish, and its answer may be at the
// server before the program's new one, which is right to pass it over.
static void is_done(void) {
  XEvent e;
  x_XSync(manager, False);
  while (x_XPending(manager)) x_XNextEvent(manager, &e);
}

int main(void) {
  start_xvfb();
  vui_begin();
  vui_window *w = vui_window_open("late", 100, 100, 200, 100, 0, 0);
  if (!w || !(manager = x_XOpenDisplay(NULL))) return puts("no window"), 1;
  AT_ONCE("200x100; ");
  LATER("");

  // Each size counts at once; the server's word of the first one comes after the second.
  vui_window_set_size(w, 250, 400);
  vui_window_set_size(w, 260, 400);
  AT_ONCE("260x400; ");
  LATER("");
  HOLDS(vui_window_width(w) == 260 && of(w)->wide == 260);

  // The place as well: shown, and moved before the program hears that it is.
  vui_window_set_visible(w, 1);
  x_XSync(display, False);
  says(w, 5, 5, 260, 400);
  vui_window_set_position(w, 50, 60);
  AT_ONCE("at 50,60; ");
  LATER("");
  // What is said after it counts.
  says(w, 70, 80, 270, 410);
  LATER("270x410; at 70,80; ");
  vui_window_set_visible(w, 0);
  LATER("");

  // A window manager gives another size than was asked for, and is believed.
  x_XSelectInput(manager, root, SubstructureRedirectMask | SubstructureNotifyMask);
  x_XSync(manager, False);
  vui_window_set_size(w, 300, 200);
  AT_ONCE("300x200; ");
  XConfigureRequestEvent wish = asked();
  HOLDS(wish.width == 300 && wish.height == 200);
  x_XResizeWindow(manager, wish.window, 320, 240);
  x_XSync(manager, False);
  LATER("320x240; ");
  // It gives nothing, and says so itself.
  vui_window_set_size(w, 500, 500);
  AT_ONCE("500x500; ");
  asked();
  says(w, 70, 80, 320, 240);
  LATER("320x240; ");
  // It takes its time, and the program has asked for other things since.
  vui_window_set_size(w, 400, 300);
  AT_ONCE("400x300; ");
  LATER("");
  vui_window_set_title(w, "later");
  asked();
  says(w, 70, 80, 320, 240);
  LATER("320x240; ");

  // Another place than was asked for, before the program hears that its window is shown.
  vui_window_set_visible(w, 1);
  x_XSync(display, False);
  x_XMapRaised(manager, of(w)->window);
  is_done();
  vui_window_set_position(w, 90, 95);
  AT_ONCE("at 90,95; ");
  asked();
  says(w, 20, 30, 320, 240);
  LATER("at 20,30; ");

  vui_window_close(w);
  vui_end();
  return wrong;
}
