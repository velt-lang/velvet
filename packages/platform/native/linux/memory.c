// What the start freed goes back to the system, once. The very first start of an app compiles its shaders, and glibc keeps the
// compiler's memory for whoever asks next: about 16 MB in a small app, for as long as it runs. A later start has little.
//
// It is given back when the loop had nothing to do for a while. An app that draws all the time, as a game, waits for the
// screen again and again and never for so long, and is left alone. On a thread of its own: it takes a millisecond or two in a
// small app, but some hundred where a gigabyte has many holes.
#include "memory.h"

#include <malloc.h>
#include <math.h>
#include <pthread.h>

#include "../vui.h"

static const double START = 2; // seconds that pass first
enum { QUIET = 250 };          // ms without anything to do

static double after; // when the start is over; 0: it hasn't begun
static int done;

int memory_wait(int wait) {
  if (done) return wait;
  double now = vui_now();
  if (!after) after = now + START;
  int most = after > now ? (int)ceil((after - now) * 1000) : QUIET;
  return wait < 0 || wait > most ? most : wait;
}
static void *give_back(void *nothing) {
#ifdef __GLIBC__
  malloc_trim(0);
#endif
  return nothing;
}
void memory_waited(int nothing, int waited) {
  if (done || !nothing || waited < QUIET || vui_now() < after) return;
  done = 1;
  pthread_t t;
  if (!pthread_create(&t, NULL, give_back, NULL)) pthread_detach(t);
}
