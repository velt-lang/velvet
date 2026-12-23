// The game's side of the mixer: what may allocate, free and wait. Its threads take turns at the gate; the
// audio thread never comes near it.
#include <math.h>
#include <stdlib.h>

#include "mixer.h"

// Loud beyond all measure is as good as this: the mix of all voices at their loudest stays a number. And
// what nobody could ever hear is silence: an x86 takes many times as long for the smallest numbers there
// are, which a decoder leaves in what fades out.
static float clean(float s) {
  const float MOST = 1e6f, LEAST = 1e-15f;
  return isfinite(s) && fabsf(s) >= LEAST ? fmaxf(-MOST, fminf(MOST, s)) : 0;
}

// Tests: how many sounds and streams hold memory.
static atomic_int living;
int32_t vsnd_test_living(void) { return atomic_load(&living); }

vsnd_data *vsnd_data_new(const float *samples, int64_t frames, int32_t channels, double rate) {
  vsnd_data *d = malloc(sizeof *d + sizeof(float) * (size_t)(frames * channels));
  if (!d) {
    return NULL;
  }
  atomic_init(&d->users, 1);
  atomic_fetch_add(&living, 1);
  d->channels = channels;
  d->rate = rate;
  d->frames = frames;
  for (int64_t i = 0; i < frames * channels; i++) {
    d->samples[i] = clean(samples[i]);
  }
  return d;
}
void vsnd_data_free(vsnd_data *d) {
  if (atomic_fetch_sub(&d->users, 1) == 1) {
    free(d);
    atomic_fetch_sub(&living, 1);
  }
}

vsnd_stream *vsnd_stream_new(int32_t channels, double rate) {
  int64_t size = 16384;
  while (size < rate) {
    size *= 2;
  }
  vsnd_stream *s = calloc(1, sizeof *s + sizeof(float) * (size_t)(size * channels));
  if (!s) {
    return NULL;
  }
  atomic_init(&s->users, 1);
  atomic_fetch_add(&living, 1);
  atomic_init(&s->all, -1);
  s->channels = channels;
  s->rate = rate;
  s->size = size;
  return s;
}
int64_t vsnd_stream_room(vsnd_stream *s) {
  if (atomic_load_explicit(&s->over, memory_order_acquire)) {
    return -1;
  }
  int64_t written = atomic_load_explicit(&s->written, memory_order_relaxed);
  return s->size - (written - atomic_load_explicit(&s->read, memory_order_acquire));
}
void vsnd_stream_write(vsnd_stream *s, const float *samples, int64_t frames) {
  int64_t at = atomic_load_explicit(&s->written, memory_order_relaxed);
  for (int64_t i = 0; i < frames * s->channels; i++) {
    s->samples[(at * s->channels + i) & (s->size * s->channels - 1)] = clean(samples[i]);
  }
  atomic_store_explicit(&s->written, at + frames, memory_order_release);
}
void vsnd_stream_end(vsnd_stream *s) {
  atomic_store_explicit(&s->all, atomic_load_explicit(&s->written, memory_order_relaxed),
                        memory_order_release);
}
void vsnd_stream_free(vsnd_stream *s) {
  if (atomic_fetch_sub(&s->users, 1) == 1) {
    free(s);
    atomic_fetch_sub(&living, 1);
  }
}

static int32_t bytes_of(int32_t kind) {
  static const int32_t bytes[] = {1, 2, 3, 4, 4, 8};
  return bytes[kind];
}
static float sample(const uint8_t *b, int32_t kind) {
  uint32_t u = 0;
  float f;
  double d;
  switch (kind) {
    case VSND_U8:
      return ((float)b[0] - 128) / 128;
    case VSND_S16:
      return (int16_t)(b[0] | b[1] << 8) * 0x1p-15f;
    case VSND_S24:
      u = (uint32_t)b[0] << 8 | (uint32_t)b[1] << 16 | (uint32_t)b[2] << 24;
      return (float)(int32_t)u * 0x1p-31f;
    case VSND_S32:
      memcpy(&u, b, 4);
      return (float)(int32_t)u * 0x1p-31f;
    case VSND_F32:
      memcpy(&f, b, 4);
      return f;
    default:
      memcpy(&d, b, 8);
      return (float)d;
  }
}
void vsnd_unpack(const uint8_t *bytes, int32_t kind, int32_t channels, int64_t frames, float *samples) {
  const int32_t each = bytes_of(kind);
  float frame[VSND_CHANNELS];
  for (int64_t i = 0; i < frames; i++) {
    for (int32_t c = 0; c < channels; c++) {
      frame[c] = sample(bytes + (i * channels + c) * each, kind);
    }
    vsnd_fold(frame, channels, 0, 1, 1, samples + i * (channels > 2 ? 2 : channels));
  }
}
void vsnd_fold(const float *from, int32_t channels, int32_t left, int32_t right, int64_t frames,
               float *to) {
  if (channels <= 2) {
    memmove(to, from, sizeof *to * (size_t)(frames * channels));
    return;
  }
  for (int64_t i = 0; i < frames; i++, from += channels, to += 2) {
    float middle = 0;
    for (int32_t c = 0; c < channels; c++) {
      middle += c == left || c == right ? 0 : from[c] * 0.5f;
    }
    float l = from[left] + middle, r = from[right] + middle;
    to[0] = l, to[1] = r;
  }
}

static void enter(vsnd_mixer *m) {
  while (atomic_flag_test_and_set_explicit(&m->gate, memory_order_acquire)) {
    vsnd_yield();
  }
}
static void leave(vsnd_mixer *m) { atomic_flag_clear_explicit(&m->gate, memory_order_release); }

static void wish(glide *g, double volume, double seconds, double from) {
  post(&g->wish, (double[]){volume, seconds, from}, 3);
}
static void glide_at(glide *g, double volume) {
  wish(g, volume, 0, -1);
  g->seen = atomic_load_explicit(&g->wish.turn, memory_order_relaxed);
  g->now = g->to = (float)volume;
  g->lead = g->blocks = 0;
}

vsnd_mixer *vsnd_mixer_new(int32_t voices) {
  vsnd_mixer *m = calloc(1, sizeof *m + sizeof(voice) * (size_t)voices);
  if (!m) {
    return NULL;
  }
  atomic_init(&m->users, 1);
  m->count = voices;
  m->need = m->limit = 1;
  m->ear[5] = -1; // looks along -z, x to the right
  m->ear[6] = 1;
  for (int i = 0; i <= VSND_GROUPS; i++) {
    group *g = i < VSND_GROUPS ? &m->groups[i] : &m->all;
    glide_at(&g->volume, 1);
    g->before = g->now = 1;
  }
  return m;
}

static int state_of(voice *v) { return atomic_load_explicit(&v->state, memory_order_acquire); }

// Takes back the slot of a voice that is over.
static void clear(voice *v) {
  if (v->data) {
    vsnd_data_free(v->data);
  }
  if (v->stream) {
    vsnd_stream_free(v->stream);
  }
  v->data = NULL;
  v->stream = NULL;
  atomic_store_explicit(&v->state, FREE, memory_order_relaxed);
}

// Takes back all of them, with the gate taken. A look at one number when there are none.
static void clear_over(vsnd_mixer *m) {
  if (!atomic_exchange_explicit(&m->over, 0, memory_order_acquire)) {
    return;
  }
  for (int i = 0; i < m->count; i++) {
    if (state_of(&m->voices[i]) == OVER) {
      clear(&m->voices[i]);
    }
  }
}
void vsnd_mixer_tidy(vsnd_mixer *m) {
  if (!atomic_flag_test_and_set_explicit(&m->gate, memory_order_acquire)) {
    clear_over(m);
    leave(m);
  }
}

void vsnd_mixer_drop(vsnd_mixer *m) {
  if (atomic_fetch_sub(&m->users, 1) != 1) {
    return;
  }
  for (int i = 0; i < m->count; i++) {
    clear(&m->voices[i]);
  }
  free(m);
}
void vsnd_mixer_free(vsnd_mixer *m) {
  vsnd_stop_output(m);
  // An output may still be closing: who plays a stream must hear of it now.
  enter(m);
  for (int i = 0; i < m->count; i++) {
    if (m->voices[i].stream) {
      atomic_store_explicit(&m->voices[i].stream->over, 1, memory_order_release);
    }
  }
  leave(m);
  vsnd_mixer_drop(m);
}

void vsnd_start_output(vsnd_mixer *m, int32_t how, double opening) {
  enter(m);
  if (!m->output) {
    atomic_fetch_add(&m->users, 1);
    m->output = vsnd_output_open(m, atomic_load(&m->turn), how, opening);
    if (!m->output) {
      atomic_fetch_sub(&m->users, 1); // never the last: the caller has one
    }
  }
  leave(m);
}
void vsnd_stop_output(vsnd_mixer *m) {
  enter(m);
  if (m->output) {
    atomic_fetch_add(&m->turn, 1);
    // The block that is being mixed is the last.
    while (atomic_flag_test_and_set_explicit(&m->busy, memory_order_acquire)) {
      vsnd_yield();
    }
    // Nothing is heard from now on.
    keep(m, NULL, VSND_KEPT);
    atomic_flag_clear_explicit(&m->busy, memory_order_release);
    vsnd_output_close(m->output);
    m->output = NULL;
  }
  leave(m);
}
int32_t vsnd_heard(vsnd_mixer *m) {
  enter(m);
  int32_t heard = m->output && vsnd_output_heard(m->output);
  leave(m);
  return heard;
}
double vsnd_latency(vsnd_mixer *m) {
  enter(m);
  double latency = m->output ? vsnd_output_latency(m->output) : 0;
  leave(m);
  return latency;
}
void vsnd_test_break(vsnd_mixer *m, int32_t refusals, int32_t deaf) {
  enter(m);
  if (m->output) {
    vsnd_output_break(m->output, refusals, deaf);
  }
  leave(m);
}

void vsnd_mix(vsnd_mixer *m, float *out, int64_t frames) {
  while (!vsnd_mix_live(m, atomic_load(&m->turn), out, frames)) {
    vsnd_yield();
  }
  vsnd_mixer_tidy(m);
}
void vsnd_recent(vsnd_mixer *m, float *out, int64_t frames, int64_t back) {
  // So far from being written over that a device takes 40 ms to get there.
  const int64_t most = VSND_KEPT - frames - 2048;
  back = back < 0 ? 0 : back > most ? most : back;
  int64_t from = 0;
  do {
    from = atomic_load_explicit(&m->kept, memory_order_acquire) - back - frames;
    for (int64_t i = 0; i < frames * 2; i++) {
      out[i] = get(&m->recent[(from * 2 + i) & (VSND_KEPT * 2 - 1)]);
    }
    atomic_thread_fence(memory_order_acquire);
    // Overtaken: again, with what is newest now.
  } while (atomic_load_explicit(&m->keeping, memory_order_relaxed) - from > VSND_KEPT);
}
int64_t vsnd_time(vsnd_mixer *m) { return atomic_load_explicit(&m->time, memory_order_relaxed); }
int64_t vsnd_starved(vsnd_mixer *m) {
  return atomic_load_explicit(&m->starved, memory_order_relaxed);
}

int32_t vsnd_playing(vsnd_mixer *m) {
  int32_t n = 0;
  enter(m);
  for (int i = 0; i < m->count; i++) {
    n += state_of(&m->voices[i]) == READY;
  }
  leave(m);
  return n;
}

int64_t vsnd_play(vsnd_mixer *m, vsnd_data *d, vsnd_stream *s, const vsnd_how *how) {
  enter(m);
  clear_over(m);
  voice *v = NULL;
  int32_t slot = 0;
  for (int i = 0; i < m->count && !v; i++) {
    slot = m->next;
    m->next = (m->next + 1) % m->count;
    v = state_of(&m->voices[slot]) == FREE ? &m->voices[slot] : NULL;
  }
  if (!v) {
    leave(m);
    return 0;
  }
  v->turn = v->turn % 0x3fffffff + 1;
  put(&v->pitch, how->pitch);
  put(&v->pan, how->pan);
  post(&v->where, (double[]){how->x, how->y, how->z}, 3);
  fetched(&v->where, &v->seen, v->spot, 3);
  put(&v->stop, -1);
  atomic_store_explicit(&v->paused, how->paused, memory_order_relaxed);
  atomic_store_explicit(&v->at, how->from, memory_order_relaxed);
  glide_at(&v->volume, how->volume);
  v->data = d;
  v->stream = s;
  atomic_fetch_add(d ? &d->users : &s->users, 1);
  v->samples = d ? d->samples : s->samples;
  v->mask = d ? -1 : s->size - 1;
  v->frames = d ? d->frames : 0;
  v->channels = d ? d->channels : s->channels;
  v->rate = (float)(d ? d->rate : s->rate);
  v->from = how->loop_from;
  v->to = how->loop_to;
  v->start = how->at;
  v->group = how->group;
  v->placed = how->placed;
  // Over 0 as a float too: the distance is divided by it.
  v->near = fmaxf((float)how->full, 1e-30f);
  v->far = (float)how->gone;
  // Beyond its end is at its end.
  v->place = (d && how->from > d->frames ? d->frames : how->from) * ((int64_t)1 << 32);
  v->base = v->step = 0;
  v->begun = v->looped = 0;
  // Begun in its middle a sound jumps from silence into a wave: that is a click.
  v->rise = how->fade > 0 ? (float)how->fade : 0.002f;
  v->come = how->fade > 0 || how->from > 0 ? 0 : 1;
  v->run = v->leave = 1;
  v->told = -1;
  int64_t name = ((int64_t)v->turn << 32) | slot;
  atomic_store_explicit(&v->state, READY, memory_order_release);
  leave(m);
  return name;
}

// The voice's slot, with the gate taken, or NULL when the voice is over.
static voice *find(vsnd_mixer *m, int64_t name) {
  enter(m);
  voice *v = &m->voices[name & 0xffffffff];
  if (name && v->turn == name >> 32 && state_of(v) == READY) {
    return v;
  }
  leave(m);
  return NULL;
}
#define WITH(m, name, what)  \
  voice *v = find(m, name);  \
  if (v) {                   \
    what;                    \
    leave(m);                \
  }

int32_t vsnd_voice_playing(vsnd_mixer *m, int64_t voice_) {
  int32_t yes = 0;
  WITH(m, voice_, yes = 1)
  return yes;
}
int64_t vsnd_voice_at(vsnd_mixer *m, int64_t voice_) {
  int64_t at = -1;
  WITH(m, voice_, at = atomic_load_explicit(&v->at, memory_order_relaxed))
  return at;
}
void vsnd_voice_volume(vsnd_mixer *m, int64_t voice_, double volume, double seconds, double from) {
  WITH(m, voice_, wish(&v->volume, volume, seconds, from))
}
void vsnd_voice_pitch(vsnd_mixer *m, int64_t voice_, double pitch) {
  WITH(m, voice_, put(&v->pitch, pitch))
}
void vsnd_voice_pan(vsnd_mixer *m, int64_t voice_, double pan) {
  WITH(m, voice_, put(&v->pan, pan))
}
void vsnd_voice_place(vsnd_mixer *m, int64_t voice_, double x, double y, double z) {
  double where[] = {x, y, z};
  WITH(m, voice_, post(&v->where, where, 3))
}
void vsnd_voice_pause(vsnd_mixer *m, int64_t voice_, int32_t paused) {
  WITH(m, voice_, atomic_store_explicit(&v->paused, paused, memory_order_relaxed))
}
void vsnd_voice_stop(vsnd_mixer *m, int64_t voice_, double seconds) {
  WITH(m, voice_, put(&v->stop, seconds))
}

static group *group_of(vsnd_mixer *m, int32_t i) { return i < 0 ? &m->all : &m->groups[i]; }
void vsnd_group_volume(vsnd_mixer *m, int32_t group_, double volume, double seconds, double from) {
  enter(m);
  wish(&group_of(m, group_)->volume, volume, seconds, from);
  leave(m);
}
void vsnd_group_pause(vsnd_mixer *m, int32_t group_, int32_t paused) {
  atomic_store_explicit(&group_of(m, group_)->paused, paused, memory_order_relaxed);
}

void vsnd_listener(vsnd_mixer *m, double x, double y, double z, double ahead_x, double ahead_y,
                   double ahead_z, double right_x, double right_y, double right_z) {
  double ear[9] = {x, y, z, ahead_x, ahead_y, ahead_z, right_x, right_y, right_z};
  enter(m);
  post(&m->listener, ear, 9);
  leave(m);
}
