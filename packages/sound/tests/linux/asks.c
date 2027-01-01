// tests/linux/asks.c: how often a PipeWire that doesn't answer is asked again (native/linux/device.c), by a clock of the test's own, with a
// PipeWire and an ALSA that are only made up: ten minutes take no time. It prints what is wrong.
#include <stdio.h>
#include <time.h>

static long long its_now = 1000000000ll; // nanoseconds
static int its_clock(clockid_t which, struct timespec *t) {
  (void)which;
  *t = (struct timespec){its_now / 1000000000ll, its_now % 1000000000ll};
  return 0;
}
#define clock_gettime its_clock
#include "../../native/linux/device.c"
#include "../../native/linux/thread.c"
#undef clock_gettime

struct vsnd_pipewire { int one; };
struct vsnd_alsa { int one; };
static vsnd_pipewire pipewire;
static vsnd_alsa alsa;
static int runs, sinks, card; // whether the service runs, has something to play on, and whether ALSA has
static uint64_t place;
static int asked, alsa_asked;

vsnd_pipewire *vsnd_pipewire_open(vsnd_output *o, int *answers) {
  (void)o;
  asked++;
  *answers = runs;
  return runs && sinks ? &pipewire : NULL;
}
uint64_t vsnd_pipewire_place(void) { return place; }
int32_t vsnd_pipewire_start(vsnd_pipewire *p) { return p != NULL; }
int32_t vsnd_pipewire_gone(vsnd_pipewire *p) { return (void)p, !runs; }
double vsnd_pipewire_latency(vsnd_pipewire *p) { return (void)p, 0; }
void vsnd_pipewire_close(vsnd_pipewire *p) { (void)p; }
vsnd_alsa *vsnd_alsa_open(vsnd_output *o) { return (void)o, alsa_asked++, card ? &alsa : NULL; }
int32_t vsnd_alsa_start(vsnd_alsa *a) { return a != NULL; }
int32_t vsnd_alsa_gone(vsnd_alsa *a) { return (void)a, 0; }
double vsnd_alsa_latency(vsnd_alsa *a) { return (void)a, 0; }
void vsnd_alsa_close(vsnd_alsa *a) { (void)a; }

static void is(const char *what, long long got, long long least, long long most) {
  if (got < least || got > most) {
    printf("%s: %lld, where %lld to %lld is right\n", what, got, least, most);
  }
}
// As output.c does it while there is no device: a try each half second. Whether one came, which is closed again.
static int tries(int n) {
  int came = 0;
  asked = alsa_asked = 0;
  for (int i = 0; i < n; i++, its_now += SECOND / 2) {
    vsnd_device *d = vsnd_device_open(NULL);
    if (d) {
      came++;
      vsnd_device_close(d);
    }
  }
  return came;
}

int main(void) {
  // No service: 0, 0.5, 1.5, 3.5, 7.5, 15.5, 31.5 s, then each 30 s.
  tries(16);
  is("asked in the first 8 s", asked, 5, 5);
  is("ALSA meanwhile", alsa_asked, 16, 16);
  tries(1200);
  is("asked in ten minutes more", asked, 20, 22);
  is("ALSA in them", alsa_asked, 1200, 1200);
  // The service comes: at once, whenever that is. It has nothing to play on at first.
  runs = 1, place = 7;
  is("came without a device", tries(20), 0, 0);
  is("asked while it answers", asked, 20, 20);
  sinks = 1;
  is("came with one", tries(1), 1, 1);
  // It goes and comes again, in the middle of a long pause.
  runs = sinks = 0, place = 0;
  tries(200);
  its_now += SECOND;
  is("asked while it is away again", asked, 7, 9);
  runs = sinks = 1, place = 9;
  is("came again", tries(1), 1, 1);
  // One that is started but doesn't answer yet is asked soon again, not where the pause was.
  runs = 0, place = 0;
  tries(200);
  place = 11;
  tries(4);
  is("asked in the first 2 s of one that is slow", asked, 3, 3);
  // While ALSA plays it is asked each 5 s at first, and as seldom in the end; and noticed within 5 s when it comes.
  card = 1, place = 13;
  its_now += 60 * SECOND; // (ALSA waits for a PipeWire that was just there.)
  asked = 0;
  vsnd_device *d = vsnd_device_open(NULL);
  if (!d || !d->alsa) {
    printf("ALSA doesn't play\n");
    return 1;
  }
  int gone = 0;
  for (int i = 0; i < 6000; i++, its_now += SECOND / 10) {
    gone += vsnd_device_gone(d);
  }
  is("asked in ten minutes of ALSA", asked, 18, 25);
  is("ALSA left for nothing", gone, 0, 0);
  runs = sinks = 1, place = 15;
  int ticks = 0;
  for (; ticks < 1000 && !vsnd_device_gone(d); ticks++) {
    its_now += SECOND / 10;
  }
  is("tenths of a second until PipeWire is noticed", ticks, 0, 52);
  vsnd_device_close(d);
  return 0;
}
