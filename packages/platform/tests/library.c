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

extern int played_refusal, played_turn, played_end, played_ends, played_throws, played_last; // velt_played.c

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

// What the host says once the app is over, each time in a process of its own: it begins once.
static int refused(void) {
  played_refusal = 1;
  vui_next next = vui_host_begin(wake, NULL);
  vui_host_end();
  if (next.wants == VUI_WANTS_END && faults == 1 && !played_ends) return 0;
  return printf("FAILED refused: wants %d, %d faults, %d ends\n", next.wants, faults, played_ends);
}
static int mistaken(void) {
  played_turn = -2;
  vui_next next = vui_host_begin(wake, NULL);
  // (A view that was given no list has said so: nobody is asked for anything.)
  if (!vui_app_allows() || *vui_app_allows()) return printf("FAILED mistaken: it may ask for \"%s\"\n", vui_app_allows() ? vui_app_allows() : "what it likes");
  if (next.wants == VUI_WANTS_END && faults == 1 && played_ends == 1) return 0;
  return printf("FAILED mistaken: wants %d, %d faults, %d ends\n", next.wants, faults, played_ends);
}
static int ends_badly(void) {
  played_end = 3;
  vui_host_begin(wake, NULL);
  vui_host_end();
  vui_host_end();
  if (faults == 1 && played_ends == 1) return 0;
  return printf("FAILED with an error: %d faults, %d ends\n", faults, played_ends);
}

int main(int count, char **words) {
  if (count > 1 && words[1][0] != 't') return words[1][0] == 'r' ? refused() : words[1][0] == 'm' ? mistaken() : ends_badly();
  // "thrown": the app's own code threw. Its program hears of the app's end before it is ended, and so the error is told.
  played_throws = count > 1;
  vui_next next = vui_host_begin(wake, NULL);
  // The app waits for its timer first: nothing else may say so. (A sum of two times may be a little more.)
  if (!(next.due > 0 && next.due <= 0.021)) return printf("FAILED due in %g s, and its timer is one of 0.02\n", next.due);
  for (int turns = 0; !(next.wants & VUI_WANTS_END); turns++) {
    if (!wait_for(next.due)) return printf("FAILED nothing woke it after %d turns\n", turns);
    next = vui_host_turn();
  }
  if (failures != played_throws) return printf("FAILED the process was ended %d times by a fault\n", failures);
  if (next.due >= 0 || faults != played_throws) return printf("FAILED it is over, and due in %g s, with %d faults\n", next.due, faults);
  if (played_last != 2 || played_ends != 1) return printf("FAILED %d turns after the app's end, %d ends\n", played_last, played_ends);
  return 0;
}
