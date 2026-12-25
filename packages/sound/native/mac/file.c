// Files in the formats that only the OS decodes (os_file.h): AAC, Apple Lossless, CAF, AIFF and more, as floats
// at their own rate.
#include <AudioToolbox/AudioToolbox.h>
#include <stddef.h>
#include <stdlib.h>

#include "../os_file.h"

struct vsnd_os_file {
  vsnd_bytes *bytes; // the caller's
  AudioFileID known; // reads `bytes`; `file` is around it
  ExtAudioFileRef file;
  int32_t channels; // what is given, 1 or 2
  int32_t has, left, right; // what the file has, and which of them are left and right
  float *room; // for PIECE frames of them, when they are more than two
  double rate;
  int64_t frames;
};

#define PIECE 4096

// Which channels are left and right, as the file's layout has it: AAC begins with the centre. The first two
// when it says nothing.
static void sides(vsnd_os_file *f) {
  f->left = 0, f->right = 1;
  UInt32 size = 0;
  if (ExtAudioFileGetPropertyInfo(f->file, kExtAudioFileProperty_FileChannelLayout, &size, NULL) != noErr ||
      size < offsetof(AudioChannelLayout, mChannelDescriptions)) {
    return;
  }
  AudioChannelLayout *l = calloc(1, size + sizeof *l), *known = NULL;
  if (!l || ExtAudioFileGetProperty(f->file, kExtAudioFileProperty_FileChannelLayout, &size, l) != noErr) {
    free(l);
    return;
  }
  // A layout that is only named is spelled out by the OS.
  UInt32 more = 0;
  const AudioChannelLayoutTag tag = l->mChannelLayoutTag;
  const int named = tag != kAudioChannelLayoutTag_UseChannelDescriptions &&
                    tag != kAudioChannelLayoutTag_UseChannelBitmap;
  const AudioFormatPropertyID from = named ? kAudioFormatProperty_ChannelLayoutForTag
                                           : kAudioFormatProperty_ChannelLayoutForBitmap;
  const void *key = named ? (const void *)&l->mChannelLayoutTag : &l->mChannelBitmap;
  if (tag != kAudioChannelLayoutTag_UseChannelDescriptions &&
      AudioFormatGetPropertyInfo(from, sizeof(UInt32), key, &more) == noErr &&
      (known = calloc(1, more + sizeof *known)) &&
      AudioFormatGetProperty(from, sizeof(UInt32), key, &more, known) != noErr) {
    free(known);
    known = NULL;
  }
  const AudioChannelLayout *say = known ? known : l;
  int left = -1, right = -1;
  for (UInt32 i = 0; i < say->mNumberChannelDescriptions && i < (UInt32)f->has; i++) {
    AudioChannelLabel is = say->mChannelDescriptions[i].mChannelLabel;
    left = is == kAudioChannelLabel_Left ? (int)i : left;
    right = is == kAudioChannelLabel_Right ? (int)i : right;
  }
  if (left >= 0 && right >= 0) {
    f->left = left, f->right = right;
  }
  free(known);
  free(l);
}

// What the OS reads the file with. At the end there are fewer, without an error; a read that fails is one, never an end.
static OSStatus read_some(void *of, SInt64 at, UInt32 want, void *into, UInt32 *got) {
  const int64_t n = vsnd_bytes_read(((vsnd_os_file *)of)->bytes, at, into, want);
  *got = n > 0 ? (UInt32)n : 0;
  return n < 0 ? kAudioFileUnspecifiedError : noErr;
}
static SInt64 size_now(void *of) {
  const int64_t size = vsnd_bytes_size(((vsnd_os_file *)of)->bytes);
  return size > 0 ? size : 0;
}

vsnd_os_file *vsnd_os_file_open(vsnd_bytes *bytes) {
  vsnd_os_file *f = calloc(1, sizeof *f);
  if (!f) {
    return NULL;
  }
  f->bytes = bytes;
  AudioStreamBasicDescription is;
  UInt32 size = sizeof is, count = sizeof(SInt64);
  SInt64 frames = 0;
  if (AudioFileOpenWithCallbacks(f, read_some, NULL, size_now, NULL, 0, &f->known) != noErr ||
      ExtAudioFileWrapAudioFileID(f->known, false, &f->file) != noErr ||
      ExtAudioFileGetProperty(f->file, kExtAudioFileProperty_FileDataFormat, &size, &is) != noErr ||
      ExtAudioFileGetProperty(f->file, kExtAudioFileProperty_FileLengthFrames, &count, &frames) !=
          noErr) {
    goto no;
  }
  if (is.mChannelsPerFrame < 1 || is.mChannelsPerFrame > VSND_CHANNELS) {
    goto no;
  }
  // All are read, and more than two folded by our own rule: the OS would leave the others out.
  f->has = (int32_t)is.mChannelsPerFrame;
  f->channels = f->has == 1 ? 1 : 2;
  if (f->has > 2) {
    f->room = malloc(sizeof(float) * PIECE * (size_t)f->has);
    if (!f->room) {
      goto no;
    }
    sides(f);
  }
  f->rate = is.mSampleRate;
  f->frames = frames > 0 ? frames : -1;
  AudioStreamBasicDescription want = {
      .mSampleRate = is.mSampleRate,
      .mFormatID = kAudioFormatLinearPCM,
      .mFormatFlags = kAudioFormatFlagsNativeFloatPacked,
      .mBytesPerPacket = 4 * (UInt32)f->has,
      .mFramesPerPacket = 1,
      .mBytesPerFrame = 4 * (UInt32)f->has,
      .mChannelsPerFrame = (UInt32)f->has,
      .mBitsPerChannel = 32,
  };
  if (ExtAudioFileSetProperty(f->file, kExtAudioFileProperty_ClientDataFormat, sizeof want, &want) !=
      noErr) {
    goto no;
  }
  return f;
no:
  vsnd_os_file_close(f);
  return NULL;
}

int32_t vsnd_os_file_channels(vsnd_os_file *f) { return f->channels; }
double vsnd_os_file_rate(vsnd_os_file *f) { return f->rate; }
int64_t vsnd_os_file_frames(vsnd_os_file *f) { return f->frames; }

int64_t vsnd_os_file_read(vsnd_os_file *f, float *samples, int64_t frames) {
  const int64_t most = f->room ? PIECE : 1 << 20;
  UInt32 n = (UInt32)(frames < most ? frames : most);
  AudioBufferList into = {
      1, {{(UInt32)f->has, n * 4 * (UInt32)f->has, f->room ? f->room : samples}}};
  if (ExtAudioFileRead(f->file, &n, &into) != noErr) {
    return -1;
  }
  if (f->room) {
    vsnd_fold(f->room, f->has, f->left, f->right, n, samples);
  }
  return n;
}

int32_t vsnd_os_file_seek(vsnd_os_file *f, int64_t frame) {
  return ExtAudioFileSeek(f->file, frame) == noErr;
}

void vsnd_os_file_close(vsnd_os_file *f) {
  if (f->file) {
    ExtAudioFileDispose(f->file);
  }
  // Closing what is around it leaves it open.
  if (f->known) {
    AudioFileClose(f->known);
  }
  free(f->room);
  free(f);
}
