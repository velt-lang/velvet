// Frames: a thread waits for the display, when somebody asked, and tells the loop. (native/common sees to windows
// that nobody sees.)
#include "win.h"

#include <dwmapi.h>

static HANDLE ask;

static DWORD WINAPI clock_thread(void *context) {
  (void)context;
  for (;;) {
    WaitForSingleObject(ask, INFINITE);
    DWM_TIMING_INFO t = {.cbSize = sizeof t};
    LARGE_INTEGER second;
    QueryPerformanceFrequency(&second);
    double interval = 1.0 / 60;
    if (SUCCEEDED(DwmGetCompositionTimingInfo(NULL, &t)) && t.qpcRefreshPeriod)
      interval = (double)t.qpcRefreshPeriod / (double)second.QuadPart;
    // Until the next picture of the desktop is made. Without a desktop (a service) it fails at once.
    if (FAILED(DwmFlush())) Sleep((DWORD)(interval * 1000));
    PostMessageW(vui_hub, VUI_TICK, 0, (LPARAM)(interval * 1e9));
  }
  return 0;
}

void vui_frame_ask(vui_window *w) {
  if (!ask) {
    ask = CreateEventW(NULL, FALSE, FALSE, NULL);
    HANDLE t = CreateThread(NULL, 0, clock_thread, NULL, 0, NULL);
    SetThreadPriority(t, THREAD_PRIORITY_TIME_CRITICAL);
    CloseHandle(t);
  }
  vui_win_of(w)->asking = 1;
  if (vui_window_visible(w)) SetEvent(ask);
}

void vui_tick(double time, double interval) {
  for (vui_window *w = vui_windows; w; w = w->next) {
    win_window *o = vui_win_of(w);
    if (!o || !o->asking || !vui_window_visible(w)) continue;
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
