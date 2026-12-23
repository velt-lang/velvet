// The device on Windows: WASAPI, shared with the other programs. Windows' mixer turns our 48000 frames of 2 floats
// into what the device wants. A device that is pulled out, or set to another format, fails its next call; that the user
// chose another is asked twice a second.
#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <initguid.h>
#include <windows.h>
#include <audioclient.h>
#include <avrt.h>
#include <mmdeviceapi.h>

#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>

#include "../device.h"

enum { RATE = 48000, ASK_MS = 500 };
// How much it takes ahead (100 ns): two of the mixer's usual rounds. Less than it can do gives the least.
static const REFERENCE_TIME AHEAD = 200000;

struct vsnd_device {
  vsnd_output *output;
  IMMDeviceEnumerator *all;
  IAudioClient *client;
  IAudioRenderClient *render;
  IAudioClock *clock;
  wchar_t *id; // Windows' name for the device
  UINT32 room; // frames
  HANDLE wants, stop, thread;
  atomic_int failed;
  _Atomic float latency;
  int64_t asked;
};

static IMMDevice *chosen(IMMDeviceEnumerator *all, wchar_t **id) {
  IMMDevice *d = NULL;
  *id = NULL;
  if (FAILED(IMMDeviceEnumerator_GetDefaultAudioEndpoint(all, eRender, eConsole, &d))) return NULL;
  if (SUCCEEDED(IMMDevice_GetId(d, id))) return d;
  IMMDevice_Release(d);
  return NULL;
}

// Gives the device up to `room` frames. 0: it failed.
static int fill(vsnd_device *d, UINT64 *given) {
  UINT32 waiting = 0;
  BYTE *to;
  if (FAILED(IAudioClient_GetCurrentPadding(d->client, &waiting))) return 0;
  UINT32 n = d->room - waiting;
  if (!n) return 1;
  if (FAILED(IAudioRenderClient_GetBuffer(d->render, n, &to))) return 0;
  vsnd_output_take(d->output, (float *)(void *)to, n);
  if (FAILED(IAudioRenderClient_ReleaseBuffer(d->render, n, 0))) return 0;
  // The first of these is heard once all that was given before is.
  UINT64 at, second;
  if (SUCCEEDED(IAudioClock_GetFrequency(d->clock, &second)) && SUCCEEDED(IAudioClock_GetPosition(d->clock, &at, NULL)) &&
      second) {
    double ahead = (double)*given / RATE - (double)at / (double)second;
    atomic_store_explicit(&d->latency, ahead > 0 ? (float)ahead : 0, memory_order_relaxed);
  }
  *given += n;
  return 1;
}
static DWORD WINAPI play(void *context) {
  vsnd_device *d = context;
  DWORD task = 0;
  HANDLE priority = AvSetMmThreadCharacteristicsW(L"Pro Audio", &task);
  HANDLE either[2] = {d->stop, d->wants};
  UINT64 given = 0;
  int well = fill(d, &given) && SUCCEEDED(IAudioClient_Start(d->client));
  // No sound asked for in so long: output.c sees that itself, and opens it anew.
  while (well) {
    DWORD what = WaitForMultipleObjects(2, either, FALSE, INFINITE);
    if (what != WAIT_OBJECT_0 + 1) break;
    well = fill(d, &given);
  }
  IAudioClient_Stop(d->client);
  if (!well) {
    atomic_store(&d->failed, 1);
    vsnd_output_look(d->output);
  }
  if (priority) AvRevertMmThreadCharacteristics(priority);
  return 0;
}

static int opened(vsnd_device *d) {
  if (FAILED(CoCreateInstance(&CLSID_MMDeviceEnumerator, NULL, CLSCTX_ALL, &IID_IMMDeviceEnumerator, (void **)&d->all)))
    return 0;
  IMMDevice *device = chosen(d->all, &d->id);
  if (!device) return 0;
  HRESULT got = IMMDevice_Activate(device, &IID_IAudioClient, CLSCTX_ALL, NULL, (void **)&d->client);
  IMMDevice_Release(device);
  if (FAILED(got)) return 0;
  WAVEFORMATEX ours = {.wFormatTag = WAVE_FORMAT_IEEE_FLOAT, .nChannels = 2, .nSamplesPerSec = RATE,
                       .nAvgBytesPerSec = RATE * 8, .nBlockAlign = 8, .wBitsPerSample = 32};
  DWORD how = AUDCLNT_STREAMFLAGS_EVENTCALLBACK | AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM |
              AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY;
  d->wants = CreateEventW(NULL, FALSE, FALSE, NULL);
  d->stop = CreateEventW(NULL, TRUE, FALSE, NULL);
  return d->wants && d->stop &&
         SUCCEEDED(IAudioClient_Initialize(d->client, AUDCLNT_SHAREMODE_SHARED, how, AHEAD, 0, &ours, NULL)) &&
         SUCCEEDED(IAudioClient_SetEventHandle(d->client, d->wants)) &&
         SUCCEEDED(IAudioClient_GetBufferSize(d->client, &d->room)) &&
         SUCCEEDED(IAudioClient_GetService(d->client, &IID_IAudioRenderClient, (void **)&d->render)) &&
         SUCCEEDED(IAudioClient_GetService(d->client, &IID_IAudioClock, (void **)&d->clock));
}
vsnd_device *vsnd_device_open(vsnd_output *o) {
  // Once for each open device, and given back on the same thread: the output's own.
  if (FAILED(CoInitializeEx(NULL, COINIT_MULTITHREADED))) return NULL;
  vsnd_device *d = calloc(1, sizeof *d);
  if (!d) {
    CoUninitialize();
    return NULL;
  }
  d->output = o;
  d->asked = vsnd_now();
  if (opened(d)) return d;
  vsnd_device_close(d);
  return NULL;
}
int32_t vsnd_device_start(vsnd_device *d) {
  d->thread = CreateThread(NULL, 0, play, d, 0, NULL);
  return d->thread != NULL;
}
int32_t vsnd_device_gone(vsnd_device *d) {
  if (atomic_load(&d->failed)) return 1;
  if (vsnd_now() - d->asked < ASK_MS * (int64_t)1000000) return 0;
  d->asked = vsnd_now();
  wchar_t *id;
  IMMDevice *now = chosen(d->all, &id);
  int other = now && wcscmp(id, d->id);
  if (now) IMMDevice_Release(now);
  CoTaskMemFree(id);
  return other;
}
double vsnd_device_latency(vsnd_device *d) { return atomic_load_explicit(&d->latency, memory_order_relaxed); }
void vsnd_device_close(vsnd_device *d) {
  if (d->thread) {
    SetEvent(d->stop);
    WaitForSingleObject(d->thread, INFINITE);
    CloseHandle(d->thread);
  }
  if (d->clock) IAudioClock_Release(d->clock);
  if (d->render) IAudioRenderClient_Release(d->render);
  if (d->client) IAudioClient_Release(d->client);
  if (d->all) IMMDeviceEnumerator_Release(d->all);
  if (d->wants) CloseHandle(d->wants);
  if (d->stop) CloseHandle(d->stop);
  CoTaskMemFree(d->id);
  free(d);
  CoUninitialize();
}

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
