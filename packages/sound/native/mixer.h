// What the two sides of a mixer share, and how. No lock is between them, and nothing is made or freed on
// the audio thread's side:
// - A voice is a slot of a fixed table. `state` says whose it is; everything else in it that isn't atomic
//   belongs to that side alone. The game's side fills a FREE slot and sets READY (release); the audio
//   thread, having seen that (acquire), owns it until it sets OVER; only then does the game's side let go
//   of the samples.
// - What can change while it plays is atomic: the audio thread takes the newest at each block. Nothing
//   queues up, so nothing can overflow while no device runs. What belongs together is a `letter`.
// - A stream is a ring with one writer and one reader, each with a count of its own.
// - What was given out is kept in a ring that is written over, whoever reads it: `keeping` is raised before a
//   frame is touched and `kept` after, so a reader knows by the first whether what it copied was still whole.
#ifndef VSND_MIXER_H
#define VSND_MIXER_H

#include <stdatomic.h>
#include <string.h>

#include "device.h"
#include "sound.h"

// Where the mix goes (output.c): what `vsnd_start_output` and the others do.
// It mixes by `vsnd_mix_live` with `turn`, holds the mixer until it lets go of it (`vsnd_mixer_drop`), and
// closes without keeping anybody waiting: a device can take seconds to open. `opening`: tests, how many.
vsnd_output *vsnd_output_open(vsnd_mixer *m, int32_t turn, int32_t how, double opening);
void vsnd_output_close(vsnd_output *o);
int32_t vsnd_output_heard(vsnd_output *o);
double vsnd_output_latency(vsnd_output *o);
void vsnd_output_break(vsnd_output *o, int32_t refusals, int32_t deaf);

void vsnd_mixer_drop(vsnd_mixer *m);
// Lets go of what voices that are over played. An output calls it now and then, on any thread but the
// audio thread: the game may play nothing new for hours.
void vsnd_mixer_tidy(vsnd_mixer *m);

struct vsnd_data {
  atomic_int users;
  int32_t channels;
  double rate;
  int64_t frames;
  float samples[];
};

struct vsnd_stream {
  atomic_int users;
  int32_t channels;
  double rate;
  int64_t size; // frames, a power of two
  // Frames read and written so far, and in all (-1: not known yet).
  _Atomic int64_t read, written, all;
  atomic_int over;
  float samples[];
};

// A few numbers that are read together or not at all. One thread at a time writes them (the gate); while
// it does `turn` is odd, and the audio thread doesn't wait: it takes them at its next block.
enum { LETTER = 9 };
typedef struct {
  atomic_uint turn;
  _Atomic float f[LETTER];
} letter;

// A volume on its way: `wish` is a target, the seconds to get there, and where to begin (-1: where it is).
typedef struct {
  letter wish;
  // The audio thread's. In `lead` blocks at `step` each it is where it begins, and then `blocks` follow.
  uint32_t seen;
  float now, to, step, from;
  int32_t lead, blocks;
} glide;

enum { FREE, READY, OVER };

typedef struct {
  atomic_int state;
  uint32_t turn; // the game's: which use of the slot this is
  // Atomic: the game's side writes, the audio thread reads. `stop`: seconds to go down in, -1 none.
  _Atomic float pitch, pan, stop;
  letter where; // its place: x, y, z
  atomic_int paused;
  glide volume;
  _Atomic int64_t at; // the audio thread writes
  // Set before READY.
  vsnd_data *data;
  vsnd_stream *stream;
  const float *samples;
  int64_t mask, frames, from, to, start;
  int32_t channels, group, placed;
  float rate, near, far, rise;
  // The audio thread's. `place`: the frame, with 32 bits of a part, a stream's counted from frame `base`
  // on, so that it never grows too large; `step`: how far it goes in a frame of the mix; `come`: how much
  // of its beginning's fade is done, 0 to 1; `run`: 0 it stands still (paused, nothing to read) to 1;
  // `leave`: how much of its end's fade is left, 1 to 0, and `told` the `stop` it was last told; `way`:
  // from the sound's channels to left and right; `gain`: what the last block ended with; `spot`: `where` as
  // last read.
  int64_t place, base, step;
  int32_t begun, looped;
  float come, run, leave, told, way[4], gain[4], spot[3];
  uint32_t seen; // of `where`
} voice;

typedef struct {
  glide volume;
  atomic_int paused;
  // The audio thread's: the last block's end, and this one's; whether any of its voices sounded in it.
  float before, now;
  int32_t loud;
} group;

struct vsnd_mixer {
  // The game's hold, and each output's.
  atomic_int users;
  // The game's side only: one of its threads at a time.
  atomic_flag gate;
  vsnd_output *output;
  int32_t next;
  // Somebody mixes. Only an output with the newest `turn` may: one that closes has an old one.
  atomic_flag busy;
  atomic_int turn;
  letter listener; // place, ahead, right
  _Atomic int64_t time, starved;
  atomic_int over; // whether voices are over whose slots nobody took back yet
  group groups[VSND_GROUPS];
  group all;
  // The mixing side's. `clock`: the first frame of the block mixed next. `out`: the block given out now,
  // `left` frames of it to go; `ahead`: the one after it, which the limiter must know.
  int64_t clock;
  float ear[LETTER]; // `listener` as last read
  uint32_t ear_seen;
  int32_t left, primed;
  float out[VSND_BLOCK * 2], ahead[VSND_BLOCK * 2];
  float need, limit; // of `ahead`; at the seam before it
  // What was given out last, and how many frames in all: those begun, and those done.
  _Atomic int64_t keeping, kept;
  _Atomic float recent[VSND_KEPT * 2];
  int32_t count;
  voice voices[];
};

static inline float get(const _Atomic float *p) {
  return atomic_load_explicit((_Atomic float *)p, memory_order_relaxed);
}
static inline void put(_Atomic float *p, double v) {
  atomic_store_explicit(p, (float)v, memory_order_relaxed);
}

// Whoever has `busy`: at most VSND_KEPT frames, given out now. NULL: silence.
static inline void keep(vsnd_mixer *m, const float *out, int64_t frames) {
  const int64_t at = atomic_load_explicit(&m->kept, memory_order_relaxed);
  atomic_store_explicit(&m->keeping, at + frames, memory_order_relaxed);
  atomic_thread_fence(memory_order_release);
  for (int64_t i = 0; i < frames * 2; i++) {
    put(&m->recent[(at * 2 + i) & (VSND_KEPT * 2 - 1)], out ? out[i] : 0);
  }
  atomic_store_explicit(&m->kept, at + frames, memory_order_release);
}

static inline void post(letter *l, const double *f, int n) {
  unsigned turn = atomic_load_explicit(&l->turn, memory_order_relaxed);
  atomic_store_explicit(&l->turn, turn + 1, memory_order_relaxed);
  atomic_thread_fence(memory_order_release);
  for (int i = 0; i < n; i++) {
    put(&l->f[i], f[i]);
  }
  atomic_store_explicit(&l->turn, turn + 2, memory_order_release);
}
// Whether there is a new one, whole: then it is in `f`.
static inline int fetched(letter *l, uint32_t *seen, float *f, int n) {
  float read[LETTER];
  unsigned turn = atomic_load_explicit(&l->turn, memory_order_acquire);
  if (turn == *seen || turn & 1) {
    return 0;
  }
  for (int i = 0; i < n; i++) {
    read[i] = get(&l->f[i]);
  }
  atomic_thread_fence(memory_order_acquire);
  if (atomic_load_explicit(&l->turn, memory_order_relaxed) != turn) {
    return 0;
  }
  memcpy(f, read, sizeof *f * (size_t)n);
  *seen = turn;
  return 1;
}

#endif
