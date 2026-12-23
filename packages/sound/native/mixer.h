// What the two sides of a mixer share, and how. No lock is between them, and nothing is made or freed on
// the audio thread's side:
// - A voice is a slot of a fixed table. `state` says whose it is; everything else in it that isn't atomic
//   belongs to that side alone. The game's side fills a FREE slot and sets READY (release); the audio
//   thread, having seen that (acquire), owns it until it sets OVER; only then does the game's side let go
//   of the samples.
// - What can change while it plays is atomic, a value by itself: the audio thread takes the newest at each
//   block. Nothing queues up, so nothing can overflow while no device runs.
// - A stream is a ring with one writer and one reader, each with a count of its own.
#ifndef VSND_MIXER_H
#define VSND_MIXER_H

#include <stdatomic.h>
#include <string.h>

#include "sound.h"

// The device, each OS's own (native/<os>): what `vsnd_start_output` and the others do.
typedef struct vsnd_output vsnd_output;
// It mixes by `vsnd_mix_live` with `turn`, holds the mixer until it lets go of it (`vsnd_mixer_drop`), and
// closes without keeping anybody waiting: a device can take seconds to open. `opening`: tests, how many.
vsnd_output *vsnd_output_open(vsnd_mixer *m, int32_t turn, int32_t silent, double opening);
void vsnd_output_close(vsnd_output *o);
int32_t vsnd_output_heard(vsnd_output *o);
void vsnd_output_break(vsnd_output *o, int32_t refusals, int32_t deaf);
// Lets another thread go first.
void vsnd_yield(void);

void vsnd_mixer_drop(vsnd_mixer *m);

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

// A volume on its way: `wish` is a target and the seconds to get there, two floats in one word, so that
// they are read together.
typedef struct {
  _Atomic uint64_t wish;
  // The audio thread's.
  uint64_t seen;
  float now, to, step;
  int32_t blocks;
} glide;

typedef union {
  uint64_t bits;
  float f[2];
} two;

enum { FREE, READY, OVER };

typedef struct {
  atomic_int state;
  uint32_t turn; // the game's: which use of the slot this is
  // Atomic: the game's side writes, the audio thread reads. `stop`: seconds to go down in, -1 none.
  _Atomic float pitch, pan, x, y, z, stop;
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
  // of its beginning's fade is done, 0 to 1; `run`: 0 silent (paused, stopped) to 1; `way`: from the
  // sound's channels to left and right; `gain`: what the last block ended with.
  int64_t place, base, step;
  int32_t begun, looped;
  float come, run, way[4], gain[4];
} voice;

typedef struct {
  glide volume;
  atomic_int paused;
  float before, now; // the last block's end, and this one's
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
  _Atomic float ear[9]; // place, ahead, right
  _Atomic int64_t time, starved;
  group groups[VSND_GROUPS];
  group all;
  // The mixing side's. `clock`: the first frame of the block mixed next. `out`: the block given out now,
  // `left` frames of it to go; `ahead`: the one after it, which the limiter must know.
  int64_t clock;
  int32_t left, primed;
  float out[VSND_BLOCK * 2], ahead[VSND_BLOCK * 2];
  float need, limit; // of `ahead`; at the seam before it
  int32_t count;
  voice voices[];
};

static inline float get(const _Atomic float *p) {
  return atomic_load_explicit((_Atomic float *)p, memory_order_relaxed);
}
static inline void put(_Atomic float *p, double v) {
  atomic_store_explicit(p, (float)v, memory_order_relaxed);
}

#endif
