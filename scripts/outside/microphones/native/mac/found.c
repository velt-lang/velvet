#include "../found.h"
#include <CoreAudio/CoreAudio.h>

// Of all the sound devices those that have a stream to read from.
int32_t microphones_found(void) {
  AudioObjectPropertyAddress all = {kAudioHardwarePropertyDevices, kAudioObjectPropertyScopeGlobal, 0};
  AudioObjectPropertyAddress input = {kAudioDevicePropertyStreams, kAudioObjectPropertyScopeInput, 0};
  AudioObjectID ids[64];
  UInt32 size = sizeof ids;
  int32_t found = 0;
  if (AudioObjectGetPropertyData(kAudioObjectSystemObject, &all, 0, NULL, &size, ids) != noErr) return 0;
  for (UInt32 i = 0; i < size / sizeof ids[0]; i++) {
    UInt32 streams = 0;
    found += AudioObjectGetPropertyDataSize(ids[i], &input, 0, NULL, &streams) == noErr && streams > 0;
  }
  return found;
}
