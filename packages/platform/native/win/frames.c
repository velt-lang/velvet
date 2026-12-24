// Frames: a clock for each screen that a window of ours is on. Its thread waits for that screen's next picture, when
// somebody asked, and tells the loop. The desktop's own clock (DwmFlush) goes by the fastest screen: a window on a
// slower one would draw too early, wait for its surface, and take the other's rate for its own.
// (native/common sees to windows that nobody sees.)
#include "win.h"

#include <dwmapi.h>
#include <stdlib.h>

// From d3dkmthk.h, which not every compiler brings: the only wait for one screen that needs no graphics device.
typedef struct {
  WCHAR name[32];
  UINT adapter;
  LUID luid;
  UINT source;
} kmt_open;
typedef struct {
  UINT adapter, device, source;
} kmt_wait;
typedef struct {
  UINT adapter;
} kmt_close;
__declspec(dllimport) LONG APIENTRY D3DKMTOpenAdapterFromGdiDisplayName(kmt_open *);
__declspec(dllimport) LONG APIENTRY D3DKMTWaitForVerticalBlankEvent(const kmt_wait *);
__declspec(dllimport) LONG APIENTRY D3DKMTCloseAdapter(const kmt_close *);

// One for each name a screen ever had. They stay: a screen that is gone is asked for by nobody, and its thread sleeps.
struct vui_clock {
  WCHAR name[CCHDEVICENAME];
  HANDLE ask;
  vui_clock *next;
};
static vui_clock *clocks;
static LONG changes = 1; // of the screens, counted: a clock that saw fewer looks at its own again

void vui_screens_changed(void) { InterlockedIncrement(&changes); }

// The time from one picture of this screen to the next, as Windows is set; 0: it doesn't say.
static double interval_of(const WCHAR *name) {
  UINT32 n = 0, m = 0;
  double interval = 0;
  if (GetDisplayConfigBufferSizes(QDC_ONLY_ACTIVE_PATHS, &n, &m)) return 0;
  DISPLAYCONFIG_PATH_INFO *paths = calloc(n + 1, sizeof *paths);
  DISPLAYCONFIG_MODE_INFO *modes = calloc(m + 1, sizeof *modes);
  if (QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS, &n, paths, &m, modes, NULL)) n = 0;
  for (UINT32 i = 0; i < n && !interval; i++) {
    DISPLAYCONFIG_SOURCE_DEVICE_NAME s = {.header = {.type = DISPLAYCONFIG_DEVICE_INFO_GET_SOURCE_NAME,
                                                     .size = sizeof s,
                                                     .adapterId = paths[i].sourceInfo.adapterId,
                                                     .id = paths[i].sourceInfo.id}};
    DISPLAYCONFIG_RATIONAL rate = paths[i].targetInfo.refreshRate;
    if (DisplayConfigGetDeviceInfo(&s.header) || wcscmp(s.viewGdiDeviceName, name)) continue;
    if (rate.Numerator && rate.Denominator) interval = (double)rate.Denominator / rate.Numerator;
  }
  free(paths);
  free(modes);
  return interval;
}
// The desktop's, which is the fastest screen's.
static double interval_of_all(void) {
  DWM_TIMING_INFO t = {.cbSize = sizeof t};
  LARGE_INTEGER second;
  QueryPerformanceFrequency(&second);
  if (FAILED(DwmGetCompositionTimingInfo(NULL, &t)) || !t.qpcRefreshPeriod) return 1.0 / 60;
  return (double)t.qpcRefreshPeriod / (double)second.QuadPart;
}

static double interval_now(const WCHAR *name) {
  double interval = interval_of(name);
  return interval ? interval : interval_of_all();
}

// Windows promises to tell of another size, not of another rate alone: so often (s) it is looked up all the same.
static const double LOOK = 2;

static DWORD WINAPI clock_thread(void *context) {
  vui_clock *c = context;
  LONG seen = 0;
  double interval = 0, last = 0, looked = 0;
  kmt_open screen = {0};
  for (;;) {
    WaitForSingleObject(c->ask, INFINITE);
    LONG now = InterlockedCompareExchange(&changes, 0, 0);
    if (now != seen) {
      seen = now;
      interval = interval_now(c->name);
      looked = vui_now();
      if (screen.adapter) D3DKMTCloseAdapter(&(kmt_close){screen.adapter});
      screen = (kmt_open){0};
      wcscpy(screen.name, c->name);
      if (D3DKMTOpenAdapterFromGdiDisplayName(&screen)) screen.adapter = 0;
    }
    int waited = screen.adapter && !D3DKMTWaitForVerticalBlankEvent(&(kmt_wait){screen.adapter, 0, screen.source});
    if (!waited) DwmFlush();
    // A screen that is off, or none at all (a service), lets both through at once.
    double since = vui_now() - last;
    if (since < interval / 2) Sleep((DWORD)((interval - since) * 1000));
    last = vui_now();
    PostMessageW(vui_hub, VUI_TICK, (WPARAM)c, (LPARAM)(interval * 1e9));
    // After it, so that this picture doesn't wait for the look.
    if (last - looked > LOOK) {
      interval = interval_now(c->name);
      looked = last;
    }
  }
  return 0;
}

// The clock of the screen that most of the window is on. Asked for each frame, so a window that moved has its new one.
static vui_clock *clock_of(vui_window *w) {
  MONITORINFOEXW on = {.cbSize = sizeof on};
  GetMonitorInfoW(MonitorFromWindow(vui_win_of(w)->hwnd, MONITOR_DEFAULTTONEAREST), (MONITORINFO *)&on);
  for (vui_clock *c = clocks; c; c = c->next) if (!wcscmp(c->name, on.szDevice)) return c;
  vui_clock *c = calloc(1, sizeof *c);
  wcscpy(c->name, on.szDevice);
  c->ask = CreateEventW(NULL, FALSE, FALSE, NULL);
  c->next = clocks;
  clocks = c;
  HANDLE t = CreateThread(NULL, 0, clock_thread, c, 0, NULL);
  SetThreadPriority(t, THREAD_PRIORITY_TIME_CRITICAL);
  CloseHandle(t);
  return c;
}

void vui_frame_ask(vui_window *w) {
  win_window *o = vui_win_of(w);
  o->asking = 1;
  o->clock = clock_of(w);
  if (vui_seen(w)) SetEvent(o->clock->ask);
}

// Those that asked while nobody could see them.
void vui_frames_again(void) {
  for (vui_window *w = vui_windows; w; w = w->next) if (vui_win_of(w) && vui_win_of(w)->asking) vui_frame_ask(w);
}

void vui_tick(vui_clock *c, double time, double interval) {
  for (vui_window *w = vui_windows; w; w = w->next) {
    win_window *o = vui_win_of(w);
    if (!o || !o->asking || o->clock != c || !vui_seen(w)) continue;
    o->asking = 0;
    o->due = 1;
  }
  // The program draws in it, asks for the next one, and may close any of them.
  for (vui_window *w = vui_windows; w;) {
    win_window *o = vui_win_of(w);
    int due = o && o->due;
    if (due) o->due = 0;
    if (due) vui_told_frame(w, time + interval, interval);
    w = due ? vui_windows : w->next;
  }
}
