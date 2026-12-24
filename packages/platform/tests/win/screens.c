// platform (internal): windows of native/win on two screens that this program plays, one of 60 pictures a second and one
// of 165. They are shown, but on a desktop of this program's own, which is never the one on the screen. win.test.velt
// builds and runs it.
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "../../native/win/win.h"
#include <dwmapi.h>
#include <wtsapi32.h>

static int wrong;
#define HOLDS(what) ((what) ? (void)0 : (void)(wrong = 1, printf("line %d: not %s\n", __LINE__, #what)))

// The screens, side by side. Each shows a picture when the test says so.
enum { SLOW, FAST, RIGHT = 1000 };
static const wchar_t *const NAMES[] = {L"\\\\.\\PLAYED1", L"\\\\.\\PLAYED2"};
static DISPLAYCONFIG_RATIONAL rates[] = {{60, 1}, {165, 1}};
static HANDLE pictures[2];
static volatile LONG named = 1, off, flushed;

static HMONITOR WINAPI play_on(HWND hwnd, DWORD otherwise) {
  (void)otherwise;
  RECT r;
  GetWindowRect(hwnd, &r);
  return (HMONITOR)(INT_PTR)(r.left < RIGHT ? 1 : 2);
}
static BOOL WINAPI play_monitor(HMONITOR which, MONITORINFO *into) {
  static BOOL(WINAPI * real)(HMONITOR, MONITORINFO *);
  if (!real) real = (void *)GetProcAddress(GetModuleHandleW(L"user32"), "GetMonitorInfoW");
  INT_PTR n = (INT_PTR)which;
  if (n != 1 && n != 2) return real(which, into);
  if (into->cbSize == sizeof(MONITORINFOEXW)) wcscpy(((MONITORINFOEXW *)into)->szDevice, NAMES[n - 1]);
  return TRUE;
}
static LONG WINAPI play_sizes(UINT32 flags, UINT32 *paths, UINT32 *modes) {
  (void)flags;
  *paths = *modes = 2;
  return ERROR_SUCCESS;
}
static LONG WINAPI play_config(UINT32 flags, UINT32 *n, DISPLAYCONFIG_PATH_INFO *paths, UINT32 *m,
                               DISPLAYCONFIG_MODE_INFO *modes, DISPLAYCONFIG_TOPOLOGY_ID *id) {
  (void)flags, (void)modes, (void)id;
  *n = named ? 2 : 0;
  *m = 0;
  // The fast one first, as Windows may.
  for (UINT32 i = 0; i < *n; i++) {
    paths[i].sourceInfo.id = 1 - i;
    paths[i].targetInfo.refreshRate = rates[1 - i];
  }
  return ERROR_SUCCESS;
}
static LONG WINAPI play_name(DISPLAYCONFIG_DEVICE_INFO_HEADER *h) {
  wcscpy(((DISPLAYCONFIG_SOURCE_DEVICE_NAME *)h)->viewGdiDeviceName, NAMES[h->id]);
  return ERROR_SUCCESS;
}
HMONITOR(WINAPI *__imp_MonitorFromWindow)(HWND, DWORD) = play_on;
BOOL(WINAPI *__imp_GetMonitorInfoW)(HMONITOR, MONITORINFO *) = play_monitor;
LONG(WINAPI *__imp_GetDisplayConfigBufferSizes)(UINT32, UINT32 *, UINT32 *) = play_sizes;
LONG(WINAPI *__imp_QueryDisplayConfig)(UINT32, UINT32 *, DISPLAYCONFIG_PATH_INFO *, UINT32 *, DISPLAYCONFIG_MODE_INFO *,
                                       DISPLAYCONFIG_TOPOLOGY_ID *) = play_config;
LONG(WINAPI *__imp_DisplayConfigGetDeviceInfo)(DISPLAYCONFIG_DEVICE_INFO_HEADER *) = play_name;

// As frames.c has them.
typedef struct {
  WCHAR name[32];
  UINT adapter;
  LUID luid;
  UINT source;
} kmt_open;
typedef struct {
  UINT adapter, device, source;
} kmt_wait;
static LONG WINAPI play_open(kmt_open *o) {
  o->adapter = 7;
  o->source = wcscmp(o->name, NAMES[FAST]) ? SLOW : FAST;
  return 0;
}
static LONG WINAPI play_wait(const kmt_wait *w) {
  if (off) return -1;
  WaitForSingleObject(pictures[w->source], INFINITE);
  return 0;
}
static LONG WINAPI play_close(const UINT *adapter) { return *adapter == 7 ? 0 : -1; }
LONG(WINAPI *__imp_D3DKMTOpenAdapterFromGdiDisplayName)(kmt_open *) = play_open;
LONG(WINAPI *__imp_D3DKMTWaitForVerticalBlankEvent)(const kmt_wait *) = play_wait;
LONG(WINAPI *__imp_D3DKMTCloseAdapter)(const UINT *) = play_close;

// The desktop's own clock: the fast screen's, and it lets through at once.
static HRESULT WINAPI play_flush(void) {
  InterlockedIncrement(&flushed);
  return E_FAIL;
}
static HRESULT WINAPI play_timing(HWND hwnd, DWM_TIMING_INFO *t) {
  (void)hwnd;
  LARGE_INTEGER second;
  QueryPerformanceFrequency(&second);
  t->qpcRefreshPeriod = (UINT64)second.QuadPart / 100;
  return S_OK;
}
HRESULT(WINAPI *__imp_DwmFlush)(void) = play_flush;
HRESULT(WINAPI *__imp_DwmGetCompositionTimingInfo)(HWND, DWM_TIMING_INFO *) = play_timing;

// Somebody is always looking, though the computer that runs this may be locked and its screens off.
BOOL WINAPI WTSQuerySessionInformationW(HANDLE server, DWORD session, WTS_INFO_CLASS what, LPWSTR *into, DWORD *size) {
  (void)server, (void)session, (void)what, (void)into, (void)size;
  return FALSE;
}
void WINAPI WTSFreeMemory(void *info) { (void)info; }
BOOL WINAPI WTSRegisterSessionNotification(HWND hwnd, DWORD flags) { return (void)hwnd, (void)flags, FALSE; }
static HPOWERNOTIFY WINAPI play_power(HANDLE hwnd, LPCGUID what, DWORD flags) {
  return (void)hwnd, (void)what, (void)flags, NULL;
}
static HRESULT WINAPI play_attribute(HWND hwnd, DWORD what, void *into, DWORD size) {
  return (void)hwnd, (void)what, (void)into, (void)size, E_FAIL;
}
HPOWERNOTIFY(WINAPI *__imp_RegisterPowerSettingNotification)(HANDLE, LPCGUID, DWORD) = play_power;
HRESULT(WINAPI *__imp_DwmGetWindowAttribute)(HWND, DWORD, void *, DWORD) = play_attribute;

static vui_window *a, *b;
static double got[2]; // the interval that each window's frame told, since the last look
static void look(void) {
  for (vui_event e; (e = vui_next_event()).kind;) if (e.kind == VUI_FRAME) got[e.window == b] = e.y;
}
// Until that window has its frame. The loop's own timers don't run here, so none comes by being late.
static double frame(vui_window *w) {
  double until = vui_now() + 10;
  got[0] = got[1] = 0;
  while (look(), !got[w == b]) {
    MSG m;
    if (vui_now() > until) return printf("no frame\n"), wrong = 1, 0;
    if (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) DispatchMessageW(&m);
    else MsgWaitForMultipleObjectsEx(0, NULL, 100, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
  }
  return got[w == b];
}
static int equal(double x, double y) { return fabs(x - y) < 1e-8; }
static void to(vui_window *w, int x) {
  SetWindowPos(vui_win_of(w)->hwnd, NULL, x, 50, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
}

int main(void) {
  HDESK own = CreateDesktopW(L"velvet screens", NULL, NULL, 0, GENERIC_ALL, NULL);
  if (!own || !SetThreadDesktop(own)) return printf("no desktop: %lu\n", GetLastError()), 1;
  for (int i = 0; i < 2; i++) pictures[i] = CreateEventW(NULL, FALSE, FALSE, NULL);
  HOLDS(vui_begin() == 0);
  a = vui_window_open("slow", 40, 50, 300, 200, 0, 0);
  b = vui_window_open("fast", 40, 50, 300, 200, 0, 0);
  to(b, RIGHT + 40);
  vui_window_set_visible(a, 1);
  vui_window_set_visible(b, 1);

  // Each by its own screen's pictures, at its own screen's rate.
  vui_window_request_frame(a);
  vui_window_request_frame(b);
  for (int i = 0; i < 3; i++) {
    SetEvent(pictures[FAST]);
    HOLDS(equal(frame(b), 1.0 / 165));
    HOLDS(!got[0]);
    vui_window_request_frame(b);
  }
  SetEvent(pictures[SLOW]);
  HOLDS(equal(frame(a), 1.0 / 60));
  HOLDS(!got[1]);

  // Moved to the other screen, and back to one that shows more pictures than before.
  to(a, RIGHT + 90);
  vui_window_request_frame(a);
  SetEvent(pictures[FAST]);
  HOLDS(equal(frame(a), 1.0 / 165));
  rates[SLOW] = (DISPLAYCONFIG_RATIONAL){120000, 1001};
  SendMessageW(vui_win_of(a)->hwnd, WM_DISPLAYCHANGE, 32, MAKELPARAM(1920, 1080));
  to(a, 40);
  vui_window_request_frame(a);
  SetEvent(pictures[SLOW]);
  HOLDS(equal(frame(a), 1001.0 / 120000));

  // Only its rate is another, and Windows says nothing: it is seen soon all the same.
  rates[SLOW] = (DISPLAYCONFIG_RATIONAL){75, 1};
  double told = 0;
  for (double until = vui_now() + 10; !equal(told, 1.0 / 75) && vui_now() < until;) {
    vui_window_request_frame(a);
    SetEvent(pictures[SLOW]);
    told = frame(a);
  }
  HOLDS(equal(told, 1.0 / 75));

  // A screen that can't be waited for, of a rate that nobody tells: by the desktop's, and never faster than that.
  off = 1;
  named = 0;
  SendMessageW(vui_win_of(a)->hwnd, WM_DISPLAYCHANGE, 32, MAKELPARAM(1920, 1080));
  double from = vui_now();
  for (int i = 0; i < 6; i++) {
    vui_window_request_frame(a);
    HOLDS(equal(frame(a), 1.0 / 100));
  }
  HOLDS(flushed >= 6);
  HOLDS(vui_now() - from > 5 * 0.005);
  vui_window_close(a);
  vui_window_close(b);
  vui_end();
  return wrong;
}
