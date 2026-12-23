// The device on Windows, not yet (epic E13, task 5: WASAPI): there is none, so the mixer's time goes on unheard.
// The threads and the clock are done.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <stdlib.h>

#include "../device.h"

vsnd_device *vsnd_device_open(vsnd_output *o) {
  (void)o;
  return NULL;
}
int32_t vsnd_device_start(vsnd_device *d) {
  (void)d;
  return 0;
}
int32_t vsnd_device_gone(vsnd_device *d) {
  (void)d;
  return 0;
}
double vsnd_device_latency(vsnd_device *d) {
  (void)d;
  return 0;
}
void vsnd_device_close(vsnd_device *d) { (void)d; }

typedef struct {
  void (*run)(void *);
  void *context;
} job;
static DWORD WINAPI begin(void *context) {
  job j = *(job *)context;
  free(context);
  j.run(j.context);
  return 0;
}
int32_t vsnd_thread(void (*run)(void *), void *context) {
  job *j = malloc(sizeof *j);
  if (!j) {
    return 0;
  }
  *j = (job){run, context};
  HANDLE t = CreateThread(NULL, 0, begin, j, 0, NULL);
  if (!t) {
    free(j);
    return 0;
  }
  CloseHandle(t);
  return 1;
}

// The performance counter goes on while the machine sleeps; this one doesn't. No import library names it.
int64_t vsnd_now(void) {
  typedef void(WINAPI * clock)(PULONGLONG);
  static clock volatile precise;
  clock now = precise;
  if (!now) {
    now = (clock)(void *)GetProcAddress(GetModuleHandleW(L"kernelbase.dll"), "QueryUnbiasedInterruptTimePrecise");
    precise = now;
  }
  ULONGLONG t = 0; // in 100 ns
  if (now) {
    now(&t);
  } else {
    QueryUnbiasedInterruptTime(&t);
  }
  return (int64_t)t * 100;
}

// An event that whom it wakes sets back.
struct vsnd_bell {
  HANDLE event;
};
vsnd_bell *vsnd_bell_new(void) {
  vsnd_bell *b = calloc(1, sizeof *b);
  if (b && !(b->event = CreateEventW(NULL, FALSE, FALSE, NULL))) {
    free(b);
    return NULL;
  }
  return b;
}
void vsnd_bell_ring(vsnd_bell *b) { SetEvent(b->event); }
void vsnd_bell_wait(vsnd_bell *b, int32_t ms) { WaitForSingleObject(b->event, ms > 0 ? (DWORD)ms : 0); }
void vsnd_bell_free(vsnd_bell *b) {
  if (b) {
    CloseHandle(b->event);
    free(b);
  }
}

void vsnd_yield(void) { SwitchToThread(); }
