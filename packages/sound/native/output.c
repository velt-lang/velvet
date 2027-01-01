// The sound output, on every OS: a thread of its own looks every tenth of a second whether the device took
// anything. If not, it lets the mixer's time go on unheard in the device's place, and opens it anew. The
// device itself is native/<os>'s (device.h), or a pretended one for tests.
#include <stdlib.h>
#include <string.h>

#include "device.h"
#include "mixer.h"

#define MS ((int64_t)1000000)
#define TICK_MS 100
// How long without a sign of life before the mixer's time goes on without the device, and before it is
// opened anew. One just opened gets longer: wireless headphones take seconds to wake up, and opened anew
// each time before they did they would never play.
#define PATIENCE (500 * MS)
#define PATIENCE_NEW (5000 * MS)
// How long a device that is left may take to ask for the end of the wave.
#define PATIENCE_END (100 * MS)
#define PIECE 512

typedef struct pretended pretended;

struct vsnd_output {
  atomic_int users; // the mixer's hold, and the thread's
  vsnd_mixer *mixer;
  int32_t turn;
  int32_t how;
  vsnd_bell *bell;
  atomic_int over;
  atomic_int taken; // counts the device's calls
  atomic_int heard;
  atomic_int quiet; // the device was given silence, as the turn is over
  _Atomic float latency;
  float seam[VSND_SEAM]; // the device's thread's, or nobody's while there is none
  // Tests: seconds that it takes to open a device; how many tries fail; ms before one takes anything.
  double opening;
  atomic_int refusals, deaf, broken;
  // The output's thread's.
  vsnd_device *device;
  pretended *pretend;
  int seen, failed;
  int fresh; // the device was opened, and has taken nothing yet
  int started;
  int64_t since; // when it was opened or last took something
  int64_t last; // when the mixer's time was last known to go on
  int rested; // how many looks the system's rest has lasted
};
// The system wants silence (`vsnd_rest`), of all outputs, as it is the whole app's: the reasons that hold.
static atomic_int resting;
void vsnd_rest(int32_t why, int32_t on) {
  if (on) {
    atomic_fetch_or(&resting, why);
  } else {
    atomic_fetch_and(&resting, ~why);
  }
}
// How many outputs there are, and who hears of the first and the last (`vsnd_wanted_by`).
static atomic_int outputs;
static void (*_Atomic wanted_by)(void);
int32_t vsnd_wanted(void) { return atomic_load(&outputs) > 0; }
static void wanted(int more) {
  const int were = atomic_fetch_add(&outputs, more);
  void (*tell)(void) = atomic_load(&wanted_by);
  if (tell && (were == 0 || were + more == 0)) {
    tell();
  }
}
void vsnd_wanted_by(void (*tell)(void)) {
  atomic_store(&wanted_by, tell);
  if (tell && vsnd_wanted()) {
    tell();
  }
}
static atomic_int told;
static void count_told(void) { atomic_fetch_add(&told, 1); }
int32_t vsnd_test_told(void) {
  if (atomic_load(&wanted_by) != count_told) {
    vsnd_wanted_by(count_told);
  }
  return atomic_load(&told);
}
static int there(const vsnd_output *o) { return o->device || o->pretend; }

// A device for tests: takes 10 ms each 10 ms, and sees whether it ends in the middle of a wave.
struct pretended {
  atomic_int users; // the output's hold, and the thread's
  vsnd_output *output;
  vsnd_bell *stop, *stopped;
  atomic_int over, done;
};
static atomic_int cuts;
int32_t vsnd_test_cuts(void) { return atomic_load(&cuts); }
static atomic_int open_now;
int32_t vsnd_test_devices(void) { return atomic_load(&open_now); }

static void pretend_drop(pretended *p) {
  if (atomic_fetch_sub(&p->users, 1) == 1) {
    vsnd_bell_free(p->stop);
    vsnd_bell_free(p->stopped);
    free(p);
  }
}
static void pretend_run(void *context) {
  pretended *p = context;
  float out[960] = {0};
  int64_t next = vsnd_now();
  while (!atomic_load(&p->over)) {
    vsnd_output_take(p->output, out, 480);
    next += 10 * MS;
    int64_t ms = (next - vsnd_now()) / MS;
    vsnd_bell_wait(p->stop, ms > 0 ? (int32_t)ms : 0);
  }
  if (out[958] != 0 || out[959] != 0) {
    atomic_fetch_add(&cuts, 1);
  }
  atomic_store(&p->done, 1);
  vsnd_bell_ring(p->stopped);
  pretend_drop(p);
}
static pretended *pretend_open(vsnd_output *o) {
  pretended *p = calloc(1, sizeof *p);
  vsnd_bell *stop = vsnd_bell_new(), *stopped = vsnd_bell_new();
  if (!p || !stop || !stopped) {
    vsnd_bell_free(stop);
    vsnd_bell_free(stopped);
    free(p);
    return NULL;
  }
  atomic_init(&p->users, 1);
  p->output = o;
  p->stop = stop;
  p->stopped = stopped;
  atomic_fetch_add(&open_now, 1);
  return p;
}
static int pretend_start(pretended *p) {
  atomic_fetch_add(&p->users, 1);
  if (!vsnd_thread(pretend_run, p)) {
    atomic_fetch_sub(&p->users, 1);
    return 0;
  }
  return 1;
}
static void pretend_close(pretended *p, int started) {
  atomic_store(&p->over, 1);
  vsnd_bell_ring(p->stop);
  while (started && !atomic_load(&p->done)) {
    vsnd_bell_wait(p->stopped, 1000);
  }
  atomic_fetch_sub(&open_now, 1);
  pretend_drop(p);
}

// The device's thread.
void vsnd_output_take(vsnd_output *o, float *out, int64_t frames) {
  // A turn that is over is nobody's: at rest the wave goes down to silence at once, and the mixer's time stands.
  const int32_t turn = atomic_load_explicit(&resting, memory_order_relaxed) ? o->turn - 1 : o->turn;
  int32_t sounds = vsnd_mix_out(o->mixer, turn, o->seam, out, frames);
  if (o->how == VSND_SILENT) {
    memset(out, 0, sizeof *out * 2 * (size_t)frames);
  }
  atomic_store_explicit(&o->quiet, !sounds, memory_order_relaxed);
  atomic_fetch_add_explicit(&o->taken, 1, memory_order_relaxed);
}
void vsnd_output_look(vsnd_output *o) { vsnd_bell_ring(o->bell); }

// All that follows, but for the calls of the mixer's at the end, is on the output's thread.
static void shut(vsnd_output *o) {
  if (o->pretend) {
    pretend_close(o->pretend, o->started);
    o->pretend = NULL;
  }
  if (o->device) {
    vsnd_device_close(o->device);
    o->device = NULL;
  }
  o->started = 0;
  atomic_store(&o->heard, 0);
}

static void start(vsnd_output *o) {
  o->started = o->pretend ? pretend_start(o->pretend) : vsnd_device_start(o->device);
  if (!o->started) {
    shut(o);
  }
}

static void open_device(vsnd_output *o) {
  if (o->opening > 0) {
    // A device that opens can't be hurried either.
    for (int64_t end = vsnd_now() + (int64_t)(o->opening * 1e3) * MS; vsnd_now() < end;) {
      vsnd_bell_wait(o->bell, 10);
    }
  }
  o->since = vsnd_now();
  if (atomic_load(&o->refusals) > 0) {
    atomic_fetch_sub(&o->refusals, 1);
    return;
  }
  // What it gets first comes up from silence.
  memset(o->seam, 0, sizeof o->seam);
  if (o->how == VSND_PRETENDED) {
    o->pretend = pretend_open(o);
  } else {
    o->device = vsnd_device_open(o);
  }
  o->since = vsnd_now();
  o->fresh = 1;
  if (there(o) && !atomic_load(&o->deaf)) {
    start(o);
  }
}

// At rest: the device is closed once it has the end of the wave, at the second look at the latest, and none is opened.
static void rest(vsnd_output *o, int64_t now) {
  if (there(o) && (!o->started || atomic_load(&o->quiet) || o->rested > 0)) {
    shut(o);
  }
  atomic_store(&o->heard, 0);
  o->seen = atomic_load(&o->taken);
  o->last = now;
  o->rested++;
}

static void look(vsnd_output *o) {
  const int64_t now = vsnd_now();
  vsnd_mixer_tidy(o->mixer);
  if (atomic_load(&resting)) {
    rest(o, now);
    return;
  }
  if (o->rested) {
    // Over: as at the beginning, with a device that comes up from silence.
    o->rested = o->failed = 0;
    if (!there(o)) {
      open_device(o);
    }
    o->last = vsnd_now();
    return;
  }
  if (atomic_exchange(&o->broken, 0)) {
    // It takes no more, and nobody was told.
    shut(o);
    o->seen = atomic_load(&o->taken);
    o->fresh = 0;
  }
  const int taken = atomic_load(&o->taken);
  if (taken != o->seen && !(o->device && vsnd_device_gone(o->device))) {
    o->seen = taken;
    o->failed = o->fresh = 0;
    o->since = o->last = now;
    double latency = o->pretend ? 0.02 : o->device ? vsnd_device_latency(o->device) : 0;
    atomic_store(&o->latency, (float)latency);
    atomic_store(&o->heard, there(o));
    return;
  }
  const int gone = o->device && vsnd_device_gone(o->device);
  if (!gone && atomic_load(&o->heard) && now - o->since < TICK_MS * MS) {
    return; // rung before its time: it says nothing of the device
  }
  o->seen = taken;
  atomic_store(&o->heard, 0);
  const int64_t idle = now - o->since;
  if (there(o) && !o->started && idle >= atomic_load(&o->deaf) * MS) {
    start(o);
  }
  o->failed |= idle >= PATIENCE;
  if (gone || idle >= (there(o) && o->fresh ? PATIENCE_NEW : PATIENCE)) {
    shut(o);
    open_device(o);
  }
  if (there(o) && !o->failed) {
    // It is on its way: what was played first must not be gone by the time it is heard.
    o->last = now;
    return;
  }
  // At most a second at once: nobody waits for more than that.
  int64_t gap = now - o->last < 1000 * MS ? now - o->last : 1000 * MS;
  o->last = now;
  for (int64_t left = gap * VSND_RATE / (1000 * MS); left > 0; left -= PIECE) {
    float unheard[PIECE * 2];
    vsnd_mix_live(o->mixer, o->turn, unheard, left < PIECE ? left : PIECE);
  }
}

static void drop(vsnd_output *o) {
  if (atomic_fetch_sub(&o->users, 1) == 1) {
    vsnd_bell_free(o->bell);
    free(o);
  }
}

static void run(void *context) {
  vsnd_output *o = context;
  o->last = vsnd_now();
  if (atomic_load(&resting)) {
    o->rested = 1;
  } else {
    open_device(o);
  }
  while (!atomic_load(&o->over)) {
    vsnd_bell_wait(o->bell, TICK_MS);
    if (!atomic_load(&o->over)) {
      look(o);
    }
  }
  // The device gets the end of the wave first.
  for (int64_t end = vsnd_now() + PATIENCE_END;
       o->started && atomic_load(&o->heard) && !atomic_load(&o->quiet) && vsnd_now() < end;) {
    vsnd_bell_wait(o->bell, 2);
  }
  shut(o);
  vsnd_mixer_drop(o->mixer);
  drop(o);
}

// The game's side (control.c), with the gate taken.
vsnd_output *vsnd_output_open(vsnd_mixer *m, int32_t turn, int32_t how, double opening) {
  vsnd_output *o = calloc(1, sizeof *o);
  if (!o) {
    return NULL;
  }
  atomic_init(&o->users, 2);
  o->mixer = m;
  o->turn = turn;
  o->how = how;
  o->opening = opening;
  o->bell = vsnd_bell_new();
  if (!o->bell || !vsnd_thread(run, o)) {
    vsnd_bell_free(o->bell);
    free(o);
    return NULL;
  }
  wanted(1);
  return o;
}
// The thread may be waiting for a device: it is not waited for, and does the rest when it can.
void vsnd_output_close(vsnd_output *o) {
  wanted(-1);
  atomic_store(&o->over, 1);
  vsnd_bell_ring(o->bell);
  drop(o);
}
int32_t vsnd_output_heard(vsnd_output *o) { return atomic_load(&o->heard); }
double vsnd_output_latency(vsnd_output *o) {
  return atomic_load(&o->heard) ? (double)atomic_load(&o->latency) : 0;
}
void vsnd_output_break(vsnd_output *o, int32_t refusals, int32_t deaf) {
  atomic_store(&o->refusals, refusals);
  atomic_store(&o->deaf, deaf * TICK_MS);
  atomic_store(&o->broken, 1);
  vsnd_bell_ring(o->bell);
}
