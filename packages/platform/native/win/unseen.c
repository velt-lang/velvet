// When nobody can see a window though it is shown: the computer is locked, its screens are off, or the window is on a
// desktop that isn't the one in front. Then it gets no frames by the display's clock, as a minimised one
// (native/common gives it a late one now and then), and its next one as soon as it can be seen again.
#include "win.h"

#include <dwmapi.h>
#include <wtsapi32.h>

// Tells when the screens of this user go off and on. (Of winnt.h's, spelt out: not every compiler's has it.)
static const GUID SCREENS = {0x2b84c20e, 0xad23, 0x4ddf, {0x93, 0xdb, 0x05, 0xff, 0xbd, 0x7e, 0xfc, 0xa5}};
enum { CAME = 0x8018 }; // a window is on the desktop in front again (EVENT_OBJECT_UNCLOAKED)

static int locked, off;

int vui_seen(vui_window *w) {
  if (!vui_window_visible(w) || locked || off) return 0;
  DWORD hidden = 0;
  return FAILED(DwmGetWindowAttribute(vui_win_of(w)->hwnd, DWMWA_CLOAKED, &hidden, sizeof hidden)) || !hidden;
}

static void CALLBACK came(HWINEVENTHOOK h, DWORD event, HWND hwnd, LONG object, LONG child, DWORD thread, DWORD at) {
  (void)h, (void)event, (void)hwnd, (void)child, (void)thread, (void)at;
  if (object == OBJID_WINDOW) vui_frames_again();
}

// Once for the program, as its hidden window is there until it ends.
void vui_unseen_start(void) {
  RegisterPowerSettingNotification(vui_hub, &SCREENS, DEVICE_NOTIFY_WINDOW_HANDLE);
  SetWinEventHook(CAME, CAME, NULL, came, GetCurrentProcessId(), 0, WINEVENT_OUTOFCONTEXT);
  // The screens' state comes by itself, that of the lock is asked for; but not if nobody will tell of the unlocking.
  if (!WTSRegisterSessionNotification(vui_hub, NOTIFY_FOR_THIS_SESSION)) return;
  WTSINFOEXW *info = NULL;
  DWORD size = 0;
  if (!WTSQuerySessionInformationW(WTS_CURRENT_SERVER_HANDLE, WTS_CURRENT_SESSION, WTSSessionInfoEx, (LPWSTR *)&info, &size))
    return;
  if (info->Level == 1) locked = info->Data.WTSInfoExLevel1.SessionFlags == WTS_SESSIONSTATE_LOCK;
  WTSFreeMemory(info);
}

void vui_unseen_message(UINT m, WPARAM wp, LPARAM lp) {
  if (m == WM_WTSSESSION_CHANGE) {
    if (wp == WTS_SESSION_LOCK) locked = 1;
    if (wp == WTS_SESSION_UNLOCK) locked = 0;
  } else if (wp == PBT_POWERSETTINGCHANGE) {
    const POWERBROADCAST_SETTING *s = (const POWERBROADCAST_SETTING *)lp;
    if (IsEqualGUID(&s->PowerSetting, &SCREENS)) off = !*(const DWORD *)(const void *)s->Data; // 2: dimmed
  }
  vui_frames_again();
}
