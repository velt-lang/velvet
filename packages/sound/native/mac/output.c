// The device: CoreAudio's default output unit, which follows the user's choice by itself. Somebody still
// has to look after it: headphones that go, a device that fails or none at all. A queue of its own looks
// every tenth of a second whether the device took anything; if not, it lets the mixer's time go on unheard
// in the device's place, and opens the unit anew.
#include <AudioToolbox/AudioToolbox.h>
#include <CoreAudio/CoreAudio.h>
#include <dispatch/dispatch.h>
#include <sched.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "../mixer.h"

#define TICK_MS 100
// How many ticks without a sign of life before the mixer's time goes on without the device, and before the
// unit is opened anew. One just opened gets longer: wireless headphones take seconds to wake up, and
// opened anew each time before they did they would never play.
#define PATIENCE 5
#define PATIENCE_NEW 50
#define PIECE 512

struct vsnd_output {
  vsnd_mixer *mixer;
  int32_t turn;
  int silent;
  atomic_int taken; // counts the device's calls
  atomic_int heard;
  atomic_int quiet; // the device was given silence, as the mixer's turn is another's now
  float seam[VSND_SEAM]; // the audio thread's, or nobody's while there is no unit
  // The queue's own.
  dispatch_queue_t queue;
  dispatch_source_t timer;
  AudioUnit unit;
  int seen, idle, failed, refusals;
  int fresh; // the unit was opened, and has taken nothing yet
  // Tests: seconds that it takes to open a unit, and ticks before the unit takes anything.
  double opening;
  int deaf;
  uint64_t last; // when the mixer's time was last known to go on, ns
};

// The audio thread.
static OSStatus take(void *context, AudioUnitRenderActionFlags *flags, const AudioTimeStamp *time,
                     UInt32 bus, UInt32 frames, AudioBufferList *into) {
  (void)time, (void)bus;
  vsnd_output *o = context;
  AudioBuffer *b = &into->mBuffers[0];
  int32_t sounds = vsnd_mix_out(o->mixer, o->turn, o->seam, b->mData, frames);
  atomic_store_explicit(&o->quiet, !sounds, memory_order_relaxed);
  if (o->silent || !sounds) {
    memset(b->mData, 0, b->mDataByteSize);
    *flags |= kAudioUnitRenderAction_OutputIsSilence;
  }
  atomic_fetch_add_explicit(&o->taken, 1, memory_order_relaxed);
  return noErr;
}

static int there_is_a_device(void) {
  AudioObjectPropertyAddress which = {kAudioHardwarePropertyDefaultOutputDevice,
                                      kAudioObjectPropertyScopeGlobal,
                                      kAudioObjectPropertyElementMain};
  AudioObjectID device = kAudioObjectUnknown;
  UInt32 size = sizeof device;
  return AudioObjectGetPropertyData(kAudioObjectSystemObject, &which, 0, NULL, &size, &device) ==
             noErr &&
         device != kAudioObjectUnknown;
}

static void shut(vsnd_output *o) {
  if (o->unit) {
    // Once this is done the audio thread calls no more.
    AudioOutputUnitStop(o->unit);
    AudioUnitUninitialize(o->unit);
    AudioComponentInstanceDispose(o->unit);
    o->unit = NULL;
  }
  atomic_store(&o->heard, 0);
}

static void open_unit(vsnd_output *o) {
  if (o->opening > 0) {
    usleep((useconds_t)(o->opening * 1e6));
  }
  if (o->refusals > 0) {
    o->refusals--;
    return;
  }
  AudioComponentDescription what = {kAudioUnitType_Output, kAudioUnitSubType_DefaultOutput,
                                    kAudioUnitManufacturer_Apple, 0, 0};
  AudioComponent c = AudioComponentFindNext(NULL, &what);
  if (!there_is_a_device() || !c || AudioComponentInstanceNew(c, &o->unit) != noErr) {
    o->unit = NULL;
    return;
  }
  memset(o->seam, 0, sizeof o->seam);
  // The unit turns our rate into the device's, whichever device comes.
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
  if (AudioUnitSetProperty(o->unit, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Input, 0, &format,
                           sizeof format) != noErr ||
      AudioUnitSetProperty(o->unit, kAudioUnitProperty_SetRenderCallback, kAudioUnitScope_Input, 0,
                           &from, sizeof from) != noErr ||
      (o->silent && AudioUnitSetParameter(o->unit, kHALOutputParam_Volume, kAudioUnitScope_Global, 0, 0,
                                          0) != noErr) ||
      AudioUnitInitialize(o->unit) != noErr ||
      (!o->deaf && AudioOutputUnitStart(o->unit) != noErr)) {
    shut(o);
  }
  o->fresh = 1;
}

static void look(void *context) {
  vsnd_output *o = context;
  vsnd_mixer_tidy(o->mixer);
  uint64_t now = clock_gettime_nsec_np(CLOCK_UPTIME_RAW);
  int taken = atomic_load(&o->taken);
  if (taken != o->seen) {
    o->seen = taken;
    o->idle = o->failed = o->fresh = 0;
    o->last = now;
    atomic_store(&o->heard, 1);
    return;
  }
  atomic_store(&o->heard, 0);
  o->idle++;
  if (o->unit && o->fresh && o->idle == o->deaf) {
    AudioOutputUnitStart(o->unit);
  }
  o->failed |= o->idle >= PATIENCE;
  if (o->idle >= (o->unit && o->fresh ? PATIENCE_NEW : PATIENCE)) {
    o->idle = 0;
    shut(o);
    open_unit(o);
  }
  if (o->unit && !o->failed) {
    // It is on its way: what was played first must not be gone by the time it is heard.
    o->last = now;
    return;
  }
  // At most a second at once: after a sleep nobody waits for the hours in between.
  uint64_t gone = now - o->last < NSEC_PER_SEC ? now - o->last : NSEC_PER_SEC;
  o->last = now;
  for (int64_t left = (int64_t)(gone * VSND_RATE / NSEC_PER_SEC); left > 0; left -= PIECE) {
    float unheard[PIECE * 2];
    vsnd_mix_live(o->mixer, o->turn, unheard, left < PIECE ? left : PIECE);
  }
}

// The last of the queue's.
static void finish(void *context) {
  vsnd_output *o = context;
  // The device gets the end of the wave first; one that asks for no more is not waited for long.
  for (int ms = 0; ms < 100 && atomic_load(&o->heard) && !atomic_load(&o->quiet); ms++) {
    usleep(1000);
  }
  shut(o);
  vsnd_mixer_drop(o->mixer);
  dispatch_release(o->timer);
  dispatch_release(o->queue);
  free(o);
}

static void begin(void *context) {
  vsnd_output *o = context;
  o->last = clock_gettime_nsec_np(CLOCK_UPTIME_RAW);
  open_unit(o);
}

vsnd_output *vsnd_output_open(vsnd_mixer *m, int32_t turn, int32_t silent, double opening) {
  vsnd_output *o = calloc(1, sizeof *o);
  if (!o) {
    return NULL;
  }
  o->mixer = m;
  o->turn = turn;
  o->silent = silent;
  o->opening = opening;
  o->queue = dispatch_queue_create("sound output", DISPATCH_QUEUE_SERIAL);
  // Opening a device can take long (headphones that wake up): not on the caller's thread.
  dispatch_async_f(o->queue, o, begin);
  o->timer = dispatch_source_create(DISPATCH_SOURCE_TYPE_TIMER, 0, 0, o->queue);
  dispatch_set_context(o->timer, o);
  dispatch_source_set_event_handler_f(o->timer, look);
  dispatch_source_set_cancel_handler_f(o->timer, finish);
  dispatch_source_set_timer(o->timer, dispatch_time(DISPATCH_TIME_NOW, TICK_MS * NSEC_PER_MSEC),
                            TICK_MS * NSEC_PER_MSEC, 10 * NSEC_PER_MSEC);
  dispatch_resume(o->timer);
  return o;
}

// The queue may be waiting for a device: it is not waited for, and does the rest when it can.
void vsnd_output_close(vsnd_output *o) { dispatch_source_cancel(o->timer); }

int32_t vsnd_output_heard(vsnd_output *o) { return atomic_load(&o->heard); }

static void stop_unit(void *context) {
  vsnd_output *o = context;
  if (o->unit) {
    AudioOutputUnitStop(o->unit);
  }
}
void vsnd_output_break(vsnd_output *o, int32_t refusals, int32_t deaf) {
  dispatch_suspend(o->timer);
  dispatch_sync_f(o->queue, o, stop_unit);
  // Nothing of the queue's runs now.
  o->refusals = refusals;
  o->deaf = deaf;
  dispatch_resume(o->timer);
}

void vsnd_yield(void) { sched_yield(); }
