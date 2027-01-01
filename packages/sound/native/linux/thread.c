// The thread, the clock and the bell of the sound output, as POSIX has them: for Linux, and for Android beside its own device.
#include <pthread.h>
#include <sched.h>
#include <stdlib.h>
#include <time.h>

#include "../device.h"

#define SECOND ((int64_t)1000000000)

typedef struct {
  void (*run)(void *);
  void *context;
} job;
static void *begin(void *context) {
  job j = *(job *)context;
  free(context);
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

int64_t vsnd_now(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return t.tv_sec * 1000000000ll + t.tv_nsec;
}

struct vsnd_bell {
  pthread_mutex_t lock;
  pthread_cond_t rings;
  int rung;
};
vsnd_bell *vsnd_bell_new(void) {
  vsnd_bell *b = calloc(1, sizeof *b);
  if (b) {
    pthread_condattr_t how;
    pthread_condattr_init(&how);
    pthread_condattr_setclock(&how, CLOCK_MONOTONIC);
    pthread_mutex_init(&b->lock, NULL);
    pthread_cond_init(&b->rings, &how);
    pthread_condattr_destroy(&how);
  }
  return b;
}
void vsnd_bell_ring(vsnd_bell *b) {
  pthread_mutex_lock(&b->lock);
  b->rung = 1;
  pthread_cond_signal(&b->rings);
  pthread_mutex_unlock(&b->lock);
}
void vsnd_bell_wait(vsnd_bell *b, int32_t ms) {
  const int64_t end = vsnd_now() + ms * 1000000ll;
  const struct timespec until = {.tv_sec = end / 1000000000, .tv_nsec = end % 1000000000};
  pthread_mutex_lock(&b->lock);
  while (!b->rung && !pthread_cond_timedwait(&b->rings, &b->lock, &until)) {
  }
  b->rung = 0;
  pthread_mutex_unlock(&b->lock);
}
void vsnd_bell_free(vsnd_bell *b) {
  if (b) {
    pthread_cond_destroy(&b->rings);
    pthread_mutex_destroy(&b->lock);
    free(b);
  }
}

void vsnd_yield(void) { sched_yield(); }
