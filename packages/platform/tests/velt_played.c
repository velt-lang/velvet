// A library as native/phone/velt.h has it, played in C. What a real one has to do for tests/velt_host.c: its program begins an app in its
// first turn; that waits 20 ms by a timer, then for work on another thread, which wakes the first; then it ends by itself.
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdatomic.h>
#include <stddef.h>
#include <stdlib.h>
#include <time.h>

#include "../native/phone/velt.h"

static void (*wake_host)(void *);
static void *host;
static void (*fault)(const char *);
int played_refusal, played_turn, played_end, played_ends; // as tests/library.c has it play: what it gives, and how often it was ended
int played_throws, played_last; // the app's own code threw: the program says so in its second turn after the app's end; such turns
static int started, app, waits, timer_over, settled;
static struct timespec began;
static pthread_t other;
static atomic_int worked;

static void stop(const char *why) {
  if (fault) fault(why);
  abort();
}
static int64_t since(void) {
  struct timespec now;
  clock_gettime(CLOCK_MONOTONIC, &now);
  return (now.tv_sec - began.tv_sec) * 1000 + (now.tv_nsec - began.tv_nsec) / 1000000;
}
static void *works(void *context) {
  nanosleep(&(struct timespec){.tv_nsec = 20000000}, NULL);
  atomic_store(&worked, 1);
  wake_host(host);
  return context;
}

void velt_on_fault(void (*told)(const char *message)) { fault = told; }
int32_t velt_start(void (*wake)(void *context), void *context) {
  if (started || played_refusal) return 1;
  started = 1;
  wake_host = wake;
  host = context;
  return 0;
}
int64_t velt_run_ready(void) {
  if (!started || played_turn) return played_turn ? played_turn : -3;
  if (settled) {
    // What waited for the app's end: a turn that leaves more to do at once, then the one in which the error is thrown on.
    if (++played_last == 2 && played_throws && fault) fault("the app threw");
    return played_last < 2 ? 0 : -1;
  }
  if (!app) {
    app = 1;
    clock_gettime(CLOCK_MONOTONIC, &began);
  }
  if (!timer_over) {
    int64_t left = 20 - since();
    if (left > 0) return left;
    timer_over = 1;
    if (pthread_create(&other, NULL, works, NULL)) stop("no thread");
  }
  waits++;
  return -1;
}
int32_t velt_end(void) {
  played_ends++;
  if (!started) stop("an end without a start");
  if (timer_over) pthread_join(other, NULL);
  started = app = timer_over = settled = 0;
  atomic_store(&worked, 0);
  return played_end;
}
int32_t velvet_hear(void) { return app; }
int32_t velvet_settle(void) { return settled = atomic_load(&worked); }
