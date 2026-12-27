// platform (internal): what x11.c and wayland.c beside this share: a server of the test's own, that nobody sees and that
// goes with the test, and what the program was told.
// (x11.c and wayland.c have a function `open` of their own.)
#define open open_file
#include <fcntl.h>
#undef open
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/wait.h>
#include <unistd.h>

#include "forked.h"

enum { LEFT_OUT = 77 }; // this machine has no such server: linux.test.velt says so
static pid_t server;
static void end_server(void) {
  if (server > 0) send_to(server, SIGTERM), waitpid(server, NULL, 0);
  server = 0;
}
// Starts it, silent, with `keep` open for it (-1: nothing). It ends the test when it isn't installed.
static void start_server(char *const words[], int keep) {
  int missing[2];
  if (pipe2(missing, O_CLOEXEC)) exit(1); // closed by the start itself
  server = forked();
  if (!server) {
    prctl(PR_SET_PDEATHSIG, SIGTERM);
    close(missing[0]);
    if (!freopen("/dev/null", "w", stdout) || !freopen("/dev/null", "w", stderr)) _exit(1);
    for (int fd = 3; fd < 64; fd++) if (fd != keep && fd != missing[1]) close(fd);
    execvp(words[0], words);
    if (write(missing[1], "x", 1) != 1) _exit(2);
    _exit(1);
  }
  close(missing[1]);
  char none;
  ssize_t n = read(missing[0], &none, 1);
  close(missing[0]);
  if (n == 1) waitpid(server, NULL, 0), exit(LEFT_OUT);
  atexit(end_server);
}

// Xvfb, a screen that nobody sees; the program finds it by $DISPLAY.
__attribute__((unused)) static void start_xvfb(void) {
  int number[2];
  char fd[12], name[16] = ":";
  if (pipe(number)) exit(1);
  snprintf(fd, sizeof fd, "%d", number[1]);
  start_server((char *[]){"Xvfb", "-displayfd", fd, "-screen", "0", "800x600x24", "-noreset", "-nolisten", "tcp", NULL}, number[1]);
  close(number[1]);
  // It writes its number once it takes programs in, and closes the pipe if it can't. The line's end comes by itself: who
  // reads once may get a part of the number, which is another server's.
  size_t n = 1;
  while (n < sizeof name - 1 && read(number[0], name + n, 1) == 1 && name[n] != '\n') n++;
  if (n < 2 || name[n] != '\n') puts("Xvfb didn't start"), exit(1);
  name[n] = 0;
  close(number[0]);
  setenv("DISPLAY", name, 1);
}

static int wrong;
static char told[2048];
static void take_told(void) {
  for (vui_event e; (e = vui_next_event()).kind;) {
    size_t n = strlen(told), room = sizeof told - n;
    char *to = told + n;
    if (e.kind == VUI_CLOSE) snprintf(to, room, e.a ? "lost; " : "close; ");
    if (e.kind == VUI_MOUSE_BUTTON) snprintf(to, room, "button %d %s; ", e.a, e.b ? "down" : "up");
    if (e.kind == VUI_MOUSE_MOVE) snprintf(to, room, "at %g,%g; ", e.x, e.y);
    if (e.kind == VUI_MOUSE_LEAVE) snprintf(to, room, "left; ");
    if (e.kind == VUI_POINTER_LOCK) snprintf(to, room, "lock %d; ", e.a);
    if (e.kind == VUI_MOUSE_DELTA) snprintf(to, room, "by %g,%g (%g,%g); ", e.x, e.y, e.z, e.w);
    if (e.kind == VUI_RESIZE) snprintf(to, room, "size %gx%g; ", e.x, e.y);
  }
}
static void is(int line, const char *what) {
  take_told();
  if (strcmp(told, what)) wrong = 1, printf("line %d: told  %s\n          not  %s\n", line, told, what);
  told[0] = 0;
}
#define TOLD(what) is(__LINE__, what)
#define HOLDS(what) ((what) ? (void)0 : (void)(wrong = 1, printf("line %d: not %s\n", __LINE__, #what)))
static void stop_loop(vui_window *w, int32_t n) { (void)w; (void)n; vui_stop(); }
