// The device on macOS: CoreAudio's default output unit, which goes by itself to whichever the user chooses,
// turns our rate into the device's, and calls on a real-time thread of its own.
#include <AudioToolbox/AudioToolbox.h>
#include <CoreAudio/CoreAudio.h>
#include <dispatch/dispatch.h>
#include <pthread.h>
#include <sched.h>
#include <stdlib.h>
#include <time.h>

#include "../device.h"

struct vsnd_device {
  AudioUnit unit;
};

static OSStatus take(void *context, AudioUnitRenderActionFlags *flags, const AudioTimeStamp *time,
                     UInt32 bus, UInt32 frames, AudioBufferList *into) {
  (void)flags, (void)time, (void)bus;
  vsnd_output_take(context, into->mBuffers[0].mData, frames);
  return noErr;
}

// The device the user chose now, or kAudioObjectUnknown.
static AudioObjectID chosen(void) {
  AudioObjectPropertyAddress which = {kAudioHardwarePropertyDefaultOutputDevice,
                                      kAudioObjectPropertyScopeGlobal,
                                      kAudioObjectPropertyElementMain};
  AudioObjectID device = kAudioObjectUnknown;
  UInt32 size = sizeof device;
  return AudioObjectGetPropertyData(kAudioObjectSystemObject, &which, 0, NULL, &size, &device) == noErr
             ? device
             : kAudioObjectUnknown;
}

vsnd_device *vsnd_device_open(vsnd_output *o) {
  AudioComponentDescription what = {kAudioUnitType_Output, kAudioUnitSubType_DefaultOutput,
                                    kAudioUnitManufacturer_Apple, 0, 0};
  AudioComponent c = AudioComponentFindNext(NULL, &what);
  vsnd_device *d = calloc(1, sizeof *d);
  if (!d || !c || chosen() == kAudioObjectUnknown || AudioComponentInstanceNew(c, &d->unit) != noErr) {
    free(d);
    return NULL;
  }
  AudioStreamBasicDescription format = {
      .mSampleRate = VSND_RATE,
      .mFormatID = kAudioFormatLinearPCM,
      .mFormatFlags = kAudioFormatFlagsNativeFloatPacked,
      .mBytesPerPacket = 8,
      .mFramesPerPacket = 1,
      .mBytesPerFrame = 8,
      .mChannelsPerFrame = 2,
      .mBitsPerChannel = 32,
  };
  AURenderCallbackStruct from = {take, o};
  if (AudioUnitSetProperty(d->unit, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Input, 0, &format,
                           sizeof format) != noErr ||
      AudioUnitSetProperty(d->unit, kAudioUnitProperty_SetRenderCallback, kAudioUnitScope_Input, 0,
                           &from, sizeof from) != noErr ||
      AudioUnitInitialize(d->unit) != noErr) {
    vsnd_device_close(d);
    return NULL;
  }
  return d;
}

int32_t vsnd_device_start(vsnd_device *d) { return AudioOutputUnitStart(d->unit) == noErr; }

// The unit goes to the user's device by itself; one that fails takes nothing, which is seen.
int32_t vsnd_device_gone(vsnd_device *d) {
  (void)d;
  return 0;
}

static double number_of(AudioObjectID of, AudioObjectPropertySelector what) {
  AudioObjectPropertyAddress which = {what, kAudioObjectPropertyScopeOutput,
                                      kAudioObjectPropertyElementMain};
  UInt32 n = 0, size = sizeof n;
  return AudioObjectGetPropertyData(of, &which, 0, NULL, &size, &n) == noErr ? n : 0;
}
double vsnd_device_latency(vsnd_device *d) {
  (void)d;
  const AudioObjectID device = chosen();
  if (device == kAudioObjectUnknown) {
    return 0;
  }
  AudioObjectPropertyAddress which = {kAudioDevicePropertyNominalSampleRate,
                                      kAudioObjectPropertyScopeGlobal,
                                      kAudioObjectPropertyElementMain};
  Float64 rate = 0;
  UInt32 size = sizeof rate;
  if (AudioObjectGetPropertyData(device, &which, 0, NULL, &size, &rate) != noErr || rate <= 0) {
    return 0;
  }
  double frames = number_of(device, kAudioDevicePropertyLatency) +
                  number_of(device, kAudioDevicePropertySafetyOffset) +
                  number_of(device, kAudioDevicePropertyBufferFrameSize);
  // The first of its streams has a part of its own.
  AudioObjectPropertyAddress streams = {kAudioDevicePropertyStreams, kAudioObjectPropertyScopeOutput,
                                        kAudioObjectPropertyElementMain};
  AudioStreamID first[16];
  size = sizeof first;
  if (AudioObjectGetPropertyData(device, &streams, 0, NULL, &size, first) == noErr &&
      size >= sizeof *first) {
    which = (AudioObjectPropertyAddress){kAudioStreamPropertyLatency, kAudioObjectPropertyScopeGlobal,
                                         kAudioObjectPropertyElementMain};
    UInt32 more = 0;
    size = sizeof more;
    if (AudioObjectGetPropertyData(first[0], &which, 0, NULL, &size, &more) == noErr) {
      frames += more;
    }
  }
  return frames / rate;
}

void vsnd_device_close(vsnd_device *d) {
  AudioOutputUnitStop(d->unit);
  AudioUnitUninitialize(d->unit);
  AudioComponentInstanceDispose(d->unit);
  free(d);
}

typedef struct {
  void (*run)(void *);
  void *context;
} job;
static void *begin(void *context) {
  job j = *(job *)context;
  free(context);
  pthread_setname_np("sound output");
  j.run(j.context);
  return NULL;
}
int32_t vsnd_thread(void (*run)(void *), void *context) {
  job *j = malloc(sizeof *j);
  pthread_t t;
  if (!j) {
    return 0;
  }
  *j = (job){run, context};
  if (pthread_create(&t, NULL, begin, j)) {
    free(j);
    return 0;
  }
  pthread_detach(t);
  return 1;
}

int64_t vsnd_now(void) { return (int64_t)clock_gettime_nsec_np(CLOCK_UPTIME_RAW); }

struct vsnd_bell {
  dispatch_semaphore_t rings;
};
vsnd_bell *vsnd_bell_new(void) {
  vsnd_bell *b = calloc(1, sizeof *b);
  if (b) {
    b->rings = dispatch_semaphore_create(0);
  }
  return b;
}
void vsnd_bell_ring(vsnd_bell *b) { dispatch_semaphore_signal(b->rings); }
void vsnd_bell_wait(vsnd_bell *b, int32_t ms) {
  if (!dispatch_semaphore_wait(b->rings, dispatch_time(DISPATCH_TIME_NOW, ms * (int64_t)NSEC_PER_MSEC))) {
    // Rung twice is as good as once.
    while (!dispatch_semaphore_wait(b->rings, DISPATCH_TIME_NOW)) {
    }
  }
}
void vsnd_bell_free(vsnd_bell *b) {
  if (b) {
    dispatch_release(b->rings);
    free(b);
  }
}

void vsnd_yield(void) { sched_yield(); }
