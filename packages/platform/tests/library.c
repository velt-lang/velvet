// An app that is a library behind the calls of a phone's system: native/phone/library.c with host.c, and tests/velt_played.c for the app. It says
// nothing when all is well. tests/chosen.test.velt builds it.
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdio.h>
#include <time.h>

double vui_now(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return (double)t.tv_sec + (double)t.tv_nsec / 1e9;
}
#include "phone_os.h"

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t rung = PTHREAD_COND_INITIALIZER;
static int asked;
static void wake(void *context) {
  (void)context;
  pthread_mutex_lock(&lock);
  asked = 1;
  pthread_cond_signal(&rung);
  pthread_mutex_unlock(&lock);
}
// As a view waits: for a wake, or until something is due. 10 seconds at most.
static int wait_for(double due) {
  struct timespec until;
  clock_gettime(CLOCK_REALTIME, &until);
  int64_t ns = until.tv_nsec + (int64_t)((due < 0 || due > 10 ? 10 : due) * 1e9);
  until.tv_sec += ns / 1000000000;
  until.tv_nsec = ns % 1000000000;
  pthread_mutex_lock(&lock);
  int late = 0;
  while (!asked && !late) late = pthread_cond_timedwait(&rung, &lock, &until) != 0;
  int came = asked || due >= 0;
  asked = 0;
  pthread_mutex_unlock(&lock);
  return came;
}

int main(void) {
  vui_next next = vui_host_begin(wake, NULL);
  // The app waits for its timer first: nothing else may say so.
  if (!(next.due > 0 && next.due <= 0.02)) return printf("FAILED due in %g s, and its timer is one of 0.02\n", next.due);
  for (int turns = 0; !(next.wants & VUI_WANTS_END); turns++) {
    if (!wait_for(next.due)) return printf("FAILED nothing woke it after %d turns\n", turns);
    next = vui_host_turn();
  }
  if (next.due >= 0 || faults) return printf("FAILED it is over, and due in %g s, with %d faults\n", next.due, faults);
  return 0;
}
