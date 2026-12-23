// Frames: a thread waits for the display, when somebody asked, and tells the loop.
#include "win.h"

#include <dwmapi.h>

// A window that nobody sees gets its frames this late (s): a program that keeps itself up to date by frames
// goes on, and costs next to nothing.
static const double LATE = 0.25;
static HANDLE ask;

static DWORD WINAPI clock_thread(void *context) {
  (void)context;
  for (;;) {
    WaitForSingleObject(ask, INFINITE);
    DWM_TIMING_INFO t = {.cbSize = sizeof t};
    LARGE_INTEGER second;
    QueryPerformanceFrequency(&second);
    double interval = 1.0 / 60;
    if (SUCCEEDED(DwmGetCompositionTimingInfo(NULL, &t)) && t.qpcRefreshPeriod) {
      interval = (double)t.qpcRefreshPeriod / (double)second.QuadPart;
    }
    // Until the next picture of the desktop is made. Without a desktop (a service) it fails at once.
    if (FAILED(DwmFlush())) {
      Sleep((DWORD)(interval * 1000));
    }
    PostMessageW(vui_hub, VUI_TICK, 0, (LPARAM)(interval * 1e9));
  }
  return 0;
}

static void push_frame(vui_window *w, double time, double interval) {
  w->asking = 0;
  vui_event e = vui_event_of(w, VUI_FRAME);
  e.x = time;
  e.y = interval;
  vui_push(e);
}

void vui_tick(double time, double interval) {
  int any = 0;
  for (vui_window *w = vui_front; w; w = w->next) {
    if (w->asking && vui_on_screen(w)) {
      push_frame(w, time + interval, interval);
      any = 1;
    }
  }
  if (any) vui_turn_now();
}

void vui_late(void) {
  double now = vui_now(), left = 0;
  int any = 0;
  for (vui_window *w = vui_front; w; w = w->next) {
    if (!w->asking) continue;
    double more = w->asked_at + LATE - now;
    if (more <= 0) {
      push_frame(w, now, LATE);
      any = 1;
    } else if (!left || more < left) {
      left = more;
    }
  }
  if (left) {
    SetTimer(vui_hub, VUI_TIMER_LATE, (UINT)(left * 1000) + 1, NULL);
  } else {
    KillTimer(vui_hub, VUI_TIMER_LATE);
  }
  if (any) vui_turn_now();
}

void vui_window_request_frame(vui_window *w) {
  if (w->asking) return; // asked already
  w->asking = 1;
  w->asked_at = vui_now();
  if (!ask) {
    ask = CreateEventW(NULL, FALSE, FALSE, NULL);
    HANDLE t = CreateThread(NULL, 0, clock_thread, NULL, 0, NULL);
    SetThreadPriority(t, THREAD_PRIORITY_TIME_CRITICAL);
    CloseHandle(t);
  }
  if (vui_on_screen(w)) SetEvent(ask);
  SetTimer(vui_hub, VUI_TIMER_LATE, (UINT)(LATE * 1000) + 1, NULL);
}
