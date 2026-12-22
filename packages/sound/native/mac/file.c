// Files in the formats the OS decodes (MP3, AAC, FLAC, Apple Lossless and more), as floats at their own
// rate.
#include <AudioToolbox/AudioToolbox.h>
#include <stdlib.h>
#include <string.h>

#include "../sound.h"

struct vsnd_file {
  ExtAudioFileRef file;
  int32_t channels;
  double rate;
  int64_t frames;
};

vsnd_file *vsnd_file_open(const char *path) {
  vsnd_file *f = calloc(1, sizeof *f);
  CFURLRef url = CFURLCreateFromFileSystemRepresentation(NULL, (const UInt8 *)path,
                                                         (CFIndex)strlen(path), false);
  AudioStreamBasicDescription is;
  UInt32 size = sizeof is, count = sizeof(SInt64);
  SInt64 frames = 0;
  if (!f || !url || ExtAudioFileOpenURL(url, &f->file) != noErr ||
      ExtAudioFileGetProperty(f->file, kExtAudioFileProperty_FileDataFormat, &size, &is) != noErr ||
      ExtAudioFileGetProperty(f->file, kExtAudioFileProperty_FileLengthFrames, &count, &frames) !=
          noErr) {
    goto no;
  }
  // More than two are mixed down to two by the OS.
  f->channels = is.mChannelsPerFrame == 1 ? 1 : 2;
  f->rate = is.mSampleRate;
  f->frames = frames;
  AudioStreamBasicDescription want = {
      .mSampleRate = is.mSampleRate,
      .mFormatID = kAudioFormatLinearPCM,
      .mFormatFlags = kAudioFormatFlagsNativeFloatPacked,
      .mBytesPerPacket = 4 * (UInt32)f->channels,
      .mFramesPerPacket = 1,
      .mBytesPerFrame = 4 * (UInt32)f->channels,
      .mChannelsPerFrame = (UInt32)f->channels,
      .mBitsPerChannel = 32,
  };
  if (ExtAudioFileSetProperty(f->file, kExtAudioFileProperty_ClientDataFormat, sizeof want, &want) !=
      noErr) {
    goto no;
  }
  CFRelease(url);
  return f;
no:
  if (url) {
    CFRelease(url);
  }
  if (f) {
    vsnd_file_close(f);
  }
  return NULL;
}

int32_t vsnd_file_channels(vsnd_file *f) { return f->channels; }
double vsnd_file_rate(vsnd_file *f) { return f->rate; }
int64_t vsnd_file_frames(vsnd_file *f) { return f->frames; }

int64_t vsnd_file_read(vsnd_file *f, float *samples, int64_t frames) {
  int64_t done = 0;
  while (done < frames) {
    UInt32 n = (UInt32)(frames - done < 1 << 20 ? frames - done : 1 << 20);
    AudioBufferList into = {1, {{(UInt32)f->channels, n * 4 * (UInt32)f->channels,
                                 samples + done * f->channels}}};
    if (ExtAudioFileRead(f->file, &n, &into) != noErr) {
      return -1;
    }
    if (n == 0) {
      break;
    }
    done += n;
  }
  return done;
}

int32_t vsnd_file_seek(vsnd_file *f, int64_t frame) {
  return ExtAudioFileSeek(f->file, frame) == noErr;
}

void vsnd_file_close(vsnd_file *f) {
  if (f->file) {
    ExtAudioFileDispose(f->file);
  }
  free(f);
}
