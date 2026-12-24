// memory.c: what was freed goes back to the system once the loop was quiet, once, and not while something draws. The clock is
// the test's own.
#include <pthread.h>

static int threads;
static int counted(pthread_t *t, const pthread_attr_t *with, void *(*run)(void *), void *what) {
  threads++;
  return (pthread_create)(t, with, run, what);
}
#define pthread_create(t, with, run, what) counted(t, with, run, what)
#include "../../native/linux/memory.c"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static double clock_now = 100;
double vui_now(void) { return clock_now; }

static int failed;
static void is(const char *what, int got, int wanted) {
  if (got != wanted) printf("%s: %d, not %d\n", what, got, wanted), failed = 1;
}
static long resident(void) { // KB
  long all, here = 0;
  FILE *f = fopen("/proc/self/statm", "r");
  if (f && fscanf(f, "%ld %ld", &all, &here) != 2) here = 0;
  if (f) fclose(f);
  return here * 4;
}
enum { BLOCKS = 40000 };
static void *blocks[BLOCKS];
// 40 MB, of which every tenth KB stays in use, so that glibc can't give the rest back by itself.
static void fill(void) {
  for (int i = 0; i < BLOCKS; i++) memset(blocks[i] = malloc(1000), 1, 1000);
  for (int i = 0; i < BLOCKS; i++) if (i % 10000) free(blocks[i]);
}

int main(void) {
  fill();
  long full = resident();
  is("the start's time is over in 2 s at most", memory_wait(-1), 2000);
  is("a wait that is shorter stays so", memory_wait(7), 7);
  clock_now += 1.5;
  is("less of it is left", memory_wait(-1), 500);
  memory_waited(1, 500);
  is("nothing is given back during the start", done, 0);
  clock_now += 1;
  is("then a quarter of a second", memory_wait(-1), 250);
  memory_waited(0, 250);
  is("not when something came", done, 0);
  is("a short wait", memory_wait(16), 16);
  memory_waited(1, 16);
  is("isn't quiet", done, 0);
  is("and it is kept until then", resident() > full - 4000, 1);
  memory_waited(1, memory_wait(1000));
  is("a quiet one is", done, 1);
  struct timespec nap = {0, 1000000};
  for (int i = 0; i < 5000 && resident() > full - 20000; i++) nanosleep(&nap, NULL);
  is("most of it went back", resident() < full - 20000, 1);
  is("from then on the loop waits as it wants", memory_wait(-1), -1);
  // Once: what is freed later is wanted again.
  clock_now += 10;
  memory_waited(1, 1000);
  is("and nothing more is given back", threads, 1);
  return failed;
}
