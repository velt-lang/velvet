// The app: one at a time, its turns, and what is to happen after a while.
#include <math.h>
#include <stdlib.h>

#include "common.h"

static int running, in_turn;
static int missed; // a turn was asked for during a turn
static vui_turn turn_fn;
static void *turn_context;

void vui_turn_begin(vui_turn turn, void *context) {
  turn_fn = turn;
  turn_context = context;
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
double vui_due(void) { return timers ? fmax(timers->due - vui_now(), 0) : -1; }
void vui_run_due(void) {
  double now = vui_now();
  while (timers && timers->due <= now) {
    timer *t = timers;
    timers = t->next;
    t->run(t->w, t->n);
    free(t);
  }
}

int32_t vui_begin(void) {
  if (running) return 1;
  if (!vui_os_begin()) return 2;
  running = 1;
  vui_test_ghosts(0);
  vui_input_begin();
  vui_wishes_begin();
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
