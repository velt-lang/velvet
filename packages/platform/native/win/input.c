// Keys, the mouse, the pointer lock, and which window has the keyboard. A game acts on what is held: a release
// that never comes leaves its player running, so each press told is let go here at the latest when the
// keyboard goes elsewhere.
#include "win.h"

#include <stdlib.h>

int32_t vui_test_mods = -1;
int vui_test_clicks;

static vui_window *keyed;
vui_window *vui_keyed(void) { return keyed; }

static int held(int vk) { return GetKeyState(vk) < 0; }

int32_t vui_mods_now(vui_window *w) {
  if (vui_test_mods >= 0) return vui_test_mods;
  int control = held(VK_CONTROL), alt = held(VK_MENU);
  // AltGr is the right Alt with a left Control that nobody pressed: it types, and is no shortcut.
  if (held(VK_RMENU) && control && !w->keys[0x1D] && !held(VK_RCONTROL)) control = alt = 0;
  return (held(VK_SHIFT) ? 1 : 0) | (control ? 2 : 0) | (alt ? 4 : 0) |
         (held(VK_LWIN) || held(VK_RWIN) ? 8 : 0) | (GetKeyState(VK_CAPITAL) & 1 ? 16 : 0) |
         (GetKeyState(VK_NUMLOCK) & 1 ? 32 : 0);
}

static void push_key(vui_window *w, int code, int action, int32_t mods) {
  w->keys[code] = action != 0;
  vui_event e = vui_event_of(w, VUI_KEY);
  e.a = vui_key_of(code);
  e.b = action;
  e.c = mods;
  e.d = code;
  vui_push(e);
}

static void key(vui_window *w, WPARAM vk, LPARAM lp, int down) {
  int code = HIWORD(lp) & (VUI_CODES - 1);
  if (!code) code = (int)MapVirtualKeyW((UINT)vk, MAPVK_VK_TO_VSC); // from a program that sends keys
  if (code == 0x136) code = 0x36; // the right Shift, which some keyboards call an extended one
  if (code == 0x1D && down) {
    // AltGr's left Control: the right Alt comes with it, at the same time.
    MSG next;
    if (PeekMessageW(&next, NULL, 0, 0, PM_NOREMOVE) &&
        (next.message == WM_KEYDOWN || next.message == WM_SYSKEYDOWN) && next.wParam == VK_MENU &&
        (HIWORD(next.lParam) & KF_EXTENDED) && next.time == (DWORD)GetMessageTime()) {
      return;
    }
  }
  if (!down && vk == VK_SHIFT) {
    // With both down Windows tells of the last one's release only.
    int32_t mods = vui_mods_now(w);
    if (w->keys[0x2A] && (code == 0x2A || !(mods & 1))) push_key(w, 0x2A, 0, mods);
    if (w->keys[0x36] && (code == 0x36 || !(mods & 1))) push_key(w, 0x36, 0, mods);
  } else if (down || w->keys[code]) { // else told up already, or its press was not for us
    push_key(w, code, !down ? 0 : lp & (1 << 30) ? 2 : 1, vui_mods_now(w));
  }
  vui_wake(NULL);
}

// A UTF-16 unit that a key typed, or an input method.
static void typed(vui_window *w, uint16_t c) {
  uint32_t point = c;
  if (c >= 0xD800 && c < 0xDC00) {
    w->high = c;
    return;
  }
  if (c >= 0xDC00 && c < 0xE000) {
    if (!w->high) return;
    point = 0x10000 + ((uint32_t)(w->high - 0xD800) << 10) + (c - 0xDC00u);
  }
  w->high = 0;
  if (point < 0x20 || point == 0x7F) return; // Enter and the like, and Control with a letter
  if (!w->input) {
    vui_event e = vui_event_of(w, VUI_TEXT);
    e.a = (int32_t)point;
    vui_push(e);
  } else {
    wchar_t s[2] = {(wchar_t)c, 0};
    int n = 1;
    if (point > 0xFFFF) {
      s[0] = (wchar_t)(0xD800 + ((point - 0x10000) >> 10));
      s[1] = (wchar_t)c;
      n = 2;
    }
    vui_event e = vui_event_of(w, VUI_COMMIT);
    e.c = e.d = -1;
    e.text = calloc(1, 8);
    if (e.text) WideCharToMultiByte(CP_UTF8, 0, s, n, e.text, 7, NULL, NULL);
    vui_push(e);
  }
  vui_wake(NULL);
}

static void button_up(vui_window *w, int button) {
  w->buttons[button] = 0;
  vui_event e = vui_event_of(w, VUI_MOUSE_BUTTON);
  e.z = vui_now();
  e.a = button;
  e.x = w->last_x / w->scale;
  e.y = w->last_y / w->scale;
  vui_push(e);
}

// Lets go of the buttons told down, all but those of `still` (a bit each).
void vui_buttons_up(vui_window *w, unsigned still) {
  int any = 0;
  for (int i = 0; i < VUI_BUTTONS; i++) {
    if (w->buttons[i] && !(still >> i & 1)) button_up(w, i);
    any |= w->buttons[i];
  }
  if (!any && GetCapture() == w->hwnd) ReleaseCapture();
}

// The buttons a mouse message says are down.
static unsigned down_of(WPARAM wp) {
  WORD k = GET_KEYSTATE_WPARAM(wp);
  return (k & MK_LBUTTON ? 1u : 0) | (k & MK_RBUTTON ? 2u : 0) | (k & MK_MBUTTON ? 4u : 0) |
         (k & MK_XBUTTON1 ? 8u : 0) | (k & MK_XBUTTON2 ? 16u : 0);
}

static void button(vui_window *w, int n, int down, LPARAM lp) {
  if (!down && !w->buttons[n]) return; // told up already
  int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
  w->last_x = x;
  w->last_y = y;
  if (down) {
    DWORD at = (DWORD)GetMessageTime();
    int close = abs(x - w->click_x) <= GetSystemMetrics(SM_CXDOUBLECLK) / 2 &&
               abs(y - w->click_y) <= GetSystemMetrics(SM_CYDOUBLECLK) / 2;
    int more = w->clicks && w->click == n && close && at - w->click_at <= GetDoubleClickTime();
    w->clicks = vui_test_clicks ? vui_test_clicks : more ? w->clicks + 1 : 1;
    w->click = n;
    w->click_at = at;
    w->click_x = x;
    w->click_y = y;
    // Its release is ours too, wherever the pointer is then.
    if (!w->ghost) SetCapture(w->hwnd);
  }
  w->buttons[n] = (uint8_t)down;
  vui_event e = vui_event_of(w, VUI_MOUSE_BUTTON);
  e.z = vui_now();
  e.a = n;
  e.b = down;
  e.c = vui_mods_now(w);
  e.d = vui_test_clicks ? vui_test_clicks : w->clicks;
  e.x = x / w->scale;
  e.y = y / w->scale;
  vui_push(e);
  int any = 0;
  for (int i = 0; i < VUI_BUTTONS; i++) any |= w->buttons[i];
  if (!any && GetCapture() == w->hwnd) ReleaseCapture();
  vui_wake(NULL);
}

static void moved(vui_window *w, WPARAM wp, LPARAM lp) {
  if (!w->inside && !w->ghost) {
    TRACKMOUSEEVENT t = {.cbSize = sizeof t, .dwFlags = TME_LEAVE, .hwndTrack = w->hwnd};
    TrackMouseEvent(&t);
  }
  w->inside = 1;
  vui_buttons_up(w, down_of(wp)); // a release went elsewhere
  int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
  // Windows sends one also when only the windows changed.
  if (w->locked || (x == w->last_x && y == w->last_y)) return;
  w->last_x = x;
  w->last_y = y;
  vui_event e = vui_event_of(w, VUI_MOUSE_MOVE);
  e.z = vui_now();
  e.c = vui_mods_now(w);
  e.x = x / w->scale;
  e.y = y / w->scale;
  vui_push(e);
  vui_wake(NULL);
}

static void wheel(vui_window *w, WPARAM wp, LPARAM lp, int across) {
  double steps = GET_WHEEL_DELTA_WPARAM(wp) / (double)WHEEL_DELTA;
  UINT lines = 3;
  SystemParametersInfoW(across ? SPI_GETWHEELSCROLLCHARS : SPI_GETWHEELSCROLLLINES, 0, &lines, 0);
  double by = steps * (lines == WHEEL_PAGESCROLL ? vui_window_height(w) : lines * 16.0);
  vui_event e = vui_event_of(w, VUI_SCROLL);
  // The content moves the other way than the wheel tilts; with Shift a wheel goes across.
  e.c = vui_mods_now(w);
  if (across) e.x = -by;
  else if (e.c & 1) e.x = by;
  else e.y = by;
  e.z = vui_now();
  POINT at = {GET_X_LPARAM(lp), GET_Y_LPARAM(lp)}; // of the screen
  ScreenToClient(w->hwnd, &at);
  e.at_x = at.x / w->scale;
  e.at_y = at.y / w->scale;
  vui_push(e);
  vui_wake(NULL);
}

// How many menus are open. A menu takes all input for itself.
static int menus;
void vui_no_menu(void) { menus = 0; }
void vui_menu(int more) {
  menus = menus + more > 0 ? menus + more : 0;
  for (vui_window *w = vui_front; w; w = w->next) vui_keyboard(w);
}

void vui_keyboard(vui_window *w) {
  int has = w->key && !w->covered && !w->away && !menus;
  if (has == w->focused) {
    return;
  }
  w->focused = has;
  if (has) {
    keyed = w;
  } else {
    // Whatever goes up from now on, another app may be told of it and not we.
    vui_window_lock_pointer(w, 0);
    for (int i = 0; i < VUI_CODES; i++) {
      if (w->keys[i]) push_key(w, i, 0, 0);
    }
    // A button that is really down stays the window's until it is up (it has the capture); but not to a
    // menu, which keeps the release. A ghost's never is.
    if (w->ghost || w->key) vui_buttons_up(w, 0);
    if (keyed == w) keyed = NULL;
  }
  vui_event e = vui_event_of(w, VUI_FOCUS);
  e.a = has;
  vui_push(e);
  vui_wake(NULL);
}

void vui_input_closed(vui_window *w) {
  vui_window_lock_pointer(w, 0);
  if (keyed == w) keyed = NULL;
}

static void where(POINT *at) { GetCursorPos(at); }
static void warp(POINT to) { SetCursorPos(to.x, to.y); }
// Windows can't part the pointer from the mouse: it is held in one pixel, and the mouse is read by itself.
// Both end when another app comes in front, and with the process.
static void part(vui_window *w, int from_the_mouse) {
  RAWINPUTDEVICE mouse = {1, 2, from_the_mouse ? 0 : RIDEV_REMOVE, from_the_mouse ? w->hwnd : NULL};
  RegisterRawInputDevices(&mouse, 1, sizeof mouse);
  if (from_the_mouse) {
    POINT at;
    GetCursorPos(&at);
    RECT one = {at.x, at.y, at.x + 1, at.y + 1};
    ClipCursor(&one);
    SetCursor(NULL);
  } else {
    ClipCursor(NULL);
    SetCursor(vui_cursor_of(w->cursor));
  }
}
const vui_pointer vui_real_pointer = {where, warp, part};
vui_pointer vui_the_pointer = {where, warp, part};

int32_t vui_window_lock_pointer(vui_window *w, int32_t on) {
  if (w->locked == !!on || (on && keyed != w)) {
    return w->locked;
  }
  w->locked = !!on;
  if (on) {
    vui_the_pointer.where(&w->pointer);
    // In the middle: a click must not land in another app's window, nor on the title bar.
    RECT r;
    GetClientRect(w->hwnd, &r);
    POINT middle = {r.right / 2, r.bottom / 2};
    ClientToScreen(w->hwnd, &middle);
    vui_the_pointer.warp(middle);
    vui_the_pointer.part(w, 1);
  } else {
    vui_the_pointer.part(w, 0);
    vui_the_pointer.warp(w->pointer);
  }
  vui_event e = vui_event_of(w, VUI_POINTER_LOCK);
  e.a = w->locked;
  vui_push(e);
  vui_wake(NULL);
  return w->locked;
}

void vui_mouse_delta(vui_window *w, double x, double y, double raw_x, double raw_y) {
  if (!w->locked) return;
  int raw = raw_x != 0 || raw_y != 0; // a device that measures nothing itself gets the other
  vui_event e = vui_event_of(w, VUI_MOUSE_DELTA);
  e.x = x;
  e.y = y;
  e.z = raw ? raw_x : x;
  e.w = raw ? raw_y : y;
  e.c = vui_mods_now(w);
  vui_push(e);
  vui_wake(NULL);
}

// Windows tells of the mouse's own steps only, not what the pointer would have made of them.
static void raw_input(vui_window *w, LPARAM lp) {
  RAWINPUT in;
  UINT size = sizeof in;
  if (GetRawInputData((HRAWINPUT)lp, RID_INPUT, &in, &size, sizeof(RAWINPUTHEADER)) == (UINT)-1 ||
      in.header.dwType != RIM_TYPEMOUSE || (in.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE)) {
    return;
  }
  double x = in.data.mouse.lLastX, y = in.data.mouse.lLastY;
  if (x != 0 || y != 0) vui_mouse_delta(w, x / w->scale, y / w->scale, x, y);
}

// Gives 1 when the message was the input's, with its `result`.
int vui_input_message(vui_window *w, UINT m, WPARAM wp, LPARAM lp, LRESULT *result) {
  *result = 0;
  switch (m) {
    case WM_KEYDOWN:
    case WM_KEYUP:
      key(w, wp, lp, m == WM_KEYDOWN);
      return 1;
    case WM_SYSKEYDOWN:
    case WM_SYSKEYUP:
      key(w, wp, lp, m == WM_SYSKEYDOWN);
      return 0; // Windows' own too: Alt-F4
    case WM_CHAR:
      typed(w, (uint16_t)wp);
      return 1;
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
      button(w, 0, m == WM_LBUTTONDOWN, lp);
      return 1;
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP:
      button(w, 1, m == WM_RBUTTONDOWN, lp);
      return 1;
    case WM_MBUTTONDOWN:
    case WM_MBUTTONUP:
      button(w, 2, m == WM_MBUTTONDOWN, lp);
      return 1;
    case WM_XBUTTONDOWN:
    case WM_XBUTTONUP:
      button(w, GET_XBUTTON_WPARAM(wp) == XBUTTON1 ? 3 : 4, m == WM_XBUTTONDOWN, lp);
      *result = TRUE;
      return 1;
    case WM_MOUSEMOVE:
      moved(w, wp, lp);
      return 1;
    case WM_MOUSELEAVE:
      w->inside = 0;
      w->last_x = w->last_y = INT32_MIN;
      vui_push(vui_event_of(w, VUI_MOUSE_LEAVE));
      vui_wake(NULL);
      return 1;
    case WM_MOUSEWHEEL:
    case WM_MOUSEHWHEEL:
      wheel(w, wp, lp, m == WM_MOUSEHWHEEL);
      return 1;
    case WM_CAPTURECHANGED:
      if ((HWND)lp != w->hwnd) vui_buttons_up(w, 0);
      return 1;
    case WM_INPUT:
      raw_input(w, lp);
      return 0; // Windows frees it
    case WM_SETCURSOR:
      if (LOWORD(lp) != HTCLIENT) return 0;
      SetCursor(w->locked ? NULL : vui_cursor_of(w->cursor));
      *result = TRUE;
      return 1;
    case WM_SETFOCUS:
    case WM_KILLFOCUS:
      if (!w->ghost) {
        w->key = m == WM_SETFOCUS;
        vui_keyboard(w);
      }
      return 1;
    case WM_ENABLE: // a dialog of its own is open, or gone
      w->covered = !wp;
      vui_keyboard(w);
      return 1;
  }
  return 0;
}

// Without input methods yet (epic E13, task 4): what is composed comes once it is done, as typed text.
void vui_window_set_text_input(vui_window *w, int32_t on, double x, double y, double width, double height,
                               const char *text, int64_t start, int64_t from, int64_t to) {
  (void)x, (void)y, (void)width, (void)height, (void)text, (void)start, (void)from, (void)to;
  if (!on) vui_forget_text(w);
  w->input = on;
}
