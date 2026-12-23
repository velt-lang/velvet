// The device on Windows: not yet (epic E13, task 5: WASAPI). It is as on a machine without one: a thread
// lets the mixer's time go on unheard.
#include <stdlib.h>
#include <windows.h>
// windows.h has them as empty words from 16-bit days; sound.h has fields of these names.
#undef near
#undef far

#include "../mixer.h"

enum { TICK_MS = 100, PIECE = 512 };

struct vsnd_output {
  vsnd_mixer *mixer;
  int32_t turn;
  HANDLE stop;
};

static int64_t ticks(void) {
  LARGE_INTEGER now;
  QueryPerformanceCounter(&now);
  return now.QuadPart;
}

static DWORD WINAPI unheard(void *context) {
  vsnd_output *o = context;
  LARGE_INTEGER second;
  QueryPerformanceFrequency(&second);
  int64_t last = ticks();
  while (WaitForSingleObject(o->stop, TICK_MS) == WAIT_TIMEOUT) {
    int64_t now = ticks();
    // At most a second at once: after a sleep nobody waits for the hours in between.
    int64_t gone = now - last < second.QuadPart ? now - last : second.QuadPart;
    last = now;
    for (int64_t left = gone * VSND_RATE / second.QuadPart; left > 0; left -= PIECE) {
      float out[PIECE * 2];
      vsnd_mix_live(o->mixer, o->turn, out, left < PIECE ? left : PIECE);
    }
  }
  vsnd_mixer_drop(o->mixer);
  CloseHandle(o->stop);
  free(o);
  return 0;
}

vsnd_output *vsnd_output_open(vsnd_mixer *m, int32_t turn, int32_t silent, double opening) {
  (void)silent, (void)opening;
  vsnd_output *o = calloc(1, sizeof *o);
  if (!o) return NULL;
  o->mixer = m;
  o->turn = turn;
  o->stop = CreateEventW(NULL, FALSE, FALSE, NULL);
  HANDLE thread = o->stop ? CreateThread(NULL, 0, unheard, o, 0, NULL) : NULL;
  if (!thread) {
    if (o->stop) CloseHandle(o->stop);
    free(o);
    return NULL;
  }
  CloseHandle(thread);
  return o;
}
// The thread does the rest; it is not waited for.
void vsnd_output_close(vsnd_output *o) { SetEvent(o->stop); }
int32_t vsnd_output_heard(vsnd_output *o) {
  (void)o;
  return 0;
}
void vsnd_output_break(vsnd_output *o, int32_t refusals, int32_t deaf) { (void)o, (void)refusals, (void)deaf; }
void vsnd_yield(void) { SwitchToThread(); }
