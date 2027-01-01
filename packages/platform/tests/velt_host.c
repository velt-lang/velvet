// The smallest host of an app that is a library (native/phone/velt.h): it starts it, gives it turns when it asks for one or when something is
// due, and ends it. Beside tests/velt_played.c, which is such a library in C, it is a test of its own (tests/chosen.test.velt); beside a real
// one it says whether that keeps to the header. It says nothing when all is well, and 1 else.
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdio.h>
#include <time.h>

#include "../native/phone/velt.h"

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t rung = PTHREAD_COND_INITIALIZER;
static pthread_t first;
static int asked, from_another, failed;

static void wake(void *context) {
  pthread_mutex_lock(&lock);
  if (context != &asked) failed = printf("FAILED the wake has another context\n");
  asked = 1;
  from_another |= !pthread_equal(pthread_self(), first);
  pthread_cond_signal(&rung);
  pthread_mutex_unlock(&lock);
}
static void told(const char *message) { fprintf(stderr, "fault: %s\n", message); }

// Until it is woken, or for so many milliseconds; 10 seconds at most. 0: nothing came in all that time.
static int wait_for(int64_t ms) {
  struct timespec until;
  clock_gettime(CLOCK_REALTIME, &until);
  int64_t ns = until.tv_nsec + (ms < 0 || ms > 10000 ? 10000 : ms) * 1000000;
  until.tv_sec += ns / 1000000000;
  until.tv_nsec = ns % 1000000000;
  pthread_mutex_lock(&lock);
  int late = 0;
  while (!asked && !late) late = pthread_cond_timedwait(&rung, &lock, &until) != 0;
  int came = asked || ms >= 0;
  asked = 0;
  pthread_mutex_unlock(&lock);
  return came;
}

int main(void) {
  first = pthread_self();
  velt_on_fault(told);
  if (velt_start(wake, &asked)) return printf("FAILED it doesn't start\n");
  if (!velt_start(wake, &asked)) failed = printf("FAILED it starts twice\n");
  int turns = 0, over = 0;
  for (int64_t due = 0; !over; turns++) {
    if (!wait_for(due)) return printf("FAILED nothing woke it after %d turns\n", turns);
    int runs = velvet_hear();
    due = velt_run_ready();
    if (due < -1) failed = printf("FAILED it is due in %lld ms\n", (long long)due);
    over = runs && velvet_settle();
  }
  if (velt_end()) failed = printf("FAILED it ends with an error\n");
  if (velt_run_ready() >= -1) failed = printf("FAILED it has a turn after its end\n");
  if (turns < 3) failed = printf("FAILED it was over after %d turns\n", turns);
  if (!from_another) failed = printf("FAILED no other thread woke it\n");
  return failed != 0;
}
