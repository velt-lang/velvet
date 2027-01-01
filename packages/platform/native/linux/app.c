// The loop: it waits on the window system's file descriptor, the gamepads', the clipboard's, the desktop settings', that of
// files let go over a window, the screen readers' buses, and an eventfd of its own, which `vui_wake` writes to from any
// thread, and calls the turn when one of them had something.
#define _GNU_SOURCE
#include <errno.h>
#include <math.h>
#include <poll.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/eventfd.h>
#include <time.h>
#include <unistd.h>

#include "../built_for.h"
#include "bus.h"
#include "linux.h"
#include "memory.h"

static int stopped;
// Made once and kept for the process's life: `vui_wake` uses it on any thread.
static atomic_int wake_fd = -1;
// The window system windows are opened on; NULL: there is none, or nobody asked yet.
static const linux_system *here;
static int looked, all_ghosts;

double vui_now(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return (double)t.tv_sec + (double)t.tv_nsec / 1e9;
}

// Wayland first, X11 where there is none. VELVET_DISPLAY=x11 or wayland asks for one of them, and with none every
// window is a ghost: for tests where there is no display.
static void look_for_one(void) {
  const char *wanted = getenv("VELVET_DISPLAY");
  int any = !wanted || !wanted[0];
  if (!any && wanted[0] == 'n') all_ghosts = 1;
  else if ((any || wanted[0] == 'w') && vui_wayland.start()) here = &vui_wayland;
  else if ((any || wanted[0] == 'x') && vui_x11.start()) here = &vui_x11;
}
const vui_system *vui_os_system(void) {
  if (!looked) look_for_one();
  looked = 1;
  return all_ghosts ? &vui_ghosts : here ? &here->windows : NULL;
}

int32_t vui_os_begin(void) {
  if (wake_fd < 0) wake_fd = eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK);
  return wake_fd >= 0;
}
void vui_run(vui_turn turn, void *context) {
  vui_turn_begin(turn, context);
  stopped = 0;
  vui_turn_now();
  while (!stopped) {
    if (here) here->prepare();
    // (Telling of events may have run a turn, which ended it: the window system is still given its turn to read.)
    double due = stopped ? 0 : vui_due();
    int wait = memory_wait(due < 0 ? -1 : (int)ceil(fmin(due, 1000) * 1000));
    struct pollfd fds[8] = {{.fd = wake_fd, .events = POLLIN},
                            {.fd = here ? here->fd() : -1, .events = POLLIN},
                            {.fd = vui_pads_fd(), .events = POLLIN},
                            {.fd = vui_clip_fd(), .events = POLLIN},
                            {.fd = vui_portal_fd(), .events = POLLIN},
                            {.fd = vui_drop_fd(), .events = POLLIN}};
    bus_fds(fds + 6);
    int n = poll(fds, 8, wait);
    if (n < 0 && errno != EINTR && errno != EAGAIN && errno != ENOMEM) {
      // Never by a fault of the system's: without the loop nothing would go on, and nobody would be told.
      perror("velvet: the loop can't wait");
      abort();
    }
    memory_waited(!n, wait);
    if (here) here->read(n > 0 && fds[1].revents);
    if (n > 0 && fds[2].revents) vui_pads_read();
    if (n > 0 && fds[3].revents && vui_clip_fd() == fds[3].fd) vui_clip_read();
    if (n > 0 && fds[4].revents) vui_portal_read();
    if (n > 0 && fds[5].revents && vui_drop_fd() == fds[5].fd) vui_drop_read();
    if (n > 0 && (fds[6].revents || fds[7].revents)) bus_read();
    vui_run_due();
    if (n > 0 && fds[0].revents) {
      // Emptied before the turn: what wakes the loop from now on asks for another.
      uint64_t count;
      ssize_t done = read(wake_fd, &count, sizeof count);
      (void)done; // it has something, or a turn too many follows
      vui_turn_now();
    }
  }
  vui_turn_begin(NULL, NULL);
}
void vui_stop(void) { stopped = 1; }
int32_t vui_leads_back(void) { return 0; }
int32_t vui_os_built_for(void) { return VUI_FOR_LINUX; }

void vui_wake(void *context) {
  (void)context;
  uint64_t one = 1;
  // It fails only when it is full of wakes already.
  ssize_t done = write(wake_fd, &one, sizeof one);
  (void)done;
}
void *vui_wake_fn(void) { return (void *)vui_wake; }
