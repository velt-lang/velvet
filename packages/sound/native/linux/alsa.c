// Sound by ALSA, where no PipeWire is: its device "default", which leads to PulseAudio where that runs, or else
// to the card itself. ALSA turns our 48000 frames of 2 floats into what the card wants. The thread is ours; it
// asks for real-time priority, which the system gives only to some users. Without it a busy machine can be late
// by more than the BUFFER_US given ahead: then there is a gap, and the sound goes on after it.
#include <dlfcn.h>
#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <stdlib.h>

#include "linux.h"

// Of <alsa/asoundlib.h>, which a machine that builds need not have; it hasn't changed since ALSA 1.0.
typedef struct snd_pcm snd_pcm;
typedef void on_message(const char *file, int line, const char *function, int err, const char *format, ...);
enum { PLAYBACK = 0, NONBLOCK = 1, FLOAT_LE = 14, INTERLEAVED = 3, PREPARED = 2 };
#define FUNCTIONS(X)                                                                                  \
  X(open, int, (snd_pcm **, const char *, int, int)) X(close, int, (snd_pcm *))                       \
  X(set_params, int, (snd_pcm *, int, int, unsigned, unsigned, int, unsigned))                        \
  X(wait, int, (snd_pcm *, int)) X(writei, long, (snd_pcm *, const void *, unsigned long))            \
  X(recover, int, (snd_pcm *, int, int)) X(delay, int, (snd_pcm *, long *)) X(drop, int, (snd_pcm *))   \
  X(state, int, (snd_pcm *)) X(start, int, (snd_pcm *))
#define DEFINE(name, gives, takes) static gives(*pcm_##name) takes;
FUNCTIONS(DEFINE)
static on_message *(*set_messages)(on_message *); // for the calling thread; not in every version

enum { BUFFER_US = 40000, PIECE = 256, WAIT_MS = 100 };

static int there;
static void load(void) {
  void *lib = dlopen("libasound.so.2", RTLD_NOW | RTLD_LOCAL);
  int ok = lib != NULL;
#define FIND(name, gives, takes) ok = ok && (*(void **)&pcm_##name = dlsym(lib, "snd_pcm_" #name)) != NULL;
  FUNCTIONS(FIND)
  if (ok) {
    *(void **)&set_messages = dlsym(lib, "snd_lib_error_set_local");
  }
  there = ok;
}
// ALSA writes to the terminal each time it finds no card.
static void say_nothing(const char *file, int line, const char *function, int err, const char *format, ...) {
  (void)file, (void)line, (void)function, (void)err, (void)format;
}

struct vsnd_alsa {
  vsnd_output *output;
  snd_pcm *pcm;
  pthread_t thread;
  int started;
  atomic_int stop, failed;
  _Atomic float latency;
};

vsnd_alsa *vsnd_alsa_open(vsnd_output *o) {
  static pthread_once_t once = PTHREAD_ONCE_INIT;
  pthread_once(&once, load);
  vsnd_alsa *a = there ? calloc(1, sizeof *a) : NULL;
  if (!a) {
    return NULL;
  }
  a->output = o;
  on_message *before = set_messages ? set_messages(say_nothing) : NULL;
  // One that another program holds alone fails at once.
  int ok = pcm_open(&a->pcm, "default", PLAYBACK, NONBLOCK) >= 0;
  if (ok && pcm_set_params(a->pcm, FLOAT_LE, INTERLEAVED, 2, VSND_RATE, 1, BUFFER_US) < 0) {
    pcm_close(a->pcm);
    ok = 0;
  }
  if (set_messages) {
    set_messages(before);
  }
  if (!ok) {
    free(a);
    return NULL;
  }
  return a;
}

static void *play(void *context) {
  vsnd_alsa *a = context;
  if (set_messages) {
    set_messages(say_nothing);
  }
  pthread_setschedparam(pthread_self(), SCHED_RR, &(struct sched_param){.sched_priority = 20});
  // The first buffer is silence, and not of the mix: a device that takes it and then sleeps on, as headphones
  // that wake up, has taken nothing yet as far as output.c knows, and gets the time for it.
  float out[PIECE * 2] = {0};
  long left = PIECE; // of `out`, not written yet
  int began = 0;
  while (!atomic_load(&a->stop)) {
    // Before it plays, at first and after a gap, its buffer is filled to the brim: it begins with that, and
    // PulseAudio with nothing less, though it stops asking when only a little is free.
    const int before = pcm_state(a->pcm) == PREPARED;
    began |= !before;
    // A device that asks for nothing is seen by output.c, which then stops us.
    long err = before ? 1 : pcm_wait(a->pcm, WAIT_MS);
    if (err == 0) {
      continue;
    }
    if (err > 0) {
      if (!left) {
        if (began) {
          vsnd_output_take(a->output, out, PIECE);
        }
        left = PIECE;
      }
      err = pcm_writei(a->pcm, out + (PIECE - left) * 2, (unsigned long)left);
    }
    if (err >= 0) {
      left -= err;
      long ahead = 0;
      if (!pcm_delay(a->pcm, &ahead)) {
        atomic_store_explicit(&a->latency, ahead > 0 ? (float)ahead / VSND_RATE : 0, memory_order_relaxed);
      }
    } else if (err == -EAGAIN) {
      if (before && pcm_start(a->pcm) < 0) {
        pcm_wait(a->pcm, WAIT_MS); // full, and it neither begins nor fails: not at once again
      }
    } else if (pcm_recover(a->pcm, (int)err, 1) < 0) {
      // Late (EPIPE) or asleep (ESTRPIPE) it goes on; anything else is the end: pulled out, say.
      atomic_store(&a->failed, 1);
      vsnd_output_look(a->output);
      break;
    }
  }
  return NULL;
}
int32_t vsnd_alsa_start(vsnd_alsa *a) {
  a->started = !pthread_create(&a->thread, NULL, play, a);
  return a->started;
}
int32_t vsnd_alsa_gone(vsnd_alsa *a) { return atomic_load(&a->failed); }
double vsnd_alsa_latency(vsnd_alsa *a) { return atomic_load_explicit(&a->latency, memory_order_relaxed); }
void vsnd_alsa_close(vsnd_alsa *a) {
  if (a->started) {
    atomic_store(&a->stop, 1);
    pthread_join(a->thread, NULL);
  }
  pcm_drop(a->pcm);
  pcm_close(a->pcm);
  free(a);
}
