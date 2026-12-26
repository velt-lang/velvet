// Compressed files: FLAC by dr_flac and MP3 by dr_mp3 (dr_libs/ORIGIN.md), built in on every system, so that
// they are the same samples everywhere and nothing needs to be installed. Whatever is neither is the OS's to
// read (os_file.h). A file is not to be trusted: what it says of itself is looked at before memory is asked
// for, and one that ends before it should is broken.
#include <stdlib.h>
#include <string.h>

#define DR_FLAC_IMPLEMENTATION
#define DR_FLAC_NO_OGG
#define DR_FLAC_NO_STDIO
#define DRFLAC_API static
#include "dr_libs/dr_flac.h"
#define DR_MP3_IMPLEMENTATION
#define DR_MP3_NO_STDIO
#define DR_MP3_FLOAT_OUTPUT
#define DRMP3_API static
#include "dr_libs/dr_mp3.h"

#include "../os_file.h"

// Frames read at once. Less than an MP3 frame has, so that none goes by unseen.
#define PIECE 512
// An MP3's own count is of whole MP3 frames, and some writers are off by one: two too few are no damage. One
// has 1152 samples, or half of that at the low rates.
static int64_t slack_of(double rate) { return rate < 32000 ? 2 * 576 : 2 * 1152; }

struct vsnd_file {
  vsnd_os_file *os; // or else it is
  drflac *flac; // or else
  drmp3 mp3;
  int32_t open; // `mp3` is
  int32_t channels, has;
  double rate;
  int64_t frames, at; // -1: nobody knows how many
  vsnd_bytes *bytes;
  int64_t size, place; // of `bytes`; the byte a decoder reads next
  size_t most; // the memory a decoder may ask for at once
  float room[PIECE * VSND_CHANNELS];
};

// What the decoders read with. FLAC's names for the three kinds of seeking have the values of MP3's.
static size_t read_bytes(void *context, void *into, size_t count) {
  vsnd_file *f = context;
  int64_t n = vsnd_bytes_read(f->bytes, f->place, into, (int64_t)count);
  f->place += n > 0 ? n : 0;
  return n > 0 ? (size_t)n : 0;
}
static int64_t place_of(const vsnd_file *f, int offset, int from) {
  return offset + (from == DRMP3_SEEK_SET ? 0 : from == DRMP3_SEEK_CUR ? f->place : f->size);
}
static drflac_bool32 seek_flac(void *context, int offset, drflac_seek_origin from) {
  vsnd_file *f = context;
  _Static_assert((int)DRFLAC_SEEK_SET == (int)DRMP3_SEEK_SET && (int)DRFLAC_SEEK_CUR == (int)DRMP3_SEEK_CUR &&
                     (int)DRFLAC_SEEK_END == (int)DRMP3_SEEK_END,
                 "the kinds of seeking");
  const int64_t to = place_of(f, offset, (int)from);
  if (to < 0 || to > f->size) {
    return 0; // as dr_flac asks: it looks for the end so
  }
  f->place = to;
  return 1;
}
static drmp3_bool32 seek_mp3(void *context, int offset, drmp3_seek_origin from) {
  return (drmp3_bool32)seek_flac(context, offset, (drflac_seek_origin)from);
}
static drflac_bool32 tell_flac(void *context, drflac_int64 *place) {
  *place = ((vsnd_file *)context)->place;
  return 1;
}
static drmp3_bool32 tell_mp3(void *context, drmp3_int64 *place) {
  *place = ((vsnd_file *)context)->place;
  return 1;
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

vsnd_file *vsnd_file_open(const vsnd_source *from) {
  uint8_t head[4] = {0};
  vsnd_file *f = calloc(1, sizeof *f);
  if (!f) {
    from->close(from->of);
    return NULL;
  }
  f->bytes = vsnd_bytes_open(from);
  f->size = f->bytes ? vsnd_bytes_size(f->bytes) : 0;
  if (f->size < (int64_t)sizeof head || vsnd_bytes_read(f->bytes, 0, head, sizeof head) != sizeof head) {
    vsnd_file_close(f);
    return NULL;
  }
  // FLAC's largest block and MP3's data take less than the first part, and a table of a file's places no more
  // than twice what it takes in the file.
  f->most = ((size_t)6 << 20) + 2 * (size_t)f->size;
  // A FLAC file may have an MP3's tag before it.
  if (!memcmp(head, "fLaC", 4) || !memcmp(head, "ID3", 3)) {
    const drflac_allocation_callbacks memory = {f, get_memory, more_memory, free_memory};
    f->flac = drflac_open(read_bytes, seek_flac, tell_flac, f, &memory);
  }
  if (f->flac) {
    f->has = f->flac->channels;
    f->rate = f->flac->sampleRate;
    f->frames = f->flac->totalPCMFrameCount > 0 ? (int64_t)f->flac->totalPCMFrameCount : -1;
  } else if (is_mp3(head)) {
    f->place = 0;
    const drmp3_allocation_callbacks memory = {f, get_memory, more_memory, free_memory};
    f->open = (int32_t)drmp3_init(&f->mp3, read_bytes, seek_mp3, tell_mp3, NULL, f, &memory);
    f->has = (int32_t)f->mp3.channels;
    f->rate = f->mp3.sampleRate;
    // To count them without this it would have to be decoded once.
    f->frames = f->open && f->mp3.totalPCMFrameCount != DRMP3_UINT64_MAX
                    ? (int64_t)drmp3_get_pcm_frame_count(&f->mp3)
                    : -1;
  }
  // A tag may stand before other kinds too; but what begins as one of ours does and is damaged is nobody's.
  if (!f->flac && !f->open && memcmp(head, "fLaC", 4) && (head[0] != 0xff || !is_mp3(head))) {
    f->os = vsnd_os_file_open(f->bytes);
    if (f->os) {
      f->has = vsnd_os_file_channels(f->os);
      f->rate = vsnd_os_file_rate(f->os);
      f->frames = vsnd_os_file_frames(f->os);
    }
  }
  if ((!f->flac && !f->open && !f->os) || f->has < 1 || f->has > VSND_CHANNELS) {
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
  if (f->os) {
    return vsnd_os_file_read(f->os, samples, frames);
  }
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
  if (f->os) {
    return vsnd_os_file_seek(f->os, frame);
  }
  // Beyond the end dr_flac goes to the end, and dr_mp3 fails.
  const int32_t there = f->flac ? drflac_seek_to_pcm_frame(f->flac, (drflac_uint64)frame) &&
                                      (int64_t)f->flac->currentPCMFrame == frame
                                : (int32_t)drmp3_seek_to_pcm_frame(&f->mp3, (drmp3_uint64)frame);
  f->at = there ? frame : f->at;
  return there;
}

void vsnd_file_close(vsnd_file *f) {
  if (f->os) {
    vsnd_os_file_close(f->os);
  }
  if (f->flac) {
    drflac_close(f->flac);
  }
  if (f->open) {
    drmp3_uninit(&f->mp3);
  }
  if (f->bytes) {
    vsnd_bytes_close(f->bytes);
  }
  free(f);
}
