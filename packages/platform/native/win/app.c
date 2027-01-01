// The loop: the thread's messages, and a hidden window whose messages are the wakes. A wake is a message and not a
// flag, so that the loops Windows runs by itself (a dragged edge, an open menu) hand it over too.
#include "win.h"

#include <math.h>

HWND vui_hub;
int vui_ours;
static int stopped;
static int loops; // of Windows' own, which know nothing of `vui_due`: a timer looks for them
// A wake is on its way: one is enough, and a queue of Windows' holds 10,000.
static int waking;

double vui_now(void) {
  LARGE_INTEGER now, second;
  QueryPerformanceCounter(&now);
  QueryPerformanceFrequency(&second);
  return (double)now.QuadPart / (double)second.QuadPart;
}

static LRESULT CALLBACK hub(HWND hwnd, UINT m, WPARAM wp, LPARAM lp) {
  switch (m) {
    case VUI_WAKE:
      __atomic_store_n(&waking, 0, __ATOMIC_SEQ_CST); // before the turn: what is asked for from now on may miss it
      vui_turn_now();
      return 0;
    case VUI_TICK:
      vui_tick((vui_clock *)wp, vui_now(), (double)lp / 1e9);
      return 0;
    case VUI_PADS_NEW:
      vui_pads_look();
      return 0;
    case VUI_CLIP:
      vui_clip_told((char *)lp, (DWORD)wp);
      return 0;
    case VUI_CHOICE:
      vui_choose_ended((vui_choice *)lp);
      return 0;
    case VUI_WISHES:
      vui_told_wishes();
      return 0;
    case WM_WTSSESSION_CHANGE:
    case WM_POWERBROADCAST:
      vui_unseen_message(m, wp, lp);
      return TRUE;
    case WM_TIMER:
      vui_run_due();
      return 0;
  }
  return DefWindowProcW(hwnd, m, wp, lp);
}

// Sizes and places are ours to scale. Windows before 10 (1703) don't know this, and scale for us.
static void aware(void) {
  typedef BOOL(WINAPI * set)(DPI_AWARENESS_CONTEXT);
  set f = (set)(void *)GetProcAddress(GetModuleHandleW(L"user32"), "SetProcessDpiAwarenessContext");
  if (f) f(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
}

int32_t vui_os_begin(void) {
  if (vui_hub) return 1;
  aware();
  HINSTANCE us = GetModuleHandleW(NULL);
  WNDCLASSEXW c = {.cbSize = sizeof c, .lpfnWndProc = hub, .hInstance = us, .lpszClassName = L"velvet loop"};
  RegisterClassExW(&c); // again: it is there already
  // Any thread may ask for it just now (`vui_wake`).
  HWND made = CreateWindowExW(0, c.lpszClassName, L"", 0, 0, 0, 0, 0, HWND_MESSAGE, NULL, us, NULL);
  __atomic_store_n(&vui_hub, made, __ATOMIC_SEQ_CST);
  if (made) vui_unseen_start();
  return made != NULL;
}
const vui_system *vui_os_system(void) { return &vui_win; }

void vui_windows_loop(int on) {
  loops += on ? 1 : loops > 0 ? -1 : 0;
  if (loops) SetTimer(vui_hub, 1, USER_TIMER_MINIMUM, NULL);
  else KillTimer(vui_hub, 1);
}

// Until there is a message, or `vui_due`. Windows' own waits end on ticks of 15.6 ms; this timer is of 10 (1803).
static void wait(void) {
  static HANDLE timer;
  if (!timer) timer = CreateWaitableTimerExW(NULL, NULL, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
  double due = vui_due();
  LARGE_INTEGER at = {.QuadPart = -(LONGLONG)ceil(fmin(due, 1000) * 1e7)}; // in steps of 100 ns from now
  int set = due > 0 && timer && SetWaitableTimer(timer, &at, 0, NULL, NULL, FALSE);
  DWORD most = due < 0 || set ? INFINITE : (DWORD)ceil(fmin(due, 1000) * 1000);
  MsgWaitForMultipleObjectsEx(set ? 1 : 0, &timer, most, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
}

void vui_run(vui_turn turn, void *context) {
  vui_turn_begin(turn, context);
  stopped = 0;
  vui_turn_now();
  while (!stopped) {
    if (loops) {
      // We are here, so none of Windows' runs: a window went in the middle of one.
      loops = 1;
      vui_windows_loop(0);
    }
    vui_run_due();
    if (stopped) break;
    // The user's input first: Windows gives messages that were posted before it, and a program that wakes the loop
    // at every turn would never hear a key.
    MSG m;
    if (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE | PM_QS_INPUT) || PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) {
      if (m.message == WM_QUIT) break;
      TranslateMessage(&m);
      DispatchMessageW(&m);
    } else {
      wait();
    }
  }
  vui_turn_begin(NULL, NULL);
}
void vui_stop(void) { stopped = 1; }
int32_t vui_leads_back(void) { return 0; }

void vui_wake(void *context) {
  (void)context;
  // Without a window the message would go to the calling thread, which says yes: `waking` stayed 1, and no wake came any more.
  HWND to = __atomic_load_n(&vui_hub, __ATOMIC_SEQ_CST);
  if (!to) return;
  if (__atomic_exchange_n(&waking, 1, __ATOMIC_SEQ_CST)) return;
  if (!PostMessageW(to, VUI_WAKE, 0, 0)) __atomic_store_n(&waking, 0, __ATOMIC_SEQ_CST);
}
void *vui_wake_fn(void) { return (void *)vui_wake; }
