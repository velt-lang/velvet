// Brings a file of more than 48000 samples a second down to 48000 while it is read. The mixer takes four
// samples for each of its own, and what a file has above 24000 Hz would come out below it, as tones that
// aren't in it. The game's side: a table is made, and each frame takes some 60 samples and more.
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "sound.h"

// The filter reaches so many of the new samples to each side, with so many values of it for each.
enum { REACH = 16, FINE = 256 };

struct vsnd_lower {
  int32_t channels;
  double step; // samples of the file for each new one
  int64_t reach; // of the file's
  int64_t next; // the new frame that comes next
  int64_t first, count; // which of the file's `held` has
  int64_t all; // how many the file has; -1: not known yet
  float filter[REACH * FINE + 2];
  float held[];
};

static double bessel(double x) {
  double sum = 1, term = 1;
  for (int k = 1; k < 40; k++) {
    term *= x / (2 * k) * (x / (2 * k));
    sum += term;
  }
  return sum;
}

vsnd_lower *vsnd_lower_new(int32_t channels, double rate) {
  const double PI = 3.14159265358979323846, SHAPE = 8;
  const double step = rate / VSND_RATE;
  const int64_t reach = (int64_t)ceil(step * REACH);
  const int64_t room = VSND_LOWER_MOST + 2 * reach + 4;
  vsnd_lower *l = calloc(1, sizeof *l + sizeof(float) * (size_t)(room * channels));
  if (!l) {
    return NULL;
  }
  l->channels = channels;
  l->step = step;
  l->reach = reach;
  l->all = -1;
  // A sine over its place, under a Kaiser window: lets through what is below 20000 Hz.
  for (int i = 0; i < REACH * FINE; i++) {
    double x = (double)i / FINE, part = x / REACH;
    double wave = i ? sin(PI * x) / (PI * x) : 1;
    l->filter[i] = (float)(wave * bessel(SHAPE * sqrt(1 - part * part)) / bessel(SHAPE));
  }
  return l;
}
void vsnd_lower_free(vsnd_lower *l) { free(l); }

int64_t vsnd_lower_seek(vsnd_lower *l, int64_t frame) {
  int64_t first = (int64_t)floor((double)frame * l->step) - l->reach;
  l->next = frame;
  l->first = first > 0 ? first : 0;
  l->count = 0;
  l->all = -1;
  return l->first;
}

void vsnd_lower_give(vsnd_lower *l, const float *samples, int64_t frames) {
  if (frames == 0) {
    l->all = l->first + l->count;
    return;
  }
  // What lies too far behind the next one is needed no more.
  int64_t behind = (int64_t)floor((double)l->next * l->step) - l->reach - l->first;
  behind = behind < 0 ? 0 : behind < l->count ? behind : l->count;
  l->count -= behind;
  l->first += behind;
  const size_t each = sizeof(float) * (size_t)l->channels;
  memmove(l->held, l->held + behind * l->channels, (size_t)l->count * each);
  memcpy(l->held + l->count * l->channels, samples, (size_t)frames * each);
  l->count += frames;
}

// The file's frame `i`, also beside its ends, where it goes on turned over: as high and as steep as at the
// end itself, so that a loop's seam stays one.
static float beside(const vsnd_lower *l, int64_t i, int channel) {
  const int64_t last = l->all - 1;
  const int64_t edge = i < 0 ? 0 : last;
  int64_t other = i < 0 ? -i : 2 * last - i;
  if (l->all >= 0 && other > last) {
    other = last;
  }
  if (other < l->first) {
    other = l->first;
  }
  if (other >= l->first + l->count) {
    other = l->first + l->count - 1;
  }
  const float *h = l->held - l->first * l->channels + channel;
  return 2 * h[edge * l->channels] - h[other * l->channels];
}

int64_t vsnd_lower_take(vsnd_lower *l, float *to, int64_t frames) {
  const int channels = l->channels;
  int64_t done = 0;
  for (; done < frames; done++, l->next++) {
    const double at = (double)l->next * l->step;
    const int64_t low = (int64_t)ceil(at - (double)l->reach), high = (int64_t)floor(at + (double)l->reach);
    if (l->all >= 0 ? at >= (double)l->all || !l->count : high >= l->first + l->count) {
      break;
    }
    double sum[2] = {0, 0}, weight = 0;
    for (int64_t i = low; i <= high; i++) {
      const float x = (float)(fabs((double)i - at) / l->step * FINE);
      const int cell = (int)x;
      if (cell >= REACH * FINE) {
        continue;
      }
      const float w = l->filter[cell] + (l->filter[cell + 1] - l->filter[cell]) * (x - (float)cell);
      const int inside = i >= 0 && (l->all < 0 || i < l->all);
      weight += w;
      for (int c = 0; c < channels; c++) {
        sum[c] += w * (inside ? l->held[(i - l->first) * channels + c] : beside(l, i, c));
      }
    }
    for (int c = 0; c < channels; c++) {
      to[done * channels + c] = (float)(sum[c] / weight);
    }
  }
  return done ? done : l->all >= 0 ? -1 : 0;
}
