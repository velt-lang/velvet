// The sound device on iOS, as it would lie in packages/sound/native/ios: the output unit, which goes by itself to whatever the system plays on
// (speaker, headphones, AirPlay), and the app's AVAudioSession, without which it is silent. The thread, the clock and the bell stay those of mac/device.c.
#import <AVFAudio/AVFAudio.h>
#include <AudioToolbox/AudioToolbox.h>
#include <stdatomic.h>
#include <stdlib.h>

#include "../../../packages/sound/native/device.h"

struct vsnd_device {
  AudioUnit unit;
  atomic_int gone;
  id heard[2]; // who listens to the session
};

static OSStatus take(void *context, AudioUnitRenderActionFlags *flags, const AudioTimeStamp *time, UInt32 bus, UInt32 frames, AudioBufferList *into) {
  (void)flags, (void)time, (void)bus;
  vsnd_output_take(context, into->mBuffers[0].mData, frames);
  return noErr;
}

// A call or an alarm stops the unit without a word to it, and the system's sound service may end: then a new one is opened. (While the call
// lasts that fails, and output.c asks again and again, as where no device is.)
static void listen(vsnd_device *d, vsnd_output *o) {
  NSNotificationName all[] = {AVAudioSessionInterruptionNotification, AVAudioSessionMediaServicesWereResetNotification};
  for (int i = 0; i < 2; i++) {
    d->heard[i] = [[NSNotificationCenter.defaultCenter addObserverForName:all[i] object:nil queue:nil usingBlock:^(NSNotification *n) {
      (void)n;
      atomic_store(&d->gone, 1);
      vsnd_output_look(o);
    }] retain];
  }
}

vsnd_device *vsnd_device_open(vsnd_output *o) {
  vsnd_device *d = calloc(1, sizeof *d);
  if (!d) return NULL;
  @autoreleasepool {
    // Beside other apps' music, and silent when the phone's switch says so, as a game is. An app that plays music itself wants
    // AVAudioSessionCategoryPlayback: that is the app's to say, and sound.h has no word for it yet.
    AVAudioSession *all = AVAudioSession.sharedInstance;
    [all setCategory:AVAudioSessionCategoryAmbient error:NULL];
    [all setPreferredSampleRate:VSND_RATE error:NULL];
    AudioComponentDescription what = {kAudioUnitType_Output, kAudioUnitSubType_RemoteIO, kAudioUnitManufacturer_Apple, 0, 0};
    AudioComponent c = AudioComponentFindNext(NULL, &what);
    if (![all setActive:YES error:NULL] || !c || AudioComponentInstanceNew(c, &d->unit) != noErr) {
      free(d);
      return NULL;
    }
    listen(d, o);
  }
  AudioStreamBasicDescription format = {.mSampleRate = VSND_RATE, .mFormatID = kAudioFormatLinearPCM, .mFormatFlags = kAudioFormatFlagsNativeFloatPacked,
                                        .mBytesPerPacket = 8, .mFramesPerPacket = 1, .mBytesPerFrame = 8, .mChannelsPerFrame = 2, .mBitsPerChannel = 32};
  AURenderCallbackStruct from = {take, o};
  if (AudioUnitSetProperty(d->unit, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Input, 0, &format, sizeof format) != noErr ||
      AudioUnitSetProperty(d->unit, kAudioUnitProperty_SetRenderCallback, kAudioUnitScope_Input, 0, &from, sizeof from) != noErr ||
      AudioUnitInitialize(d->unit) != noErr) {
    vsnd_device_close(d);
    return NULL;
  }
  return d;
}

int32_t vsnd_device_start(vsnd_device *d) {
  return AudioOutputUnitStart(d->unit) == noErr;
}
int32_t vsnd_device_gone(vsnd_device *d) {
  return atomic_load(&d->gone);
}
double vsnd_device_latency(vsnd_device *d) {
  (void)d;
  @autoreleasepool {
    AVAudioSession *all = AVAudioSession.sharedInstance;
    return all.outputLatency + all.IOBufferDuration;
  }
}

void vsnd_device_close(vsnd_device *d) {
  for (int i = 0; i < 2; i++) {
    [NSNotificationCenter.defaultCenter removeObserver:d->heard[i]];
    [d->heard[i] release];
  }
  AudioOutputUnitStop(d->unit);
  AudioUnitUninitialize(d->unit);
  AudioComponentInstanceDispose(d->unit);
  free(d);
}
