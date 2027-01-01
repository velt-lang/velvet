// velvet/sound (internal), iOS: the device, which is the output unit, going by itself to whatever the system plays on (speaker,
// headphones, AirPlay), and the app's audio session, without which the unit is silent. The session is asked for only while there
// is a device, and given back with the last: an app that plays nothing never has it, and one at rest (session.m) lets the others
// go on. (The thread, the clock and the bell: mac/thread.c.)
#import <AVFAudio/AVFAudio.h>
#include <AudioToolbox/AudioToolbox.h>
#include <stdatomic.h>
#include <stdlib.h>

#include "ios.h"

struct vsnd_device {
  AudioUnit unit;
  int32_t age; // the session's, when this was opened
};

static OSStatus take(void *context, AudioUnitRenderActionFlags *flags, const AudioTimeStamp *time, UInt32 bus, UInt32 frames,
                     AudioBufferList *into) {
  (void)flags, (void)time, (void)bus;
  vsnd_output_take(context, into->mBuffers[0].mData, frames);
  return noErr;
}

// How many devices there are: the session is ours while there is one.
static atomic_int devices;
// 0: the system refuses, as during a call.
static int session_taken(void) {
  @autoreleasepool {
    AVAudioSession *all = AVAudioSession.sharedInstance;
    // Beside other apps' music, and silent when the phone's switch says so, as a game is. An app that plays music itself wants
    // AVAudioSessionCategoryPlayback: that is the app's to say, and sound.h has no word for it yet.
    [all setCategory:AVAudioSessionCategoryAmbient error:NULL];
    [all setPreferredSampleRate:VSND_RATE error:NULL];
    if (![all setActive:YES error:NULL]) return 0;
  }
  atomic_fetch_add(&devices, 1);
  return 1;
}
// The others hear that they may go on.
static void session_given(void) {
  if (atomic_fetch_sub(&devices, 1) != 1) return;
  @autoreleasepool {
    [AVAudioSession.sharedInstance setActive:NO withOptions:AVAudioSessionSetActiveOptionNotifyOthersOnDeactivation error:NULL];
  }
}

vsnd_device *vsnd_device_open(vsnd_output *o) {
  vsnd_session_listen();
  vsnd_device *d = calloc(1, sizeof *d);
  if (!d) return NULL;
  d->age = vsnd_session_age();
  AudioComponentDescription what = {kAudioUnitType_Output, kAudioUnitSubType_RemoteIO, kAudioUnitManufacturer_Apple, 0, 0};
  AudioComponent c = AudioComponentFindNext(NULL, &what);
  if (!c || !session_taken()) {
    free(d);
    return NULL;
  }
  if (AudioComponentInstanceNew(c, &d->unit) != noErr) {
    session_given();
    free(d);
    return NULL;
  }
  AudioStreamBasicDescription format = {.mSampleRate = VSND_RATE, .mFormatID = kAudioFormatLinearPCM,
                                        .mFormatFlags = kAudioFormatFlagsNativeFloatPacked, .mBytesPerPacket = 8,
                                        .mFramesPerPacket = 1, .mBytesPerFrame = 8, .mChannelsPerFrame = 2, .mBitsPerChannel = 32};
  AURenderCallbackStruct from = {take, o};
  if (AudioUnitSetProperty(d->unit, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Input, 0, &format, sizeof format) != noErr ||
      AudioUnitSetProperty(d->unit, kAudioUnitProperty_SetRenderCallback, kAudioUnitScope_Input, 0, &from, sizeof from) != noErr ||
      AudioUnitInitialize(d->unit) != noErr) {
    vsnd_device_close(d);
    return NULL;
  }
  return d;
}

int32_t vsnd_device_start(vsnd_device *d) { return AudioOutputUnitStart(d->unit) == noErr; }
// The system's sound service ended and began anew: what was made of the old one is nothing's any more.
int32_t vsnd_device_gone(vsnd_device *d) { return d->age != vsnd_session_age(); }
double vsnd_device_latency(vsnd_device *d) {
  (void)d;
  @autoreleasepool {
    AVAudioSession *all = AVAudioSession.sharedInstance;
    return all.outputLatency + all.IOBufferDuration;
  }
}

void vsnd_device_close(vsnd_device *d) {
  AudioOutputUnitStop(d->unit);
  AudioUnitUninitialize(d->unit);
  AudioComponentInstanceDispose(d->unit);
  free(d);
  session_given();
}
