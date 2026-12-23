// The audio thread's side. It must be done in time, whatever the rest of the program does: nothing here
// locks, waits, allocates, frees, or calls anything but the C library's sines, roots and copies.
#include <math.h>

#include "mixer.h"

#define ONE ((int64_t)1 << 32)

// What is louder than 1 is turned down to this.
static const float CEILING = 0.999f;
// The limiter lets go within about 0.15 s.
static const float RELEASE = (float)VSND_BLOCK / VSND_RATE / 0.15f;
// A pause and its end, a hole in a stream: seconds.
static const float QUICK = 0.005f;
// To where a fade begins, when that is elsewhere than the volume is.
static const float LEAD = 0.01f;
// How much of the way to its new place a sound goes in a block.
static const float MOVE = 0.4f;

static float lerp(float a, float b, float t) { return a + (b - a) * t; }

// How much of a rise or fall of `seconds` is done in a block.
static float part(float seconds) {
  float blocks = seconds * VSND_RATE / VSND_BLOCK;
  return blocks > 1 ? 1 / blocks : 1;
}

static int32_t blocks_of(float seconds) {
  return (int32_t)fmaxf(1, ceilf(seconds * VSND_RATE / VSND_BLOCK));
}

// The volume at the end of this block. `silent`: nothing of what it is for is heard, so it may jump.
static float glide_on(glide *g, int silent) {
  float w[3];
  if (fetched(&g->wish, &g->seen, w, 3)) {
    g->to = w[0];
    g->blocks = blocks_of(w[1]);
    g->from = w[2];
    g->lead = 0;
    if (g->from >= 0 && silent) {
      g->now = g->from;
    } else if (g->from >= 0 && g->from != g->now) {
      g->lead = blocks_of(LEAD);
      g->step = (g->from - g->now) / g->lead;
    }
    if (!g->lead) {
      g->step = (g->to - g->now) / g->blocks;
    }
  }
  if (g->lead > 0) {
    g->now = --g->lead ? g->now + g->step : g->from;
    g->step = g->lead ? g->step : (g->to - g->now) / g->blocks;
  } else if (g->blocks > 0) {
    g->now = --g->blocks ? g->now + g->step : g->to;
  }
  return g->now;
}

// From the sound's channels to left and right: `way` 0 and 1 are the first's (or the only one's), 2 and 3
// the second's.
static void aim(const vsnd_mixer *m, const voice *v, float way[4]) {
  const float HALF = 1.57079632679489662f; // of pi
  float pan = get(&v->pan), loud = 1;
  int two = v->channels == 2;
  if (v->placed) {
    const float *ear = m->ear;
    float x = v->spot[0] - ear[0], y = v->spot[1] - ear[1], z = v->spot[2] - ear[2];
    float far = sqrtf(x * x + y * y + z * z);
    float part = far / v->far, edge = 1 - part * part * part * part;
    // Half as loud at twice the distance, and down to nothing at `far`.
    loud = part < 1 ? v->near / fmaxf(far, v->near) * edge * edge : 0;
    pan = 0;
    if (far > 0) {
      // Near the head the side means less; the far ear always hears something, and what is behind sounds
      // a little less.
      float close = fminf(1, far / v->near);
      float behind = fmaxf(0, -(x * ear[3] + y * ear[4] + z * ear[5]) / far);
      pan = (x * ear[6] + y * ear[7] + z * ear[8]) / far * close * 0.85f;
      loud *= 1 - 0.25f * behind * close;
    }
    pan = fmaxf(-1, fminf(1, pan));
    if (two) {
      loud *= 0.5f; // both channels from the one place
    }
  }
  if (!two || v->placed) {
    float a = (pan + 1) * 0.5f * HALF;
    way[0] = way[2] = fmaxf(0, cosf(a)) * loud;
    way[1] = way[3] = sinf(a) * loud;
  } else if (pan <= 0) {
    // The right channel wanders to the left.
    way[0] = 1, way[1] = 0;
    way[2] = sinf(-pan * HALF), way[3] = fmaxf(0, cosf(pan * HALF));
  } else {
    way[0] = fmaxf(0, cosf(pan * HALF)), way[1] = sinf(pan * HALF);
    way[2] = 0, way[3] = 1;
  }
}

// The value between b and c, `t` of the way, with their neighbours (Hermite).
static inline float between(float a, float b, float c, float d, float t) {
  float c1 = (c - a) * 0.5f, c3 = (d - a) * 0.5f + (b - c) * 1.5f;
  float c2 = a - b * 2.5f + c * 2 - d * 0.5f;
  return ((c3 * t + c2) * t + c1) * t + b;
}

// One frame of the sound, wherever it is: around the loop's ends, in the ring, silence outside.
static inline float at(const voice *v, int64_t frame, int64_t end, int channel) {
  if (v->to) {
    int64_t length = v->to - v->from;
    if (frame >= v->to) {
      frame = v->from + (frame - v->to) % length;
    } else if (v->looped && frame < v->from) {
      frame = v->to - 1 - (v->from - 1 - frame) % length;
    }
  }
  return frame < 0 || frame >= end ? 0 : v->samples[(frame & v->mask) * v->channels + channel];
}

// The next `n` frames of the sound at `step` each into `into`, a channel after the other.
static void fetch(voice *v, float into[2][VSND_BLOCK], int n, int64_t step, int64_t end) {
  const int channels = v->channels;
  // Loop or not, frames from 1 on and up to 3 before the end lie side by side.
  const int64_t last = v->to ? v->to : end;
  int i = 0;
  while (i < n) {
    if (v->to && v->place >= v->to * ONE) {
      v->place -= (v->place / ONE - v->to) / (v->to - v->from) * (v->to - v->from) * ONE +
                  (v->to - v->from) * ONE;
      v->looped = 1;
    }
    int64_t frame = v->place >> 32;
    int64_t first = frame - 1, room = last - 3 - frame;
    if (v->mask != -1) {
      int64_t ring = v->mask + 1 - (first & v->mask) - 4;
      room = room < ring ? room : ring;
    }
    if (first < (v->looped ? v->from : 0) || room <= 0) {
      for (int c = 0; c < channels; c++) {
        into[c][i] = between(at(v, frame - 1, end, c), at(v, frame, end, c), at(v, frame + 1, end, c),
                             at(v, frame + 2, end, c), (float)(uint32_t)v->place * 0x1p-32f);
      }
      v->place += step;
      i++;
      continue;
    }
    const float *from = v->samples + (first & v->mask) * channels;
    int64_t place = v->place - first * ONE;
    int64_t most = (room * ONE - (v->place & (ONE - 1))) / step + 1;
    int run = most < n - i ? (int)most : n - i;
    if (step == ONE && !(place & (ONE - 1))) {
      for (int c = 0; c < channels; c++) {
        const float *f = from + channels + c;
        float *o = into[c] + i;
        if (channels == 1) {
          memcpy(o, f, sizeof *o * run);
        } else {
          for (int k = 0; k < run; k++) {
            o[k] = f[k * 2];
          }
        }
      }
      place += run * ONE;
    } else {
      for (int c = 0; c < channels; c++) {
        float *o = into[c] + i;
        int64_t p = place;
        for (int k = 0; k < run; k++, p += step) {
          const float *f = from + ((p >> 32) - 1) * channels + c;
          o[k] = between(f[0], f[channels], f[2 * channels], f[3 * channels],
                         (float)(uint32_t)p * 0x1p-32f);
        }
      }
      place += run * step;
    }
    v->place = place + first * ONE;
    i += run;
  }
}

static void end(vsnd_mixer *m, voice *v) {
  if (v->stream) {
    atomic_store_explicit(&v->stream->over, 1, memory_order_release);
  }
  atomic_store_explicit(&v->state, OVER, memory_order_release);
  atomic_store_explicit(&m->over, 1, memory_order_release);
}

static void play(vsnd_mixer *m, voice *v) {
  const float stop = get(&v->stop);
  const float level = glide_on(&v->volume, !v->begun || v->run == 0);
  fetched(&v->where, &v->seen, v->spot, 3);
  int skip = 0;
  if (!v->begun) {
    if (stop >= 0) {
      end(m, v);
      return;
    }
    if (v->start >= m->clock + VSND_BLOCK) {
      return;
    }
    skip = v->start > m->clock ? (int)(v->start - m->clock) : 0;
  }
  int64_t step = (int64_t)((double)get(&v->pitch) * v->rate / VSND_RATE * (double)ONE);
  // How far the sound goes: known, or as far as it was written.
  int64_t frames = v->frames;
  int hungry = 0;
  if (v->stream) {
    int64_t all = atomic_load_explicit(&v->stream->all, memory_order_acquire);
    const int64_t far = (int64_t)1 << 24; // a multiple of each ring's size
    if (v->place >= far * ONE) {
      v->place -= far * ONE;
      v->base += far;
    }
    frames = atomic_load_explicit(&v->stream->written, memory_order_acquire) - v->base;
    // Less than three blocks' worth: it goes down in two, and the last block saw that there were three.
    hungry = all < 0 && frames - (v->place >> 32) < ((step * VSND_BLOCK) >> 32) * 3 + 8;
    if (hungry && v->begun && v->step < step) {
      step = v->step; // so there were, at the pitch it had: the new one waits
    }
  }
  v->step = step;
  group *g = &m->groups[v->group];
  const int paused = atomic_load_explicit(&v->paused, memory_order_relaxed) ||
                     atomic_load_explicit(&g->paused, memory_order_relaxed) ||
                     atomic_load_explicit(&m->all.paused, memory_order_relaxed);
  const int held = hungry || paused;
  if (!v->begun && held) {
    return; // it begins when it may, at its full volume
  }
  const float run = v->run, come = v->come;
  // Told to end while it is silent it is over, and so is one on its way out that has nothing to read. But
  // one that was paused on its way out goes on from there.
  if (run == 0 && stop >= 0 && (stop != v->told || (hungry && !paused))) {
    end(m, v);
    return;
  }
  v->told = stop;
  if (held) {
    v->run = fmaxf(0, run - part(QUICK));
    if (hungry && run > 0 && v->run == 0) {
      atomic_fetch_add_explicit(&m->starved, 1, memory_order_relaxed);
    }
  } else {
    v->run = fminf(1, run + part(QUICK));
    v->come = fminf(1, come + part(v->rise));
  }
  if (run == 0 && v->run == 0) {
    return;
  }
  if (stop >= 0) {
    v->leave = fmaxf(0, v->leave - part(stop));
  }

  float want[4], gain[4];
  aim(m, v, want);
  // The second channel's part counts only when there is one.
  const int ways = v->channels * 2;
  float heard = 0;
  for (int i = 0; i < ways; i++) {
    float d = want[i] - v->way[i];
    v->way[i] = !v->begun || fabsf(d) < 1e-4f ? want[i] : v->way[i] + d * MOVE;
    gain[i] = v->way[i] * level * v->come * v->run * v->leave * g->now * m->all.now;
    if (!v->begun) {
      v->gain[i] = v->way[i] * level * come * run * g->before * m->all.before;
    }
    heard = fmaxf(heard, fmaxf(fabsf(gain[i]), fabsf(v->gain[i])));
  }
  v->begun = 1;

  const int n = VSND_BLOCK - skip;
  if (heard < 1e-6f) {
    // Too far away or turned down: its time goes on, for next to nothing.
    v->place += step * n;
    if (v->to && v->place >= v->to * ONE) {
      int64_t length = (v->to - v->from) * ONE;
      v->place = v->from * ONE + (v->place - v->to * ONE) % length;
      v->looped = 1;
    }
  } else {
    g->loud = m->all.loud = 1;
    float in[2][VSND_BLOCK];
    fetch(v, in, n, step, frames);
    float *restrict out = m->ahead + skip * 2;
    const float by = 1.0f / n;
    const float ll = v->gain[0], lr = v->gain[1];
    const float dll = (gain[0] - ll) * by, dlr = (gain[1] - lr) * by;
    if (v->channels == 1) {
      for (int i = 0; i < n; i++) {
        float t = (float)(i + 1);
        out[i * 2] += in[0][i] * (ll + dll * t);
        out[i * 2 + 1] += in[0][i] * (lr + dlr * t);
      }
    } else {
      const float rl = v->gain[2], rr = v->gain[3];
      const float drl = (gain[2] - rl) * by, drr = (gain[3] - rr) * by;
      for (int i = 0; i < n; i++) {
        float t = (float)(i + 1);
        out[i * 2] += in[0][i] * (ll + dll * t) + in[1][i] * (rl + drl * t);
        out[i * 2 + 1] += in[0][i] * (lr + dlr * t) + in[1][i] * (rr + drr * t);
      }
    }
  }
  memcpy(v->gain, gain, sizeof *gain * ways);
  int64_t frame = v->place >> 32;
  atomic_store_explicit(&v->at, v->base + frame, memory_order_relaxed);
  if (v->stream) {
    // One is kept, for the value between it and the next.
    atomic_store_explicit(&v->stream->read, v->base + (frame > 0 ? frame - 1 : 0), memory_order_release);
  }
  if (v->leave == 0 || (!v->to && !hungry && frame >= frames)) {
    end(m, v);
  }
}

static void group_on(group *g) {
  const int silent = !g->loud;
  g->loud = 0;
  g->before = g->now;
  g->now = glide_on(&g->volume, silent);
  if (silent) {
    g->before = g->now;
  }
}

// Mixes the next block behind `out`, and has the limiter make `out` ready to give out.
static void block(vsnd_mixer *m) {
  memcpy(m->out, m->ahead, sizeof m->out);
  memset(m->ahead, 0, sizeof m->ahead);
  fetched(&m->listener, &m->ear_seen, m->ear, LETTER);
  group_on(&m->all);
  for (int i = 0; i < VSND_GROUPS; i++) {
    group_on(&m->groups[i]);
  }
  for (int i = 0; i < m->count; i++) {
    if (atomic_load_explicit(&m->voices[i].state, memory_order_acquire) == READY) {
      play(m, &m->voices[i]);
    }
  }
  m->clock += VSND_BLOCK;

  float peak = 0;
  for (int i = 0; i < VSND_BLOCK * 2; i++) {
    float a = fabsf(m->ahead[i]);
    peak = a > peak ? a : peak;
  }
  // At each seam between two blocks the gain is no more than either of them bears, and it goes straight
  // from seam to seam: so no sample is ever too loud, and the gain has no corner sharp enough to hear.
  const float need = peak > 1 ? CEILING / peak : 1;
  const float before = m->limit;
  float after = before + (1 - before) * RELEASE;
  after = after > 0.9999f ? 1 : after;
  after = fminf(after, fminf(m->need, need));
  m->need = need;
  m->limit = after;
  if (before < 1 || after < 1) {
    for (int i = 0; i < VSND_BLOCK; i++) {
      float by = lerp(before, after, (float)(i + 1) / VSND_BLOCK);
      m->out[i * 2] *= by;
      m->out[i * 2 + 1] *= by;
    }
  }
}

static void mix(vsnd_mixer *m, float *out, int64_t frames) {
  if (!m->primed) {
    // The first block of all goes ahead, so that the first sound begins with the first frame.
    m->primed = 1;
    block(m);
  }
  for (int64_t done = 0; done < frames;) {
    if (!m->left) {
      block(m);
      m->left = VSND_BLOCK;
    }
    int64_t n = frames - done < m->left ? frames - done : m->left;
    memcpy(out + done * 2, m->out + (VSND_BLOCK - m->left) * 2, sizeof *out * 2 * n);
    keep(m, out + done * 2, n);
    done += n;
    m->left -= n;
  }
  atomic_fetch_add_explicit(&m->time, frames, memory_order_relaxed);
}

int32_t vsnd_mix_live(vsnd_mixer *m, int32_t turn, float *out, int64_t frames) {
  int32_t mixed = 0;
  if (!atomic_flag_test_and_set_explicit(&m->busy, memory_order_acquire)) {
    // Looked at with `busy` taken: who raises the turn and then sees `busy` free knows that we are done.
    mixed = atomic_load_explicit(&m->turn, memory_order_relaxed) == turn;
    if (mixed) {
      mix(m, out, frames);
    }
    atomic_flag_clear_explicit(&m->busy, memory_order_release);
  }
  if (!mixed) {
    memset(out, 0, sizeof *out * 2 * frames);
  }
  return mixed;
}

enum { LAST = 0, FROM = 2, COME = 4, GO = 5 };
static const float EDGE = 1.0f / 256; // some 5 ms

int32_t vsnd_mix_out(vsnd_mixer *m, int32_t turn, float seam[VSND_SEAM], float *out, int64_t frames) {
  int32_t mixed = vsnd_mix_live(m, turn, out, frames);
  if (!mixed && seam[COME] > 0) {
    // It was the wave until now: from its last value down.
    seam[FROM] = seam[LAST], seam[FROM + 1] = seam[LAST + 1];
    seam[COME] = 0, seam[GO] = 1;
  }
  const int32_t sounds = mixed || seam[GO] > 0;
  for (int64_t i = 0; i < frames && (seam[GO] > 0 || (mixed && seam[COME] < 1)); i++) {
    seam[COME] = mixed ? fminf(1, seam[COME] + EDGE) : 0;
    seam[GO] = fmaxf(0, seam[GO] - EDGE);
    for (int c = 0; c < 2; c++) {
      out[i * 2 + c] = out[i * 2 + c] * seam[COME] + seam[FROM + c] * seam[GO];
    }
  }
  if (frames > 0) {
    memcpy(&seam[LAST], out + (frames - 1) * 2, sizeof *out * 2);
  }
  return sounds;
}
