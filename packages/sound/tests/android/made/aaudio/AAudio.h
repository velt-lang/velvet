// tests/android/made: of AAudio's header as much as native/android/device.c names, for device.c beside it, which plays the system. Written
// from its documentation: developer.android.com/ndk/reference/group/audio
#include <stdint.h>
#include <time.h>

typedef struct AAudioStream AAudioStream;
typedef struct AAudioStreamBuilder AAudioStreamBuilder;
typedef int32_t aaudio_result_t, aaudio_data_callback_result_t, aaudio_format_t, aaudio_stream_state_t;
enum { AAUDIO_OK = 0, AAUDIO_ERROR_DISCONNECTED = -899 };
enum { AAUDIO_CALLBACK_RESULT_CONTINUE = 0, AAUDIO_CALLBACK_RESULT_STOP = 1 };
enum { AAUDIO_FORMAT_PCM_I16 = 1, AAUDIO_FORMAT_PCM_FLOAT = 2 };
enum { AAUDIO_PERFORMANCE_MODE_LOW_LATENCY = 12, AAUDIO_USAGE_GAME = 14 };
enum { AAUDIO_STREAM_STATE_STARTED = 4, AAUDIO_STREAM_STATE_DISCONNECTED = 13 };
typedef aaudio_data_callback_result_t (*AAudioStream_dataCallback)(AAudioStream *s, void *of, void *into, int32_t frames);
typedef void (*AAudioStream_errorCallback)(AAudioStream *s, void *of, aaudio_result_t why);

aaudio_result_t AAudio_createStreamBuilder(AAudioStreamBuilder **b);
void AAudioStreamBuilder_setFormat(AAudioStreamBuilder *b, aaudio_format_t format);
void AAudioStreamBuilder_setChannelCount(AAudioStreamBuilder *b, int32_t count);
void AAudioStreamBuilder_setSampleRate(AAudioStreamBuilder *b, int32_t rate);
void AAudioStreamBuilder_setPerformanceMode(AAudioStreamBuilder *b, int32_t mode);
void AAudioStreamBuilder_setUsage(AAudioStreamBuilder *b, int32_t usage);
void AAudioStreamBuilder_setDataCallback(AAudioStreamBuilder *b, AAudioStream_dataCallback call, void *of);
void AAudioStreamBuilder_setErrorCallback(AAudioStreamBuilder *b, AAudioStream_errorCallback call, void *of);
aaudio_result_t AAudioStreamBuilder_openStream(AAudioStreamBuilder *b, AAudioStream **s);
aaudio_result_t AAudioStreamBuilder_delete(AAudioStreamBuilder *b);
aaudio_format_t AAudioStream_getFormat(AAudioStream *s);
int32_t AAudioStream_getChannelCount(AAudioStream *s);
int32_t AAudioStream_getSampleRate(AAudioStream *s);
aaudio_result_t AAudioStream_requestStart(AAudioStream *s);
aaudio_result_t AAudioStream_requestStop(AAudioStream *s);
aaudio_result_t AAudioStream_close(AAudioStream *s);
aaudio_stream_state_t AAudioStream_getState(AAudioStream *s);
aaudio_result_t AAudioStream_getTimestamp(AAudioStream *s, clockid_t clock, int64_t *frame, int64_t *at);
int64_t AAudioStream_getFramesWritten(AAudioStream *s);
