// The device on Linux: PipeWire's, or ALSA's where no PipeWire is or it has nothing to play on. And the thread,
// the clock and the bell.
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <time.h>

#include "linux.h"

#define SECOND ((int64_t)1000000000)
// PipeWire that goes is as a rule only started anew. Meanwhile ALSA would take the card for itself, and
// PipeWire not get it back: so long there is rather no device.
#define PIPEWIRE_BACK (10 * SECOND)
// While ALSA plays: how often it is asked whether PipeWire runs by now.
#define ASK (5 * SECOND)

struct vsnd_device {
  vsnd_output *output;
  vsnd_pipewire *pipewire; // or else
  vsnd_alsa *alsa;
  int64_t asked;
  int32_t better; // PipeWire is there by now
};
static _Atomic int64_t last_seen; // when a PipeWire of ours last ran; 0: never

vsnd_device *vsnd_device_open(vsnd_output *o) {
  vsnd_device *d = calloc(1, sizeof *d);
  if (!d) {
    return NULL;
  }
  d->output = o;
  d->pipewire = vsnd_pipewire_open(o);
  const int64_t seen = atomic_load(&last_seen);
  if (!d->pipewire && (!seen || vsnd_now() - seen > PIPEWIRE_BACK)) {
    d->alsa = vsnd_alsa_open(o);
  }
  if (!d->pipewire && !d->alsa) {
    free(d);
    return NULL;
  }
  d->asked = vsnd_now();
  return d;
}
int32_t vsnd_device_start(vsnd_device *d) {
  return d->pipewire ? vsnd_pipewire_start(d->pipewire) : vsnd_alsa_start(d->alsa);
}
int32_t vsnd_device_gone(vsnd_device *d) {
  const int64_t now = vsnd_now();
  if (d->pipewire) {
    atomic_store(&last_seen, now);
    return vsnd_pipewire_gone(d->pipewire);
  }
  if (now - d->asked > ASK) {
    vsnd_pipewire *p = vsnd_pipewire_open(d->output);
    d->asked = vsnd_now();
    if (p) {
      vsnd_pipewire_close(p);
      d->better = 1;
    }
  }
  return d->better || vsnd_alsa_gone(d->alsa);
}
double vsnd_device_latency(vsnd_device *d) {
  return d->pipewire ? vsnd_pipewire_latency(d->pipewire) : vsnd_alsa_latency(d->alsa);
}
void vsnd_device_close(vsnd_device *d) {
  if (d->pipewire) {
    vsnd_pipewire_close(d->pipewire);
  } else {
    vsnd_alsa_close(d->alsa);
  }
  free(d);
}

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
