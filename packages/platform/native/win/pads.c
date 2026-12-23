// Gamepads, by XInput: Xbox's and those that say they are one, four at most. XInput tells nothing by itself, so a
// thread looks at them, and wakes the loop only when one of them changed.
#include "win.h"

#include <math.h>
#include <xinput.h>

enum { MOST = XUSER_MAX_COUNT };
// How often it looks (ms): at pads that are there, and for one that came, which takes XInput long.
enum { OFTEN = 4, SELDOM = 2000 };

static DWORD(WINAPI *get_state)(DWORD, XINPUT_STATE *);
static DWORD(WINAPI *set_state)(DWORD, XINPUT_VIBRATION *);
static HANDLE stop, looker;
static SRWLOCK lock = SRWLOCK_INIT;
// Under `lock`: what the thread saw last.
static struct {
  int here;
  XINPUT_STATE state;
} seen[MOST];
static int asked; // the loop is told already
// The loop's: which place of native/common's each has (-1: none), and how often its motors were set.
static int32_t place_of[MOST];
static int32_t shakes[MOST];

static DWORD WINAPI look_thread(void *context) {
  (void)context;
  DWORD waited = SELDOM;
  do {
    int any = 0, news = 0;
    for (DWORD i = 0; i < MOST; i++) {
      if (!seen[i].here && waited < SELDOM) continue; // only this thread writes it
      XINPUT_STATE now = {0};
      int here = get_state(i, &now) == ERROR_SUCCESS;
      AcquireSRWLockExclusive(&lock);
      if (here != seen[i].here || (here && now.dwPacketNumber != seen[i].state.dwPacketNumber)) {
        seen[i].here = here;
        seen[i].state = now;
        news = !asked;
        asked = 1;
      }
      ReleaseSRWLockExclusive(&lock);
      any |= here;
      if (news) PostMessageW(vui_hub, VUI_PADS_NEW, 0, 0);
      news = 0;
    }
    waited = waited >= SELDOM ? 0 : waited + OFTEN;
    if (!any) waited = SELDOM;
    if (WaitForSingleObject(stop, any ? OFTEN : SELDOM) != WAIT_TIMEOUT) return 0;
  } while (1);
}

static void button(int32_t pad, int32_t which, int down) { vui_told_pad_part(pad, which, down, down); }
// 0 inside of what a stick at rest may give, by Microsoft's figure for each.
static void stick(int32_t pad, int32_t axis, double x, double y, double rest) {
  int still = x * x + y * y < rest * rest;
  vui_told_pad_part(pad, VUI_PAD_BUTTONS + axis, still ? 0 : fmax(x / 32767, -1), 0);
  vui_told_pad_part(pad, VUI_PAD_BUTTONS + axis + 1, still ? 0 : fmin(-y / 32767, 1), 0); // ours points down
}
static void tell(int32_t pad, const XINPUT_GAMEPAD *g) {
  // In the order of a browser's standard gamepad; 6 and 7 are the triggers.
  static const WORD bits[] = {XINPUT_GAMEPAD_A, XINPUT_GAMEPAD_B, XINPUT_GAMEPAD_X, XINPUT_GAMEPAD_Y,
                              XINPUT_GAMEPAD_LEFT_SHOULDER, XINPUT_GAMEPAD_RIGHT_SHOULDER, 0, 0, XINPUT_GAMEPAD_BACK,
                              XINPUT_GAMEPAD_START, XINPUT_GAMEPAD_LEFT_THUMB, XINPUT_GAMEPAD_RIGHT_THUMB,
                              XINPUT_GAMEPAD_DPAD_UP, XINPUT_GAMEPAD_DPAD_DOWN, XINPUT_GAMEPAD_DPAD_LEFT,
                              XINPUT_GAMEPAD_DPAD_RIGHT};
  for (int32_t i = 0; i < (int32_t)(sizeof bits / sizeof *bits); i++) if (bits[i]) button(pad, i, (g->wButtons & bits[i]) != 0);
  vui_told_pad_part(pad, 6, g->bLeftTrigger / 255.0, g->bLeftTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD);
  vui_told_pad_part(pad, 7, g->bRightTrigger / 255.0, g->bRightTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD);
  stick(pad, 0, g->sThumbLX, g->sThumbLY, XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE);
  stick(pad, 2, g->sThumbRX, g->sThumbRY, XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE);
}
void vui_pads_look(void) {
  for (int i = 0; i < MOST && looker; i++) {
    AcquireSRWLockExclusive(&lock);
    asked = 0;
    int here = seen[i].here;
    XINPUT_GAMEPAD g = seen[i].state.Gamepad;
    ReleaseSRWLockExclusive(&lock);
    if (here && place_of[i] < 0) place_of[i] = vui_told_pad("Xbox controller");
    if (place_of[i] < 0) continue;
    if (here) {
      tell(place_of[i], &g);
    } else {
      vui_told_pad_gone(place_of[i]);
      place_of[i] = -1;
    }
  }
}

void vui_os_pads_start(void) {
  for (int i = 0; i < MOST; i++) {
    seen[i].here = 0;
    place_of[i] = -1;
  }
  asked = 0;
  HMODULE lib = LoadLibraryExW(L"xinput1_4.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
  if (!lib) return;
  get_state = (DWORD(WINAPI *)(DWORD, XINPUT_STATE *))(void *)GetProcAddress(lib, "XInputGetState");
  set_state = (DWORD(WINAPI *)(DWORD, XINPUT_VIBRATION *))(void *)GetProcAddress(lib, "XInputSetState");
  if (!get_state || !set_state) return;
  stop = CreateEventW(NULL, TRUE, FALSE, NULL);
  looker = CreateThread(NULL, 0, look_thread, NULL, 0, NULL);
}
static void still(vui_window *w, int32_t n) {
  (void)w;
  int i = n % MOST;
  if (looker && shakes[i] == n / MOST) set_state((DWORD)i, &(XINPUT_VIBRATION){0});
}
void vui_os_pads_stop(void) {
  if (!looker) return;
  SetEvent(stop);
  WaitForSingleObject(looker, INFINITE);
  for (int i = 0; i < MOST; i++) if (place_of[i] >= 0) set_state((DWORD)i, &(XINPUT_VIBRATION){0});
  CloseHandle(looker);
  CloseHandle(stop);
  looker = stop = NULL;
}
int32_t vui_os_pad_rumble(int32_t pad, double strong, double weak, double seconds) {
  for (int i = 0; i < MOST && looker; i++) {
    if (place_of[i] != pad) continue;
    int on = seconds > 0;
    XINPUT_VIBRATION v = {on ? (WORD)(fmin(fmax(strong, 0), 1) * 65535) : 0, on ? (WORD)(fmin(fmax(weak, 0), 1) * 65535) : 0};
    if (set_state((DWORD)i, &v) != ERROR_SUCCESS) return 0;
    shakes[i] = (shakes[i] + 1) % 100000; // what an earlier one is to end is no longer
    if (on) vui_after(seconds, NULL, still, shakes[i] * MOST + i);
    return 1;
  }
  return 0;
}
