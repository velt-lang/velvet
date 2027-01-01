// velvet/sound (internal), macOS and iOS: the output's thread, the clock and the bell (device.h).
#include <dispatch/dispatch.h>
#include <pthread.h>
#include <sched.h>
#include <stdlib.h>
#include <time.h>

#include "../device.h"

typedef struct {
  void (*run)(void *);
  void *context;
} job;
static void *begin(void *context) {
  job j = *(job *)context;
  free(context);
  pthread_setname_np("sound output");
  j.run(j.context);
  return NULL;
}
int32_t vsnd_thread(void (*run)(void *), void *context) {
  job *j = malloc(sizeof *j);
  pthread_t t;
  if (!j) {
    return 0;
  }
  *j = (job){run, context};
  if (pthread_create(&t, NULL, begin, j)) {
    free(j);
    return 0;
  }
  pthread_detach(t);
  return 1;
}

int64_t vsnd_now(void) { return (int64_t)clock_gettime_nsec_np(CLOCK_UPTIME_RAW); }

struct vsnd_bell {
  dispatch_semaphore_t rings;
};
vsnd_bell *vsnd_bell_new(void) {
  vsnd_bell *b = calloc(1, sizeof *b);
  if (b) {
    b->rings = dispatch_semaphore_create(0);
  }
  return b;
}
void vsnd_bell_ring(vsnd_bell *b) { dispatch_semaphore_signal(b->rings); }
void vsnd_bell_wait(vsnd_bell *b, int32_t ms) {
  if (!dispatch_semaphore_wait(b->rings, dispatch_time(DISPATCH_TIME_NOW, ms * (int64_t)NSEC_PER_MSEC))) {
    // Rung twice is as good as once.
    while (!dispatch_semaphore_wait(b->rings, DISPATCH_TIME_NOW)) {
    }
  }
}
void vsnd_bell_free(vsnd_bell *b) {
  if (b) {
    dispatch_release(b->rings);
    free(b);
  }
}

void vsnd_yield(void) { sched_yield(); }
