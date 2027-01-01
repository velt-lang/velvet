// velvet/sound (internal), Android: the device by AAudio, the system's own since Android 8.1. (The thread, the clock and the bell:
// native/linux/thread.c.) The system turns our 48000 frames a second into what the device wants, and goes to another device by
// itself only where the stream says so: else it says that this one is gone, and another is opened.
#include <aaudio/AAudio.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "../device.h"

// A device is never given back to the memory: the system calls `lost` on a thread of its own, which nothing waits for, and that call
// may still be on its way when the stream is closed. So few bytes stay for each device that went.
struct vsnd_device {
  vsnd_output *output;
  AAudioStream *stream;
  atomic_int gone;
  // Held while the system's threads are in the output, and while `closed` is set: so once it is set none of them is there, or comes
  // again. (That AAudioStream_close waits for a call that runs is written nowhere that we know of.)
  pthread_mutex_t lock;
  int closed;
};

// On the system's thread of real-time priority.
static aaudio_data_callback_result_t fill(AAudioStream *s, void *of, void *into, int32_t frames) {
  (void)s;
  vsnd_device *d = of;
  // (It waits for nobody. Who has the lock is closing it or says that it is lost: then it is silent.)
  const int ours = !pthread_mutex_trylock(&d->lock);
  const int open = ours && !d->closed;
  if (open) vsnd_output_take(d->output, into, frames);
  else memset(into, 0, (size_t)frames * 2 * sizeof(float));
  const aaudio_data_callback_result_t next = ours && !open ? AAUDIO_CALLBACK_RESULT_STOP : AAUDIO_CALLBACK_RESULT_CONTINUE;
  if (ours) pthread_mutex_unlock(&d->lock);
  return next;
}
// Headphones were pulled out, or the system took the device. Closing is the output's thread's, never done here.
static void lost(AAudioStream *s, void *of, aaudio_result_t why) {
  (void)s, (void)why;
  vsnd_device *d = of;
  atomic_store(&d->gone, 1);
  pthread_mutex_lock(&d->lock);
  if (!d->closed) vsnd_output_look(d->output);
  pthread_mutex_unlock(&d->lock);
}

vsnd_device *vsnd_device_open(vsnd_output *o) {
  AAudioStreamBuilder *b;
  vsnd_device *d = calloc(1, sizeof *d);
  if (!d || AAudio_createStreamBuilder(&b) != AAUDIO_OK) {
    free(d);
    return NULL;
  }
  d->output = o;
  pthread_mutex_init(&d->lock, NULL);
  AAudioStreamBuilder_setFormat(b, AAUDIO_FORMAT_PCM_FLOAT);
  AAudioStreamBuilder_setChannelCount(b, 2);
  AAudioStreamBuilder_setSampleRate(b, VSND_RATE);
  AAudioStreamBuilder_setPerformanceMode(b, AAUDIO_PERFORMANCE_MODE_LOW_LATENCY);
  AAudioStreamBuilder_setUsage(b, AAUDIO_USAGE_GAME);
  AAudioStreamBuilder_setDataCallback(b, fill, d);
  AAudioStreamBuilder_setErrorCallback(b, lost, d);
  aaudio_result_t opened = AAudioStreamBuilder_openStream(b, &d->stream);
  AAudioStreamBuilder_delete(b);
  if (opened != AAUDIO_OK) {
    free(d); // (no stream, so no call of the system's knows it)
    return NULL;
  }
  // What was asked for is what the callback fills: anything else would be noise.
  if (AAudioStream_getFormat(d->stream) != AAUDIO_FORMAT_PCM_FLOAT || AAudioStream_getChannelCount(d->stream) != 2 ||
      AAudioStream_getSampleRate(d->stream) != VSND_RATE) {
    vsnd_device_close(d);
    return NULL;
  }
  return d;
}
int32_t vsnd_device_start(vsnd_device *d) { return AAudioStream_requestStart(d->stream) == AAUDIO_OK; }
int32_t vsnd_device_gone(vsnd_device *d) {
  return atomic_load(&d->gone) || AAudioStream_getState(d->stream) == AAUDIO_STREAM_STATE_DISCONNECTED;
}
// What was written and isn't heard yet, by the newest frame whose time the system knows.
double vsnd_device_latency(vsnd_device *d) {
  int64_t frame, at;
  struct timespec now;
  if (AAudioStream_getTimestamp(d->stream, CLOCK_MONOTONIC, &frame, &at) != AAUDIO_OK) return 0;
  clock_gettime(CLOCK_MONOTONIC, &now);
  double since = (double)(now.tv_sec * (int64_t)1000000000 + now.tv_nsec - at) / 1e9;
  double ahead = (double)(AAudioStream_getFramesWritten(d->stream) - frame) / VSND_RATE - since;
  return ahead > 0 ? ahead : 0;
}
void vsnd_device_close(vsnd_device *d) {
  pthread_mutex_lock(&d->lock);
  d->closed = 1;
  pthread_mutex_unlock(&d->lock);
  AAudioStream_requestStop(d->stream);
  AAudioStream_close(d->stream);
}
