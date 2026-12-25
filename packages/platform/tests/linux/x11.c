// platform (internal): native/linux/x11.c on an X server of the test's own (Xvfb), without a window manager.
// linux.test.velt builds and runs it with the rest of native/common and native/linux.
#define _GNU_SOURCE
#include "../../native/linux/x11.c"

#include "server.h"

static void settle_all(void) {
  x_XSync(display, False);
  prepare();
}
static void send(vui_window *w, XEvent e) {
  e.xany.window = of(w)->window;
  x_XSendEvent(display, of(w)->window, False, 0, &e);
  settle_all();
}
static void button(vui_window *w, int type, unsigned n, unsigned state) {
  send(w, (XEvent){.xbutton = {.type = type, .root = root, .x = 10, .y = 20, .button = n, .state = state}});
}
static void motion(vui_window *w, int x, unsigned state) {
  send(w, (XEvent){.xmotion = {.type = MotionNotify, .root = root, .x = x, .y = 20, .state = state}});
}

static void raw(int device, double x, double y, double raw_x, double raw_y) {
  unsigned char both = 3;
  double values[] = {x, y}, measured[] = {raw_x, raw_y};
  on_raw(&(XIRawEvent){.sourceid = device, .valuators = {.mask_len = 1, .mask = &both, .values = values}, .raw_values = measured});
}

static void turn(void *context) {
  (void)context;
  take_told();
  if (strstr(told, "close") || strstr(told, "lost")) vui_stop();
}

int main(void) {
  start_xvfb();
  vui_begin();
  vui_window *w = vui_window_open("one", 0, 0, 200, 100, 0, 0), *other = vui_window_open("two", 0, 0, 200, 100, 0, 0);
  if (!w || !other) return puts("no window"), 1;
  vui_window_set_visible(w, 1);
  settle_all();
  take_told();
  told[0] = 0;

  // Which program it is of, as Wayland is told it.
  XClassHint of_what = {0};
  int (*class_of)(Display *, Window, XClassHint *) = dlsym(dlopen("libX11.so.6", RTLD_NOW | RTLD_LOCAL), "XGetClassHint");
  HOLDS(class_of(display, of(w)->window, &of_what) && !strcmp(of_what.res_name, program_invocation_short_name) &&
        !strcmp(of_what.res_class, program_invocation_short_name));

  // A side button: the server's state has none, and it is held all the same.
  button(w, ButtonPress, 8, 0);
  motion(w, 30, 0);
  TOLD("button 3 down; at 30,20; ");
  button(w, ButtonRelease, 8, 0);
  TOLD("button 3 up; ");
  // Of the left one it says so: this one's release went to somebody else.
  button(w, ButtonPress, 1, 0);
  motion(w, 40, Button1Mask);
  motion(w, 50, 0);
  TOLD("button 0 down; at 40,20; button 0 up; at 50,20; ");

  // A mouse tells how far it went. A tablet tells where it is, 0 to 1000 here on a screen of 800 to 600: the first place
  // is no movement, nor is one from before the lock.
  look_at_source(4); // the server's own for tests
  HOLDS(source.device == 4 && !source.places);
  vui_told_keyboard(w, 1);
  vui_window_lock_pointer(w, 1);
  TOLD("lock 1; ");
  raw(4, 3, -2, 5, -4);
  TOLD("by 3,-2 (5,-4); ");
  source.device = 99, source.places = 1, source.size[0] = source.size[1] = 1000;
  raw(99, 0, 0, 500, 500);
  raw(99, 0, 0, 510, 480);
  TOLD("by 8,-12 (8,-12); ");
  vui_window_lock_pointer(w, 0);
  vui_window_lock_pointer(w, 1);
  raw(99, 0, 0, 100, 100);
  raw(99, 0, 0, 100, 110);
  vui_window_lock_pointer(w, 0);
  TOLD("lock 0; lock 1; by 0,6 (0,6); lock 0; ");
  settle_all(); // the pointer is back where it was
  take_told();
  told[0] = 0;

  // Where the content is on the screen: the frame around it is counted in pixels, the window's place in points.
  land was = *of(w);
  double before = scale, x, y;
  of(w)->left = 6, of(w)->top = 40, scale = 2;
  vui_x11_corner(w, &x, &y);
  HOLDS(x == w->x + 3 && y == w->y + 20);
  *of(w) = was, scale = before;

  // What is printed on a key, by the server's layout.
  char german[64];
  snprintf(german, sizeof german, "setxkbmap -display %s de 2>/dev/null", DisplayString(display));
  if (!system(german)) {
    vui_told_keyboard(w, 1);
    settle_all();
    take_told();
    vui_event e = {0};
    send(w, (XEvent){.xkey = {.type = KeyPress, .display = display, .root = root, .keycode = (unsigned)vui_code_of('Y') + 8,
                              .state = ControlMask, .same_screen = True}});
    while ((e = vui_next_event()).kind && e.kind != VUI_KEY) {}
    HOLDS(e.kind == VUI_KEY && e.a == 'Y' && e.x == 'z' && e.y == 'Z' && (e.c & 15) == 2);
    told[0] = 0;
  }

  // The server goes: each window is told once, and the loop goes on.
  if (x_XSetIOErrorExitHandler) {
    send_to(server, SIGKILL);
    vui_after(5, NULL, stop_loop, 0);
    vui_run(turn, NULL);
    TOLD("lost; lost; ");
    vui_window_set_title(w, "saved");
    vui_window_set_visible(other, 1);
    vui_window_set_full_screen(w, 1);
    vui_window_lock_pointer(w, 1);
    HOLDS(!of(w)->handle.shown && !of(other)->handle.shown);
    HOLDS(!vui_window_open("three", 0, 0, 200, 100, 0, 0));
    prepare();
    take_told();
    HOLDS(!strstr(told, "lost"));
  }
  vui_window_close(other);
  vui_window_close(w);
  vui_end();
  return wrong;
}
