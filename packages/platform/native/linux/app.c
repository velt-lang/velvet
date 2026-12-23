// The application and its loop: it waits on the window system's file descriptor and an eventfd of its own,
// which `vui_wake` writes to from any thread, and calls the turn when either had something.
#define _GNU_SOURCE
#include <errno.h>
#include <math.h>
#include <poll.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <sys/eventfd.h>
#include <time.h>
#include <unistd.h>

#include "linux.h"

static int running, stopped;
static int in_turn;
// A turn was asked for during a turn.
static int missed;
static vui_turn turn_fn;
static void *turn_context;
// Made once and kept for the process's life: `vui_wake` uses it on any thread.
static atomic_int wake_fd = -1;
// The window system windows are opened on; NULL: there is none.
static const vui_system *here;
static int looked, ghosts;

double vui_now(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return (double)t.tv_sec + (double)t.tv_nsec / 1e9;
}

void vui_turn_now(void) {
  if (in_turn) {
    missed = 1;
    return;
  }
  if (!turn_fn) return;
  in_turn = 1;
  turn_fn(turn_context);
  in_turn = 0;
  if (missed) {
    missed = 0;
    vui_wake(NULL);
  }
}

typedef struct timer {
  struct timer *next;
  double due;
  vui_window *w;
  void (*run)(vui_window *w, int32_t n);
  int32_t n;
} timer;
static timer *timers; // the earliest first; of one time, the first made first

void vui_after(double seconds, vui_window *w, void (*run)(vui_window *w, int32_t n), int32_t n) {
  timer *t = malloc(sizeof *t);
  *t = (timer){.due = vui_now() + seconds, .w = w, .run = run, .n = n};
  timer **at = &timers;
  while (*at && (*at)->due <= t->due) at = &(*at)->next;
  t->next = *at;
  *at = t;
}
void vui_never(vui_window *w) {
  for (timer **at = &timers; *at;) {
    timer *t = *at;
    if (t->w != w) {
      at = &t->next;
      continue;
    }
    *at = t->next;
    free(t);
  }
}
static void run_timers(void) {
  double now = vui_now();
  while (timers && timers->due <= now) {
    timer *t = timers;
    timers = t->next;
    t->run(t->w, t->n);
    free(t);
  }
}

// Wayland first, X11 where there is none. VELVET_DISPLAY=x11 or wayland asks for one of them, and with none
// every window is a ghost: for tests where there is no display.
static const vui_system *look_for_one(void) {
  const char *wanted = getenv("VELVET_DISPLAY");
  int any = !wanted || !wanted[0];
  if (!any && wanted[0] == 'n') return &vui_ghosts;
  if ((any || wanted[0] == 'w') && vui_wayland.start()) return &vui_wayland;
  if ((any || wanted[0] == 'x') && vui_x11.start()) return &vui_x11;
  return NULL;
}
const vui_system *vui_system_now(void);
const vui_system *vui_system_now(void) {
  if (ghosts) return &vui_ghosts;
  if (!looked) here = look_for_one();
  looked = 1;
  return here;
}
void vui_test_ghosts(int32_t on) {
  if (on && !ghosts) vui_ghost_pointer = (vui_played){.x = 7, .y = 9};
  ghosts = on;
}

int32_t vui_begin(void) {
  if (running) return 1;
  running = 1;
  vui_test_ghosts(0);
  vui_no_menu();
  if (wake_fd < 0) wake_fd = eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK);
  // What an earlier app left unread is not this one's.
  while (vui_next_event().kind != VUI_NONE) {
  }
  vui_dropped();
  return 0;
}
void vui_end(void) {
  vui_pads_stop();
  running = 0;
}

void vui_run(vui_turn turn, void *context) {
  turn_fn = turn;
  turn_context = context;
  stopped = 0;
  vui_turn_now();
  while (!stopped) {
    int more = here && here->prepare();
    double left = timers ? timers->due - vui_now() : -1;
    int wait = more ? 0 : !timers ? -1 : left <= 0 ? 0 : (int)ceil(fmin(left, 1000) * 1000);
    struct pollfd fds[2] = {{.fd = wake_fd, .events = POLLIN}, {.fd = here ? here->fd() : -1, .events = POLLIN}};
    int n = poll(fds, 2, wait);
    if (n < 0 && errno != EINTR) break;
    if (here) here->read(n > 0 && fds[1].revents);
    run_timers();
    if (n > 0 && fds[0].revents) {
      // Emptied before the turn: what wakes the loop from now on asks for another.
      uint64_t count;
      if (read(wake_fd, &count, sizeof count) < 0 && errno != EAGAIN) break;
      vui_turn_now();
    }
  }
  turn_fn = NULL;
  turn_context = NULL;
}
void vui_stop(void) { stopped = 1; }

void vui_wake(void *context) {
  (void)context;
  uint64_t one = 1;
  // It fails only when it is full of wakes already.
  ssize_t done = write(wake_fd, &one, sizeof one);
  (void)done;
}
void *vui_wake_fn(void) { return (void *)vui_wake; }
