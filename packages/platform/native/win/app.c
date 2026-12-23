// The application and its loop: the thread's message loop, and a hidden window whose messages are the wakes.
// A wake is a message and not a flag, so that the loops Windows runs by itself (a dragged edge, an open
// menu) hand it over too.
#include "win.h"

#include <stddef.h>

HWND vui_hub;
static int running, in_turn, stopping;
// A turn was asked for during a turn.
static int missed;
static vui_turn turn_fn;
static void *turn_context;
// A wake is on its way: one is enough, and a queue of Windows' holds 10,000.
static _Atomic int waking;

void vui_turn_now(void) {
  if (in_turn) {
    missed = 1;
    return;
  }
  if (!turn_fn) {
    return;
  }
  in_turn = 1;
  turn_fn(turn_context);
  in_turn = 0;
  if (missed) {
    missed = 0;
    vui_wake(NULL);
  }
}

static LRESULT CALLBACK hub(HWND hwnd, UINT m, WPARAM wp, LPARAM lp) {
  switch (m) {
    case VUI_WAKE:
      waking = 0; // before the turn: what is asked for from now on may come too late for it
      vui_turn_now();
      return 0;
    case VUI_TICK:
      vui_tick(vui_now(), (double)lp / 1e9);
      return 0;
    case VUI_STEPS:
      vui_test_step();
      return 0;
    case WM_TIMER:
      if (wp == VUI_TIMER_LATE) vui_late();
      if (wp == VUI_TIMER_STEP) vui_test_step();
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

int32_t vui_begin(void) {
  if (running) {
    return 1;
  }
  running = 1;
  vui_test_ghosts(0);
  vui_no_menu();
  if (!vui_hub) {
    aware();
    HINSTANCE us = GetModuleHandleW(NULL);
    WNDCLASSEXW c = {.cbSize = sizeof c, .lpfnWndProc = hub, .hInstance = us, .lpszClassName = L"velvet loop"};
    RegisterClassExW(&c);
    vui_hub = CreateWindowExW(0, c.lpszClassName, L"", 0, 0, 0, 0, 0, HWND_MESSAGE, NULL, us, NULL);
  }
  // What an earlier app left unread is not this one's.
  while (vui_next_event().kind != VUI_NONE) {
  }
  vui_dropped();
  return 0;
}

void vui_end(void) {
  vui_pads_stop();
  running = 0;
}

void vui_run(vui_turn turn, void *context) {
  turn_fn = turn;
  turn_context = context;
  stopping = 0;
  vui_wake(NULL);
  MSG m;
  while (!stopping) {
    // The user's input first: Windows gives messages that were posted before it, and a program that wakes
    // the loop at every turn would never hear a key.
    if (!PeekMessageW(&m, NULL, 0, 0, PM_REMOVE | PM_QS_INPUT) && GetMessageW(&m, NULL, 0, 0) <= 0) {
      break;
    }
    TranslateMessage(&m);
    DispatchMessageW(&m);
  }
  turn_fn = NULL;
  turn_context = NULL;
}

void vui_stop(void) {
  stopping = 1;
  PostMessageW(vui_hub, WM_NULL, 0, 0);
}

void vui_wake(void *context) {
  (void)context;
  if (!__atomic_exchange_n((int *)&waking, 1, __ATOMIC_SEQ_CST) && !PostMessageW(vui_hub, VUI_WAKE, 0, 0)) {
    waking = 0;
  }
}

void *vui_wake_fn(void) { return (void *)vui_wake; }
