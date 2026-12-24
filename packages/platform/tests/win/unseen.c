// platform (internal): a window of native/win that is shown while nobody can see it: the computer is locked, its screens
// are off, or another desktop is in front. Windows' part is played; the messages go to our own window. It is shown on a
// desktop of this program's own, which is never the one on the screen. win.test.velt builds and runs it.
#include <stdio.h>
#include <stdlib.h>

#include "../../native/win/win.h"
#include <dwmapi.h>
#include <wtsapi32.h>

static int wrong;
#define HOLDS(what) ((what) ? (void)0 : (void)(wrong = 1, printf("line %d: not %s\n", __LINE__, #what)))

// It is locked when the program starts, and the window can be put on another desktop.
static DWORD elsewhere;
static WINEVENTPROC tells;
static int hooks;
static HRESULT WINAPI play_attribute(HWND hwnd, DWORD what, void *into, DWORD size) {
  (void)hwnd;
  if (what != DWMWA_CLOAKED || size != sizeof elsewhere) return E_FAIL;
  *(DWORD *)into = elsewhere;
  return S_OK;
}
// (wtsapi32.h names these three without __imp_.)
BOOL WINAPI WTSQuerySessionInformationW(HANDLE server, DWORD session, WTS_INFO_CLASS what, LPWSTR *into, DWORD *size) {
  (void)server, (void)session;
  if (what != WTSSessionInfoEx) return FALSE;
  WTSINFOEXW *info = calloc(1, *size = sizeof *info);
  info->Level = 1;
  info->Data.WTSInfoExLevel1.SessionFlags = WTS_SESSIONSTATE_LOCK;
  *into = (LPWSTR)info;
  return TRUE;
}
void WINAPI WTSFreeMemory(void *info) { free(info); }
static HWINEVENTHOOK WINAPI play_hook(DWORD from, DWORD to, HMODULE m, WINEVENTPROC f, DWORD pid, DWORD thread, DWORD flags) {
  (void)m, (void)thread;
  if (from <= 0x8018 && to >= 0x8018 && pid == GetCurrentProcessId() && flags == WINEVENT_OUTOFCONTEXT) tells = f, hooks++;
  return NULL;
}
static HWND session, power;
static int refused; // the service that tells of the lock isn't there yet, as early after a start
BOOL WINAPI WTSRegisterSessionNotification(HWND hwnd, DWORD flags) {
  session = hwnd;
  return !refused && flags == NOTIFY_FOR_THIS_SESSION;
}
static HPOWERNOTIFY WINAPI play_power(HANDLE hwnd, LPCGUID what, DWORD flags) {
  (void)what, (void)flags;
  power = hwnd;
  return NULL;
}
HRESULT(WINAPI *__imp_DwmGetWindowAttribute)(HWND, DWORD, void *, DWORD) = play_attribute;
HWINEVENTHOOK(WINAPI *__imp_SetWinEventHook)(DWORD, DWORD, HMODULE, WINEVENTPROC, DWORD, DWORD, DWORD) = play_hook;
HPOWERNOTIFY(WINAPI *__imp_RegisterPowerSettingNotification)(HANDLE, LPCGUID, DWORD) = play_power;

static void screens(DWORD state) {
  static const GUID ALL = {0x2b84c20e, 0xad23, 0x4ddf, {0x93, 0xdb, 0x05, 0xff, 0xbd, 0x7e, 0xfc, 0xa5}};
  char room[sizeof(POWERBROADCAST_SETTING) + sizeof state] = {0};
  POWERBROADCAST_SETTING *s = (POWERBROADCAST_SETTING *)room;
  s->PowerSetting = ALL;
  s->DataLength = sizeof state;
  *(DWORD *)s->Data = state;
  SendMessageW(vui_hub, WM_POWERBROADCAST, PBT_POWERSETTINGCHANGE, (LPARAM)s);
}
static void lock(int on) { SendMessageW(vui_hub, WM_WTSSESSION_CHANGE, on ? WTS_SESSION_LOCK : WTS_SESSION_UNLOCK, 0); }

static vui_window *w;
static int told(void) {
  int n = 0;
  for (vui_event e; (e = vui_next_event()).kind;) n += e.kind == VUI_FRAME;
  return n;
}
// It asks, and its screen shows a picture: whether it is told. (The loop's own timers don't run here, so none comes by being late.)
static int asks(void) {
  vui_window_request_frame(w);
  vui_tick(vui_win_of(w)->clock, vui_now(), 0.01);
  if (!told()) return 0;
  // Its clock was asked too: what that says is let go by, or it would do for the next one.
  MSG m;
  for (double until = vui_now() + 10; vui_now() < until;) {
    if (PeekMessageW(&m, vui_hub, VUI_TICK, VUI_TICK, PM_REMOVE)) return 1;
    MsgWaitForMultipleObjectsEx(0, NULL, 100, QS_ALLINPUT, 0);
  }
  return 0;
}
// The one that is still asked for comes by itself.
static int comes(void) {
  for (double until = vui_now() + 10; vui_now() < until;) {
    MSG m;
    if (told()) return 1;
    if (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) DispatchMessageW(&m);
    else MsgWaitForMultipleObjectsEx(0, NULL, 100, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
  }
  return 0;
}

int main(int argc, char **argv) {
  refused = argc > 1;
  HDESK own = CreateDesktopW(refused ? L"velvet unseen 2" : L"velvet unseen", NULL, NULL, 0, GENERIC_ALL, NULL);
  if (!own || !SetThreadDesktop(own)) return printf("no desktop: %lu\n", GetLastError()), 1;
  HOLDS(vui_begin() == 0);
  HOLDS(session == vui_hub && power == vui_hub && tells);
  w = vui_window_open("unseen", 40, 50, 300, 200, 0, 0);
  vui_window_set_visible(w, 1);

  if (refused) {
    // Nobody will tell of the unlocking: then it isn't taken for locked.
    HOLDS(asks());
    return wrong;
  }
  HOLDS(!asks()); // locked from the start
  lock(0);
  HOLDS(comes());
  HOLDS(asks());
  lock(1);
  HOLDS(!asks());
  lock(0);
  HOLDS(comes());

  screens(0);
  HOLDS(!asks());
  screens(2); // dimmed: they can be read
  HOLDS(comes());
  screens(1);
  HOLDS(asks());

  elsewhere = DWM_CLOAKED_SHELL;
  HOLDS(!asks());
  elsewhere = 0;
  if (tells) tells(NULL, 0x8018, vui_win_of(w)->hwnd, OBJID_WINDOW, 0, 0, 0);
  HOLDS(comes());
  HOLDS(vui_window_visible(w)); // to the program it is there all the time
  vui_window_close(w);
  vui_end();
  HOLDS(vui_begin() == 0 && hooks == 1); // another app in the same program listens no second time
  vui_end();

  char line[1024];
  snprintf(line, sizeof line, "\"%s\" refused", argv[0]);
  STARTUPINFOA si = {.cb = sizeof si};
  PROCESS_INFORMATION p;
  DWORD code = 1;
  if (CreateProcessA(NULL, line, NULL, NULL, TRUE, 0, NULL, NULL, &si, &p) &&
      WaitForSingleObject(p.hProcess, 20000) == WAIT_OBJECT_0)
    GetExitCodeProcess(p.hProcess, &code);
  HOLDS(code == 0);
  return wrong;
}
