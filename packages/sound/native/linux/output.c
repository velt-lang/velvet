// The device on Linux, not yet (epic E14, task 5): there is none. A thread lets the mixer's time go on
// unheard, as native/mac does without a device, so a game that waits for a sound's end gets it.
#define _GNU_SOURCE
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <time.h>

#include "../mixer.h"

#define PIECE 512

struct vsnd_output {
  vsnd_mixer *mixer;
  int32_t turn;
  atomic_int over;
};

static int64_t now_ns(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return t.tv_sec * 1000000000ll + t.tv_nsec;
}

static void *go_on(void *context) {
  vsnd_output *o = context;
  int64_t last = now_ns();
  while (!atomic_load(&o->over)) {
    nanosleep(&(struct timespec){.tv_nsec = 100000000}, NULL);
    vsnd_mixer_tidy(o->mixer);
    int64_t now = now_ns(), gone = now - last < 1000000000 ? now - last : 1000000000;
    last = now;
    for (int64_t left = gone * VSND_RATE / 1000000000; left > 0 && !atomic_load(&o->over); left -= PIECE) {
      float unheard[PIECE * 2];
      vsnd_mix_live(o->mixer, o->turn, unheard, left < PIECE ? left : PIECE);
    }
  }
  vsnd_mixer_drop(o->mixer);
  free(o);
  return NULL;
}

vsnd_output *vsnd_output_open(vsnd_mixer *m, int32_t turn, int32_t silent, double opening) {
  (void)silent; (void)opening;
  vsnd_output *o = calloc(1, sizeof *o);
  if (!o) return NULL;
  o->mixer = m;
  o->turn = turn;
  pthread_t t;
  if (pthread_create(&t, NULL, go_on, o)) {
    free(o);
    return NULL;
  }
  pthread_detach(t);
  return o;
}
void vsnd_output_close(vsnd_output *o) { atomic_store(&o->over, 1); }
int32_t vsnd_output_heard(vsnd_output *o) { (void)o; return 0; }
void vsnd_output_break(vsnd_output *o, int32_t refusals, int32_t deaf) { (void)o; (void)refusals; (void)deaf; }
void vsnd_yield(void) { sched_yield(); }
