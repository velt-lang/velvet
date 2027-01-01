// parked/android (not part of the product): an AAudio output in the shape of packages/sound/native/device.h: a callback on the system's thread,
// 32-bit floats, two channels. It plays silence for a second and says what it got. Runs by itself in a shell.
#include <aaudio/AAudio.h>
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

static atomic_int calls, most;
static aaudio_data_callback_result_t fill(AAudioStream *s, void *of, void *into, int32_t frames) {
  (void)of;
  memset(into, 0, (size_t)(frames * AAudioStream_getChannelCount(s)) * sizeof(float));
  atomic_fetch_add(&calls, 1);
  if (frames > atomic_load(&most)) atomic_store(&most, frames);
  return AAUDIO_CALLBACK_RESULT_CONTINUE;
}
static void gone(AAudioStream *s, void *of, aaudio_result_t why) {
  (void)s; (void)of;
  printf("gone: %s\n", AAudio_convertResultToText(why));
}
int main(void) {
  AAudioStreamBuilder *b;
  AAudioStream *s;
  if (AAudio_createStreamBuilder(&b)) return 1;
  AAudioStreamBuilder_setFormat(b, AAUDIO_FORMAT_PCM_FLOAT);
  AAudioStreamBuilder_setChannelCount(b, 2);
  AAudioStreamBuilder_setSampleRate(b, 48000); // what we mix in: the system turns it into the device's
  AAudioStreamBuilder_setPerformanceMode(b, AAUDIO_PERFORMANCE_MODE_LOW_LATENCY);
  AAudioStreamBuilder_setUsage(b, AAUDIO_USAGE_GAME);
  AAudioStreamBuilder_setDataCallback(b, fill, NULL);
  AAudioStreamBuilder_setErrorCallback(b, gone, NULL);
  aaudio_result_t r = AAudioStreamBuilder_openStream(b, &s);
  AAudioStreamBuilder_delete(b);
  if (r) return printf("no output: %s\n", AAudio_convertResultToText(r)), 1;
  printf("%d a second, %d channels, format %d, mode %d, %d frames a burst, room for %d\n", AAudioStream_getSampleRate(s),
         AAudioStream_getChannelCount(s), AAudioStream_getFormat(s), AAudioStream_getPerformanceMode(s), AAudioStream_getFramesPerBurst(s),
         AAudioStream_getBufferCapacityInFrames(s));
  r = AAudioStream_requestStart(s);
  // (A try's own length, not a wait for something.)
  nanosleep(&(struct timespec){1, 0}, NULL);
  int64_t frame, at;
  aaudio_result_t stamp = AAudioStream_getTimestamp(s, CLOCK_MONOTONIC, &frame, &at);
  printf("start: %s, %d calls, at most %d frames, %lld read, timestamp: %s\n", AAudio_convertResultToText(r), atomic_load(&calls),
         atomic_load(&most), (long long)AAudioStream_getFramesRead(s), AAudio_convertResultToText(stamp));
  AAudioStream_requestStop(s);
  return AAudioStream_close(s);
}
