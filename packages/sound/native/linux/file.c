// Compressed files on Linux: FLAC by dr_flac and MP3 by dr_mp3 (dr_libs/ORIGIN.md), built in, so that they
// sound the same everywhere and nothing needs to be installed. A file is not to be trusted: what it says of
// itself is looked at before memory is asked for, and one that ends before it should is broken.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DR_FLAC_IMPLEMENTATION
#define DR_FLAC_NO_OGG
#define DR_FLAC_NO_WCHAR
#define DRFLAC_API static
#include "dr_libs/dr_flac.h"
#define DR_MP3_IMPLEMENTATION
#define DR_MP3_NO_WCHAR
#define DR_MP3_FLOAT_OUTPUT
#define DRMP3_API static
#include "dr_libs/dr_mp3.h"

#include "../sound.h"

// Frames read at once. Less than an MP3 frame has, so that none goes by unseen.
#define PIECE 512
// An MP3's own count is of whole MP3 frames, and some writers are off by one: two too few are no damage. One
// has 1152 samples, or half of that at the low rates.
static int64_t slack_of(double rate) { return rate < 32000 ? 2 * 576 : 2 * 1152; }

struct vsnd_file {
  drflac *flac; // or else it is `mp3`
  drmp3 mp3;
  int32_t open; // `mp3` is
  int32_t channels, has;
  double rate;
  int64_t frames, at; // -1: nobody knows how many
  size_t most; // the memory a decoder may ask for at once
  float room[PIECE * VSND_CHANNELS];
};

// FLAC's largest block and MP3's data take less than the first part, and a table of a file's places no more
// than twice what it takes in the file.
static size_t most_of(FILE *f) {
  long size = fseek(f, 0, SEEK_END) ? 0 : ftell(f);
  rewind(f);
  return ((size_t)6 << 20) + 2 * (size_t)(size > 0 ? size : 0);
}
static void *get_memory(size_t size, void *f) {
  return size <= ((vsnd_file *)f)->most ? malloc(size) : NULL;
}
static void *more_memory(void *p, size_t size, void *f) {
  return size <= ((vsnd_file *)f)->most ? realloc(p, size) : NULL;
}
static void free_memory(void *p, void *f) {
  (void)f;
  free(p);
}

// Whether `b`, a file's first bytes, can be an MP3's: a tag, or a frame of layer 3. The decoder would find a
// frame somewhere in almost anything.
static int is_mp3(const uint8_t *b) {
  return !memcmp(b, "ID3", 3) || (b[0] == 0xff && (b[1] & 0xe6) == 0xe2);
}

vsnd_file *vsnd_file_open(const char *path) {
  uint8_t head[4] = {0};
  FILE *file = fopen(path, "rb");
  if (!file) {
    return NULL;
  }
  const size_t got = fread(head, 1, sizeof head, file);
  vsnd_file *f = calloc(1, sizeof *f);
  if (f) {
    f->most = most_of(file);
  }
  fclose(file);
  if (!f || got < sizeof head) {
    free(f);
    return NULL;
  }
  // A FLAC file may have an MP3's tag before it.
  if (!memcmp(head, "fLaC", 4) || !memcmp(head, "ID3", 3)) {
    const drflac_allocation_callbacks memory = {f, get_memory, more_memory, free_memory};
    f->flac = drflac_open_file(path, &memory);
  }
  if (f->flac) {
    f->has = f->flac->channels;
    f->rate = f->flac->sampleRate;
    f->frames = f->flac->totalPCMFrameCount > 0 ? (int64_t)f->flac->totalPCMFrameCount : -1;
  } else if (is_mp3(head)) {
    const drmp3_allocation_callbacks memory = {f, get_memory, more_memory, free_memory};
    f->open = (int32_t)drmp3_init_file(&f->mp3, path, &memory);
    f->has = (int32_t)f->mp3.channels;
    f->rate = f->mp3.sampleRate;
    // To count them without this it would have to be decoded once.
    f->frames = f->open && f->mp3.totalPCMFrameCount != DRMP3_UINT64_MAX
                    ? (int64_t)drmp3_get_pcm_frame_count(&f->mp3)
                    : -1;
  }
  if ((!f->flac && !f->open) || f->has < 1 || f->has > VSND_CHANNELS) {
    vsnd_file_close(f);
    return NULL;
  }
  f->channels = f->has == 1 ? 1 : 2;
  return f;
}
int32_t vsnd_file_channels(vsnd_file *f) { return f->channels; }
double vsnd_file_rate(vsnd_file *f) { return f->rate; }
int64_t vsnd_file_frames(vsnd_file *f) { return f->frames; }

int64_t vsnd_file_read(vsnd_file *f, float *samples, int64_t frames) {
  const int64_t want = frames < PIECE ? frames : PIECE;
  int64_t n;
  if (f->flac) {
    n = (int64_t)drflac_read_pcm_frames_f32(f->flac, (drflac_uint64)want, f->room);
  } else {
    n = (int64_t)drmp3_read_pcm_frames_f32(&f->mp3, (drmp3_uint64)want, f->room);
    // What was read was taken for frames of the first one's kind.
    if (n && ((int32_t)f->mp3.mp3FrameChannels != f->has || f->mp3.mp3FrameSampleRate != f->rate)) {
      return -1;
    }
  }
  f->at += n;
  if (n == 0) {
    // Both decoders leave out what is damaged and go on, so it is missing in the end.
    return want > 0 && f->frames - f->at > (f->flac ? 0 : slack_of(f->rate)) ? -1 : 0;
  }
  // Left and right come first in both formats.
  vsnd_fold(f->room, f->has, 0, 1, n, samples);
  return n;
}

int32_t vsnd_file_seek(vsnd_file *f, int64_t frame) {
  // Beyond the end dr_flac goes to the end, and dr_mp3 fails.
  const int32_t there = f->flac ? drflac_seek_to_pcm_frame(f->flac, (drflac_uint64)frame) &&
                                      (int64_t)f->flac->currentPCMFrame == frame
                                : (int32_t)drmp3_seek_to_pcm_frame(&f->mp3, (drmp3_uint64)frame);
  f->at = there ? frame : f->at;
  return there;
}

void vsnd_file_close(vsnd_file *f) {
  if (f->flac) {
    drflac_close(f->flac);
  }
  if (f->open) {
    drmp3_uninit(&f->mp3);
  }
  free(f);
}
