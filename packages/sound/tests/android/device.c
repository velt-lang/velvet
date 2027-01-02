// tests/android/device.c: Android's device (native/android/device.c) on a system that is only made up: what it opens and refuses, what a call
// of the system's finds while it is closed, and how late it says it is. It prints what is wrong. (made/: AAudio's header.)
#include <stdio.h>
#include <time.h>

static long long its_now = 5000000000ll; // nanoseconds
static int its_clock(clockid_t which, struct timespec *t) {
  (void)which;
  *t = (struct timespec){its_now / 1000000000ll, its_now % 1000000000ll};
  return 0;
}
#define clock_gettime its_clock
#include "../../native/android/device.c"
#undef clock_gettime

struct AAudioStream {
  int open;
};
static struct AAudioStream stream;
static AAudioStream_dataCallback fills;
static AAudioStream_errorCallback loses;
static vsnd_device *of; // what the system's calls are given
static int format = AAUDIO_FORMAT_PCM_FLOAT, rate = 48000, state = AAUDIO_STREAM_STATE_STARTED, known = 1, closes;
static int taken, looked, unlocked; // how often the output was asked, and how often without the lock
static float buffer[8];

static void is(const char *what, double got, double right) {
  if (got - right > 1e-9 || right - got > 1e-9) printf("%s: %g, where %g is right\n", what, got, right);
}
static int locked(void) {
  if (pthread_mutex_trylock(&of->lock)) return 1;
  pthread_mutex_unlock(&of->lock);
  return 0;
}
static int fill_once(void) {
  for (int i = 0; i < 8; i++) buffer[i] = 7;
  return fills(&stream, of, buffer, 4);
}

// The output's.
void vsnd_output_take(vsnd_output *o, float *out, int64_t frames) {
  (void)o;
  taken++, unlocked += !locked();
  for (int64_t i = 0; i < frames * 2; i++) out[i] = 1;
}
void vsnd_output_look(vsnd_output *o) { (void)o, looked++, unlocked += !locked(); }

// The system's.
aaudio_result_t AAudio_createStreamBuilder(AAudioStreamBuilder **b) { return *b = (AAudioStreamBuilder *)&stream, AAUDIO_OK; }
void AAudioStreamBuilder_setFormat(AAudioStreamBuilder *b, aaudio_format_t f) { (void)b, is("the format asked for", f, AAUDIO_FORMAT_PCM_FLOAT); }
void AAudioStreamBuilder_setChannelCount(AAudioStreamBuilder *b, int32_t n) { (void)b, is("the channels asked for", n, 2); }
void AAudioStreamBuilder_setSampleRate(AAudioStreamBuilder *b, int32_t n) { (void)b, is("the rate asked for", n, 48000); }
void AAudioStreamBuilder_setPerformanceMode(AAudioStreamBuilder *b, int32_t mode) { (void)b, (void)mode; }
void AAudioStreamBuilder_setUsage(AAudioStreamBuilder *b, int32_t usage) { (void)b, (void)usage; }
void AAudioStreamBuilder_setDataCallback(AAudioStreamBuilder *b, AAudioStream_dataCallback call, void *d) { (void)b, fills = call, of = d; }
void AAudioStreamBuilder_setErrorCallback(AAudioStreamBuilder *b, AAudioStream_errorCallback call, void *d) { (void)b, (void)d, loses = call; }
aaudio_result_t AAudioStreamBuilder_openStream(AAudioStreamBuilder *b, AAudioStream **s) {
  (void)b;
  stream.open = 1;
  return *s = &stream, AAUDIO_OK;
}
aaudio_result_t AAudioStreamBuilder_delete(AAudioStreamBuilder *b) { return (void)b, AAUDIO_OK; }
aaudio_format_t AAudioStream_getFormat(AAudioStream *s) { return (void)s, format; }
int32_t AAudioStream_getChannelCount(AAudioStream *s) { return (void)s, 2; }
int32_t AAudioStream_getSampleRate(AAudioStream *s) { return (void)s, rate; }
aaudio_result_t AAudioStream_requestStart(AAudioStream *s) { return (void)s, AAUDIO_OK; }
// The system may be in a call of its own just now, and waits for that: whoever held the lock here would wait for ever.
aaudio_result_t AAudioStream_requestStop(AAudioStream *s) {
  (void)s;
  is("the lock while the stream is stopped", locked(), 0);
  // A call that comes late: it is silent, asks the output nothing, and is the last.
  const int before = taken, heard = looked;
  is("what a late call says", fill_once(), AAUDIO_CALLBACK_RESULT_STOP);
  is("the output asked by a late call", taken, before);
  for (int i = 0; i < 8; i++) is("a late call's sound", buffer[i], 0);
  loses(&stream, of, AAUDIO_ERROR_DISCONNECTED);
  is("the output told of a loss that comes late", looked, heard);
  return AAUDIO_OK;
}
aaudio_result_t AAudioStream_close(AAudioStream *s) { return s->open = 0, closes++, AAUDIO_OK; }
aaudio_stream_state_t AAudioStream_getState(AAudioStream *s) { return (void)s, state; }
aaudio_result_t AAudioStream_getTimestamp(AAudioStream *s, clockid_t clock, int64_t *frame, int64_t *at) {
  (void)s, (void)clock;
  *frame = 48000, *at = its_now - 10000000; // a second's frame was heard a hundredth of a second ago
  return known ? AAUDIO_OK : AAUDIO_ERROR_DISCONNECTED;
}
int64_t AAudioStream_getFramesWritten(AAudioStream *s) { return (void)s, 48000 + 4800; }

int main(void) {
  // What isn't what was asked for would be noise: it is refused, and closed.
  rate = 44100;
  is("a stream of another rate", vsnd_device_open(NULL) != NULL, 0);
  rate = 48000, format = AAUDIO_FORMAT_PCM_I16;
  is("a stream of another format", vsnd_device_open(NULL) != NULL, 0);
  is("those closed", closes, 2);
  format = AAUDIO_FORMAT_PCM_FLOAT;

  vsnd_device *d = vsnd_device_open(NULL);
  if (!d) return puts("no device"), 1;
  is("whether it starts", vsnd_device_start(d), 1);
  is("what a call says", fill_once(), AAUDIO_CALLBACK_RESULT_CONTINUE);
  is("its sound", buffer[7], 1);
  // A tenth of a second was written ahead, and a hundredth has passed.
  is("how late it is", vsnd_device_latency(d), 0.09);
  known = 0;
  is("how late where the system doesn't know", vsnd_device_latency(d), 0);
  // While another has the lock a call waits for nobody, is silent, and isn't the last.
  pthread_mutex_lock(&d->lock);
  const int before = taken;
  is("what a call says then", fill_once(), AAUDIO_CALLBACK_RESULT_CONTINUE);
  is("the output asked then", taken, before);
  is("its sound then", buffer[0], 0);
  pthread_mutex_unlock(&d->lock);
  is("whether it is gone", vsnd_device_gone(d), 0);
  loses(&stream, d, AAUDIO_ERROR_DISCONNECTED);
  is("the output told of a loss", looked, 1);
  is("whether it is gone then", vsnd_device_gone(d), 1);
  vsnd_device_close(d);
  is("all closed", closes, 3);
  is("calls into the output without the lock", unlocked, 0);
  return 0;
}
