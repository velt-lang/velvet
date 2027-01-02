// Sound by PipeWire. It turns our 48000 frames of 2 floats into what the device wants, and its session manager
// takes the stream along when the user chooses another device or one is pulled out. It calls on a thread of its
// own, for which it gets real-time priority itself, from the system or from rtkit.
#include <pipewire/context.h>
#include <pipewire/extensions/metadata.h>
#include <pipewire/keys.h>
#include <pipewire/stream.h>
#include <pipewire/thread-loop.h>
#include <pipewire/type.h>
#include <spa/param/audio/raw.h>
#include <spa/param/format.h>

#include <dlfcn.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "linux.h"

// `pw_stream_get_time_n` came with 0.3.50: what is older has other buffers too, and counts as not there.
#define FUNCTIONS(X)                                                                                     \
  X(pw_thread_loop_new) X(pw_thread_loop_destroy) X(pw_thread_loop_get_loop) X(pw_thread_loop_start)     \
  X(pw_thread_loop_stop) X(pw_thread_loop_lock) X(pw_thread_loop_unlock) X(pw_thread_loop_signal)        \
  X(pw_thread_loop_timed_wait) X(pw_properties_new) X(pw_context_new) X(pw_context_destroy)              \
  X(pw_context_connect) X(pw_core_disconnect) X(pw_proxy_destroy) X(pw_stream_new) X(pw_stream_destroy)  \
  X(pw_stream_add_listener) X(pw_stream_connect) X(pw_stream_set_active) X(pw_stream_dequeue_buffer)     \
  X(pw_stream_queue_buffer) X(pw_stream_get_time_n)
#define DEFINE(name) static __typeof__(name) *f_##name;
FUNCTIONS(DEFINE)

static int there; // the library is
static void load(void) {
  void *lib = dlopen("libpipewire-0.3.so.0", RTLD_NOW | RTLD_LOCAL);
  if (!lib) {
    return;
  }
  void (*init)(int *, char ***) = (void (*)(int *, char ***))dlsym(lib, "pw_init");
  int ok = init != NULL;
#define FIND(name) ok = ok && (*(void **)&f_##name = dlsym(lib, #name)) != NULL;
  FUNCTIONS(FIND)
  if (ok) {
    init(NULL, NULL);
  }
  there = ok;
}

// The session manager links a stream to the default device. It may fail to for as long as it runs (WirePlumber 0.4.17, begun on
// a busy machine): each new stream ends at once or waits for ever, though the device is there. One that names the device it
// links even then. So after a stream that was started and never asked for a frame the next one names the default, as OpenAL Soft
// always does, and after such a one that got nothing either the next has no name again, and so on in turns.
static atomic_int by_name;
enum { NAME = 256 };

struct vsnd_pipewire {
  vsnd_output *output;
  struct pw_thread_loop *loop;
  struct pw_context *context;
  struct pw_core *core;
  struct pw_registry *registry;
  struct pw_metadata *metadata; // where the default is told; only for a stream by name
  struct pw_stream *stream;
  struct spa_hook of_core, of_registry, of_metadata, of_stream;
  int answers, sinks; // the loop's
  int by_name;
  char first[NAME], chosen[NAME]; // the names of the first device and the default, "": none
  char target[NAME]; // the device that the stream names, "": it has no name
  int started;
  atomic_int asked; // for a frame
  atomic_int failed;
  _Atomic float latency;
};

// A second at most for an answer: a service that hangs is as good as none.
enum { WAIT_S = 1 };

static void fail(vsnd_pipewire *p) {
  if (!atomic_exchange(&p->failed, 1)) {
    vsnd_output_look(p->output);
  }
  f_pw_thread_loop_signal(p->loop, false);
}

static void on_done(void *context, uint32_t id, int seq) {
  (void)seq;
  vsnd_pipewire *p = context;
  if (id == PW_ID_CORE) {
    p->answers++;
    f_pw_thread_loop_signal(p->loop, false);
  }
}
static void on_error(void *context, uint32_t id, int seq, int res, const char *message) {
  (void)seq, (void)res, (void)message;
  if (id == PW_ID_CORE) {
    fail(context); // the service is gone
  }
}
static const struct pw_core_events core_events = {
    .version = PW_VERSION_CORE_EVENTS, .done = on_done, .error = on_error};

// Of `{"name":"alsa_output…"}`, as the default is written; what has a sign in it that would have to be read otherwise is no name.
static void read_name(const char *json, char name[NAME]) {
  name[0] = 0;
  const char *at = json ? strstr(json, "\"name\"") : NULL;
  at = at ? strchr(at + 6, ':') : NULL;
  at = at ? strchr(at, '"') : NULL;
  const size_t n = at ? strcspn(at + 1, "\"\\") : 0;
  if (n && n < NAME && at[1 + n] == '"') {
    memcpy(name, at + 1, n);
    name[n] = 0;
  }
}
static int on_property(void *context, uint32_t subject, const char *key, const char *type, const char *value) {
  (void)type;
  vsnd_pipewire *p = context;
  if (subject == PW_ID_CORE && key && !strcmp(key, "default.audio.sink")) {
    read_name(value, p->chosen);
    // The user chose another device, or plugged one in. A stream by name might stay where it is, so it is opened anew: without a
    // name, as it did play.
    if (p->target[0] && p->chosen[0] && strcmp(p->chosen, p->target)) {
      fail(p);
    }
  }
  return 0;
}
static const struct pw_metadata_events metadata_events = {.version = PW_VERSION_METADATA_EVENTS,
                                                          .property = on_property};

static void on_global(void *context, uint32_t id, uint32_t permissions, const char *type, uint32_t version,
                      const struct spa_dict *props) {
  (void)permissions, (void)version;
  vsnd_pipewire *p = context;
  const char *class = props ? spa_dict_lookup(props, PW_KEY_MEDIA_CLASS) : NULL;
  if (class && (!strcmp(class, "Audio/Sink") || !strcmp(class, "Audio/Duplex"))) {
    const char *name = spa_dict_lookup(props, PW_KEY_NODE_NAME);
    if (!p->sinks++ && name && strlen(name) < NAME) {
      strcpy(p->first, name);
    }
  }
  const char *of = p->by_name && !p->metadata && props && !strcmp(type, PW_TYPE_INTERFACE_Metadata)
                       ? spa_dict_lookup(props, "metadata.name")
                       : NULL;
  if (of && !strcmp(of, "default")) {
    p->metadata = pw_registry_bind(p->registry, id, type, PW_VERSION_METADATA, 0);
    if (p->metadata) {
      pw_metadata_add_listener(p->metadata, &p->of_metadata, &metadata_events, p);
    }
  }
}
static const struct pw_registry_events registry_events = {.version = PW_VERSION_REGISTRY_EVENTS,
                                                          .global = on_global};

static void on_state(void *context, enum pw_stream_state old, enum pw_stream_state state,
                     const char *error) {
  (void)old, (void)error;
  if (state == PW_STREAM_STATE_ERROR || state == PW_STREAM_STATE_UNCONNECTED) {
    fail(context);
  }
}
// On PipeWire's thread of real-time priority: none of these calls waits or asks for memory.
static void on_process(void *context) {
  vsnd_pipewire *p = context;
  struct pw_buffer *b = f_pw_stream_dequeue_buffer(p->stream);
  if (!b) {
    return;
  }
  struct spa_data *d = &b->buffer->datas[0];
  atomic_store_explicit(&p->asked, 1, memory_order_relaxed);
  uint64_t n = d->data ? d->maxsize / (2 * sizeof(float)) : 0;
  if (b->requested && b->requested < n) {
    n = b->requested;
  }
  if (n) {
    vsnd_output_take(p->output, d->data, (int64_t)n);
  }
  d->chunk->offset = 0;
  d->chunk->stride = 2 * sizeof(float);
  d->chunk->size = (uint32_t)(n * 2 * sizeof(float));
  f_pw_stream_queue_buffer(p->stream, b);
  // What the graph and the device still have before these, in the graph's own time, and what the stream has.
  struct pw_time t = {0};
  if (!f_pw_stream_get_time_n(p->stream, &t, sizeof t) && t.rate.denom) {
    const double ahead = (double)(t.delay + (int64_t)t.buffered) * t.rate.num / t.rate.denom;
    atomic_store_explicit(&p->latency, ahead > 0 ? (float)ahead : 0, memory_order_relaxed);
  }
}
static const struct pw_stream_events stream_events = {
    .version = PW_VERSION_STREAM_EVENTS, .state_changed = on_state, .process = on_process};

// Our format as PipeWire writes such things: an object of named numbers, each padded to 8 bytes.
typedef struct {
  struct spa_pod_prop prop; // with the value's own size and kind
  uint32_t value, pad;
} number;
static const struct {
  struct spa_pod_object object;
  number type, subtype, format, rate, channels;
  struct spa_pod_prop position;
  struct spa_pod each;
  uint32_t sides[2];
} OURS = {
#define NUMBER(name, kind, n) \
  { .prop = {.key = (name), .value = {sizeof(uint32_t), (kind)}}, .value = (n) }
    .object = {{sizeof OURS - sizeof(struct spa_pod), SPA_TYPE_Object},
               {SPA_TYPE_OBJECT_Format, SPA_PARAM_EnumFormat}},
    .type = NUMBER(SPA_FORMAT_mediaType, SPA_TYPE_Id, SPA_MEDIA_TYPE_audio),
    .subtype = NUMBER(SPA_FORMAT_mediaSubtype, SPA_TYPE_Id, SPA_MEDIA_SUBTYPE_raw),
    .format = NUMBER(SPA_FORMAT_AUDIO_format, SPA_TYPE_Id, SPA_AUDIO_FORMAT_F32),
    .rate = NUMBER(SPA_FORMAT_AUDIO_rate, SPA_TYPE_Int, VSND_RATE),
    .channels = NUMBER(SPA_FORMAT_AUDIO_channels, SPA_TYPE_Int, 2),
    .position = {.key = SPA_FORMAT_AUDIO_position,
                 .value = {sizeof(struct spa_pod) + 2 * sizeof(uint32_t), SPA_TYPE_Array}},
    .each = {sizeof(uint32_t), SPA_TYPE_Id},
    .sides = {SPA_AUDIO_CHANNEL_FL, SPA_AUDIO_CHANNEL_FR},
};

// With the loop locked. Whether the service answered: after all that it had to tell until then.
static int answer(vsnd_pipewire *p) {
  const int before = p->answers;
  pw_core_sync(p->core, PW_ID_CORE, 0);
  while (p->answers == before && !atomic_load(&p->failed) && !f_pw_thread_loop_timed_wait(p->loop, WAIT_S)) {
  }
  return p->answers > before;
}
// The same. Whether the service runs and has something to play on.
static int find_sinks(vsnd_pipewire *p) {
  p->core = f_pw_context_connect(p->context, NULL, 0);
  if (!p->core) {
    return 0;
  }
  pw_core_add_listener(p->core, &p->of_core, &core_events, p);
  p->registry = pw_core_get_registry(p->core, PW_VERSION_REGISTRY, 0);
  if (!p->registry) {
    return 0;
  }
  pw_registry_add_listener(p->registry, &p->of_registry, &registry_events, p);
  // The second one brings what the default is.
  return answer(p) && p->sinks > 0 && (!p->metadata || answer(p));
}
static int connect_stream(vsnd_pipewire *p) {
  if (p->by_name) {
    strcpy(p->target, p->chosen[0] ? p->chosen : p->first);
  }
  p->stream = f_pw_stream_new(
      p->core, "sound",
      f_pw_properties_new(PW_KEY_MEDIA_TYPE, "Audio", PW_KEY_MEDIA_CATEGORY, "Playback", PW_KEY_MEDIA_ROLE,
                          "Game", PW_KEY_NODE_LATENCY, "512/48000",
                          p->target[0] ? PW_KEY_TARGET_OBJECT : NULL, p->target, NULL));
  if (!p->stream) {
    return 0;
  }
  f_pw_stream_add_listener(p->stream, &p->of_stream, &stream_events, p);
  const struct spa_pod *format = &OURS.object.pod;
  return f_pw_stream_connect(p->stream, PW_DIRECTION_OUTPUT, PW_ID_ANY,
                             PW_STREAM_FLAG_AUTOCONNECT | PW_STREAM_FLAG_MAP_BUFFERS |
                                 PW_STREAM_FLAG_RT_PROCESS | PW_STREAM_FLAG_INACTIVE,
                             &format, 1) >= 0;
}

// Where the library looks for the service: a socket by a name, in the user's folder or the system's.
uint64_t vsnd_pipewire_place(void) {
  const char *name = getenv("PIPEWIRE_REMOTE"), *own = getenv("PIPEWIRE_RUNTIME_DIR");
  const char *const folders[] = {own ? own : getenv("XDG_RUNTIME_DIR"), "/run/pipewire"};
  uint64_t place = 0;
  for (int i = 0; i < 2; i++) {
    char path[512];
    struct stat s;
    const int n = folders[i] ? snprintf(path, sizeof path, "%s/%s", folders[i], name ? name : "pipewire-0") : 0;
    place *= 31;
    if (n > 0 && n < (int)sizeof path && !stat(path, &s)) {
      place += (uint64_t)s.st_ino * 1000003 + (uint64_t)s.st_ctim.tv_sec * 1000000007 + (uint64_t)s.st_ctim.tv_nsec + 1;
    }
  }
  return place;
}

vsnd_pipewire *vsnd_pipewire_open(vsnd_output *o, int *answers) {
  *answers = 0;
  static pthread_once_t once = PTHREAD_ONCE_INIT;
  pthread_once(&once, load);
  vsnd_pipewire *p = there ? calloc(1, sizeof *p) : NULL;
  if (!p) {
    return NULL;
  }
  p->output = o;
  p->by_name = atomic_load(&by_name);
  p->loop = f_pw_thread_loop_new("sound", NULL);
  // Its settings for programs with a thread of real-time priority; where they aren't, the usual ones.
  struct pw_loop *loop = p->loop ? f_pw_thread_loop_get_loop(p->loop) : NULL;
  p->context = loop ? f_pw_context_new(loop, f_pw_properties_new(PW_KEY_CONFIG_NAME, "client-rt.conf", NULL), 0)
                    : NULL;
  if (loop && !p->context) {
    p->context = f_pw_context_new(loop, NULL, 0);
  }
  if (!p->context || f_pw_thread_loop_start(p->loop) < 0) {
    vsnd_pipewire_close(p);
    return NULL;
  }
  f_pw_thread_loop_lock(p->loop);
  const int ok = find_sinks(p) && connect_stream(p);
  *answers = p->answers > 0;
  f_pw_thread_loop_unlock(p->loop);
  if (!ok) {
    vsnd_pipewire_close(p);
    return NULL;
  }
  return p;
}
int32_t vsnd_pipewire_start(vsnd_pipewire *p) {
  f_pw_thread_loop_lock(p->loop);
  p->started = 1;
  const int ok = f_pw_stream_set_active(p->stream, true) >= 0;
  f_pw_thread_loop_unlock(p->loop);
  return ok;
}
int32_t vsnd_pipewire_gone(vsnd_pipewire *p) { return atomic_load(&p->failed); }
double vsnd_pipewire_latency(vsnd_pipewire *p) {
  return atomic_load_explicit(&p->latency, memory_order_relaxed);
}
void vsnd_pipewire_close(vsnd_pipewire *p) {
  if (p->loop) {
    f_pw_thread_loop_stop(p->loop); // also while it was never started
  }
  // Closing the stream ends the calls of its thread; what it still tells us goes nowhere.
  atomic_store(&p->failed, 1);
  if (p->stream) {
    f_pw_stream_destroy(p->stream);
  }
  if (p->started) {
    atomic_store(&by_name, !p->by_name && !atomic_load(&p->asked));
  }
  if (p->metadata) {
    f_pw_proxy_destroy((struct pw_proxy *)p->metadata);
  }
  if (p->registry) {
    f_pw_proxy_destroy((struct pw_proxy *)p->registry);
  }
  if (p->core) {
    f_pw_core_disconnect(p->core);
  }
  if (p->context) {
    f_pw_context_destroy(p->context);
  }
  if (p->loop) {
    f_pw_thread_loop_destroy(p->loop);
  }
  free(p);
}
