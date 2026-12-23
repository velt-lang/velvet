// platform (internal): native/linux/x11.c on an X server of the test's own (Xvfb), without a window manager.
// linux.test.velt builds and runs it with the rest of native/common and native/linux.
#define _GNU_SOURCE
#include "../../native/linux/x11.c"

#define open open_file
#include <fcntl.h>
#undef open
#include "server.h"

static void start_xvfb(void) {
  int number[2];
  char fd[12], name[16] = ":";
  if (pipe(number)) exit(1);
  snprintf(fd, sizeof fd, "%d", number[1]);
  start_server((char *[]){"Xvfb", "-displayfd", fd, "-screen", "0", "800x600x24", "-nolisten", "tcp", NULL}, number[1]);
  close(number[1]);
  // It writes its number once it takes programs in, and closes the pipe if it can't.
  ssize_t n = read(number[0], name + 1, sizeof name - 2);
  if (n < 2) puts("Xvfb didn't start"), exit(1);
  name[n] = 0; // the end of the line
  close(number[0]);
  setenv("DISPLAY", name, 1);
}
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

static void turn(void *context) {
  (void)context;
  take_told();
  if (strstr(told, "close")) vui_stop();
}

int main(void) {
  start_xvfb();
  vui_begin();
  vui_window *w = vui_window_open("one", 0, 0, 200, 100, 0), *other = vui_window_open("two", 0, 0, 200, 100, 0);
  if (!w || !other) return puts("no window"), 1;
  vui_window_set_visible(w, 1);
  settle_all();
  take_told();
  told[0] = 0;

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

  // The server goes: each window is told once, and the loop goes on.
  if (x_XSetIOErrorExitHandler) {
    kill(server, SIGKILL);
    vui_after(5, NULL, stop_loop, 0);
    vui_run(turn, NULL);
    TOLD("close; close; ");
    vui_window_set_title(w, "saved");
    vui_window_set_visible(other, 1);
    vui_window_set_full_screen(w, 1);
    vui_window_lock_pointer(w, 1);
    HOLDS(!of(w)->handle.shown && !of(other)->handle.shown);
    HOLDS(!vui_window_open("three", 0, 0, 200, 100, 0));
    prepare();
    take_told();
    HOLDS(!strstr(told, "close"));
  }
  vui_window_close(other);
  vui_window_close(w);
  vui_end();
  return wrong;
}
