// The mixer in a browser. It is there twice (src/web/sound.mjs): one in the page, which the program talks to and which answers at once, and
// one in the browser's audio thread, which is heard. What is told from one to the other goes through here, as the bytes of a mixer and of its voices:
// both are this very module.
//
// The page's has no samples of the sounds while it plays: as a voice reads what isn't there it gets silence, and its time goes on.
#include <math.h>
#include <stdlib.h>

#include "../mixer.h"
#include "../os_file.h"

// What output.c is elsewhere: which mixer plays, and what the page last said of the device.
struct vsnd_output {
  vsnd_mixer *mixer;
  int32_t heard;
  double latency;
};
vsnd_output *vsnd_output_open(vsnd_mixer *m, int32_t turn, int32_t how, double opening) {
  (void)turn, (void)how, (void)opening;
  vsnd_output *o = calloc(1, sizeof *o);
  if (o) {
    o->mixer = m;
  }
  return o;
}
void vsnd_output_close(vsnd_output *o) {
  vsnd_mixer_drop(o->mixer);
  free(o);
}
int32_t vsnd_output_heard(vsnd_output *o) { return o->heard; }
double vsnd_output_latency(vsnd_output *o) { return o->heard ? o->latency : 0; }
void vsnd_output_break(vsnd_output *o, int32_t refusals, int32_t deaf) { (void)o, (void)refusals, (void)deaf; }
int32_t vsnd_test_cuts(void) { return 0; }
void vsnd_yield(void) {}
void vsnd_web_device(vsnd_mixer *m, int32_t heard, double latency) {
  if (m->output) {
    m->output->heard = heard;
    m->output->latency = latency;
  }
}

// Other compressed files than FLAC and MP3 (os_file.h): none are read.
vsnd_os_file *vsnd_os_file_open(vsnd_bytes *bytes) { return (void)bytes, NULL; }
int32_t vsnd_os_file_channels(vsnd_os_file *f) { return (void)f, 0; }
double vsnd_os_file_rate(vsnd_os_file *f) { return (void)f, 0; }
int64_t vsnd_os_file_frames(vsnd_os_file *f) { return (void)f, -1; }
int64_t vsnd_os_file_read(vsnd_os_file *f, float *samples, int64_t frames) { return (void)f, (void)samples, (void)frames, -1; }
int32_t vsnd_os_file_seek(vsnd_os_file *f, int64_t frame) { return (void)f, (void)frame, 0; }
void vsnd_os_file_close(vsnd_os_file *f) { (void)f; }

// A file whose bytes are all in memory: a page can't read a piece of one while somebody waits for it. Whoever reads it has a hold of it, and the page.
typedef struct {
  int64_t size;
  int32_t users;
  uint8_t bytes[];
} loaded;
loaded *vsnd_web_hold(const uint8_t *bytes, int32_t size) {
  loaded *l = malloc(sizeof *l + (size_t)size);
  if (l) {
    *l = (loaded){size, 1};
    memcpy(l->bytes, bytes, (size_t)size);
  }
  return l;
}
void vsnd_web_let_go(loaded *l) {
  if (--l->users == 0) {
    free(l);
  }
}
static int64_t loaded_size(void *of) { return ((loaded *)of)->size; }
static int64_t loaded_read(void *of, int64_t at, uint8_t *into, int64_t count) {
  const loaded *l = of;
  const int64_t left = at < 0 || at >= l->size ? 0 : l->size - at, n = left < count ? left : count;
  memcpy(into, l->bytes + at, (size_t)n);
  return n;
}
static void loaded_close(void *of) { vsnd_web_let_go(of); }
static vsnd_source source_of(loaded *l) {
  l->users++;
  return (vsnd_source){l, loaded_size, loaded_read, loaded_close};
}
vsnd_bytes *vsnd_web_bytes(loaded *l) {
  const vsnd_source from = source_of(l);
  return vsnd_bytes_open(&from);
}
vsnd_file *vsnd_web_file(loaded *l) {
  const vsnd_source from = source_of(l);
  return vsnd_file_open(&from);
}

// A sound of which the page has everything but the samples.
enum { HUSH = 512 };
static const float hush[HUSH * 2];
vsnd_data *vsnd_web_light(int64_t frames, int32_t channels, double rate) {
  vsnd_data *d = vsnd_data_new(hush, HUSH, channels, rate);
  if (d) {
    d->frames = frames;
    atomic_fetch_add(&d->users, 1); // the page's own, for as long as a voice may play it
  }
  return d;
}
// In the audio thread: room for a sound that comes piece by piece, as a large one at once would take longer than the device waits. What isn't there
// yet is silence.
vsnd_data *vsnd_web_empty(int64_t frames, int32_t channels, double rate) {
  vsnd_data *d = vsnd_data_new(hush, 0, channels, rate);
  vsnd_data *all = d ? realloc(d, sizeof *d + sizeof(float) * (size_t)(frames * channels)) : NULL;
  if (all) {
    memset(all->samples, 0, sizeof(float) * (size_t)(frames * channels));
    all->frames = frames;
  }
  return all;
}
void vsnd_web_some(vsnd_data *d, int32_t at, const float *samples, int32_t count) {
  for (int32_t i = 0; i < count; i++) {
    // As control.c's `clean`.
    const float s = samples[i];
    d->samples[at + i] = isfinite(s) && fabsf(s) >= 1e-15f ? fmaxf(-1e6f, fminf(1e6f, s)) : 0;
  }
}
// Whether nobody but the page has it.
int32_t vsnd_web_alone(const vsnd_data *d) { return atomic_load(&d->users) == 1; }

static voice *slot_of(vsnd_mixer *m, int32_t slot) {
  voice *v = &m->voices[slot];
  return slot < m->count && atomic_load(&v->state) == READY ? v : NULL;
}
vsnd_data *vsnd_web_data_at(vsnd_mixer *m, int32_t slot) {
  const voice *v = slot_of(m, slot);
  return v ? v->data : NULL;
}
vsnd_stream *vsnd_web_stream_at(vsnd_mixer *m, int32_t slot) {
  const voice *v = slot_of(m, slot);
  return v ? v->stream : NULL;
}
// The frame of its sound that it is at.
int64_t vsnd_web_place_at(vsnd_mixer *m, int32_t slot) { return m->voices[slot].place >> 32; }
// The voice reads `full`'s samples, or none (NULL).
void vsnd_web_sees(vsnd_mixer *m, int32_t slot, const vsnd_data *full) {
  voice *v = slot_of(m, slot);
  v->samples = full ? full->samples : v->data->samples;
  v->mask = full ? -1 : HUSH - 1;
}
int32_t vsnd_web_stream_size(const vsnd_stream *s) {
  return (int32_t)(sizeof *s + sizeof(float) * (size_t)(s->size * s->channels));
}
// As a copy of one: whoever made it has the only hold.
void vsnd_web_stream_own(vsnd_stream *s) { atomic_store(&s->users, 1); }

// What is told of a voice.
typedef struct {
  int32_t slot;
  int32_t state;
  int64_t read; // of its stream
  voice v;
} report;
#define HEAD offsetof(vsnd_mixer, recent)

int32_t vsnd_web_room(const vsnd_mixer *m) { return (int32_t)(HEAD + sizeof(report) * (size_t)m->count); }
// Writes how the mixer stands into `into`, which has the room: how many bytes. Voices that are over are told of once.
int32_t vsnd_web_tell(vsnd_mixer *m, uint8_t *into) {
  memcpy(into, m, HEAD);
  report *r = (report *)(into + HEAD);
  for (int32_t i = 0; i < m->count; i++) {
    voice *v = &m->voices[i];
    const int state = atomic_load(&v->state);
    if (state != FREE) {
      r->slot = i;
      r->state = state;
      r->read = v->stream ? atomic_load(&v->stream->read) : 0;
      memcpy(&r->v, v, sizeof *v);
      r++;
    }
  }
  vsnd_mixer_tidy(m);
  return (int32_t)((uint8_t *)r - into);
}

// The parts that the mixing side writes: the others may have been written anew by the program meanwhile.
static void glide_told(glide *g, const glide *is) {
  g->seen = is->seen;
  g->now = is->now, g->to = is->to, g->step = is->step, g->from = is->from;
  g->lead = is->lead, g->blocks = is->blocks;
}
static void group_told(group *g, const group *is) {
  glide_told(&g->volume, &is->volume);
  g->before = is->before, g->now = is->now, g->loud = is->loud;
}
static void head_told(vsnd_mixer *m, const vsnd_mixer *is) {
  for (int i = 0; i < VSND_GROUPS; i++) {
    group_told(&m->groups[i], &is->groups[i]);
  }
  group_told(&m->all, &is->all);
  atomic_store(&m->time, atomic_load(&is->time));
  atomic_store(&m->starved, atomic_load(&is->starved));
  m->clock = is->clock;
  memcpy(m->ear, is->ear, sizeof m->ear);
  m->ear_seen = is->ear_seen;
  m->left = is->left, m->primed = is->primed;
  memcpy(m->out, is->out, sizeof m->out);
  memcpy(m->ahead, is->ahead, sizeof m->ahead);
  m->need = is->need, m->limit = is->limit;
}
static void voice_told(voice *v, const voice *is) {
  glide_told(&v->volume, &is->volume);
  atomic_store(&v->at, atomic_load(&is->at));
  v->place = is->place, v->base = is->base, v->step = is->step;
  v->begun = is->begun, v->looped = is->looped;
  v->come = is->come, v->run = is->run, v->leave = is->leave, v->told = is->told;
  memcpy(v->way, is->way, sizeof v->way);
  memcpy(v->gain, is->gain, sizeof v->gain);
  memcpy(v->spot, is->spot, sizeof v->spot);
  v->seen = is->seen;
}
// In the page: how the one that is heard stood, and the `frames` it gave out since it last told.
void vsnd_web_told(vsnd_mixer *m, const uint8_t *from, int32_t length, const float *given, int64_t frames) {
  head_told(m, (const vsnd_mixer *)from);
  keep(m, given, frames);
  const report *end = (const report *)(from + length);
  for (const report *r = (const report *)(from + HEAD); r < end; r++) {
    voice *v = slot_of(m, r->slot);
    if (!v || v->turn != r->v.turn) {
      continue;
    }
    voice_told(v, &r->v);
    if (v->stream) {
      atomic_store(&v->stream->read, r->read);
      atomic_store(&v->stream->over, r->state == OVER);
    }
    if (r->state == OVER) {
      atomic_store(&v->state, OVER);
      atomic_store(&m->over, 1);
    }
  }
  vsnd_mixer_tidy(m);
}

// In the audio thread: a new mixer becomes what `vsnd_web_tell` said of the page's. Its voices follow, each by `vsnd_web_goes_on`.
void vsnd_web_adopt(vsnd_mixer *m, const uint8_t *from) {
  const vsnd_mixer *is = (const vsnd_mixer *)from;
  memcpy(&m->listener, &is->listener, sizeof m->listener);
  memcpy(m->groups, is->groups, sizeof m->groups);
  memcpy(&m->all, &is->all, sizeof m->all);
  head_told(m, is);
}
void vsnd_web_goes_on(vsnd_mixer *m, const uint8_t *from, int32_t slot, vsnd_data *d, vsnd_stream *s) {
  const report *r = (const report *)(from + HEAD);
  while (r->slot != slot) {
    r++;
  }
  voice *v = &m->voices[slot];
  memcpy(v, &r->v, sizeof *v);
  v->data = d;
  v->stream = s;
  atomic_fetch_add(d ? &d->users : &s->users, 1);
  v->samples = d ? d->samples : s->samples;
  v->mask = d ? -1 : s->size - 1;
}
// Plays as `vsnd_play` did in the page, under the name it gave there.
int64_t vsnd_web_play(vsnd_mixer *m, int64_t name, vsnd_data *d, vsnd_stream *s, const vsnd_how *how) {
  const int32_t slot = (int32_t)(name & 0xffffffff);
  m->voices[slot].turn = (uint32_t)(name >> 32) - 1;
  m->next = slot;
  // Those that are over wait until they were told of.
  const int over = atomic_exchange(&m->over, 0);
  const int64_t gave = vsnd_play(m, d, s, how);
  if (over) {
    atomic_store(&m->over, 1);
  }
  return gave;
}
// The mix comes no more: what a device gets goes down to silence.
void vsnd_web_leave(vsnd_mixer *m) { atomic_fetch_add(&m->turn, 1); }
int32_t vsnd_web_out(vsnd_mixer *m, float seam[VSND_SEAM], float *out) {
  // (Its first turn is its only one: it is made anew each time that it begins.)
  return vsnd_mix_out(m, 0, seam, out, VSND_BLOCK);
}
