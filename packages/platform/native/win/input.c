// Keys, the mouse and the pointer lock, as Windows' messages tell them. What is held, and what of it is let go when
// the keyboard goes elsewhere, is native/common's.
#include "win.h"

#include <math.h>
#include <stdlib.h>

static int held(int vk) { return GetKeyState(vk) < 0; }

int32_t vui_mods_now(vui_window *w) {
  int control = held(VK_CONTROL), alt = held(VK_MENU);
  // AltGr is the right Alt with a left Control that nobody pressed: it types, and is no shortcut.
  if (held(VK_RMENU) && control && !w->keys[0x1D] && !held(VK_RCONTROL)) control = alt = 0;
  return (held(VK_SHIFT) ? 1 : 0) | (control ? 2 : 0) | (alt ? 4 : 0) |
         (held(VK_LWIN) || held(VK_RWIN) ? 8 : 0) | (GetKeyState(VK_CAPITAL) & 1 ? 16 : 0) |
         (GetKeyState(VK_NUMLOCK) & 1 ? 32 : 0);
}

// What the key types in the user's layout with Shift or without, and by AltGr, as `vui_key_prints` has it: a code point, 0 for
// nothing.
static uint32_t types(WPARAM vk, int code, int shift, int altgr) {
  BYTE state[256] = {[VK_SHIFT] = shift ? 0x80 : 0, [VK_CONTROL] = altgr ? 0x80 : 0, [VK_MENU] = altgr ? 0x80 : 0,
                     [VK_NUMLOCK] = (BYTE)(GetKeyState(VK_NUMLOCK) & 1)};
  wchar_t s[8] = {0};
  // 4: a dead key that waits for its letter goes on waiting (Windows 10 1607 and later).
  int n = ToUnicodeEx((UINT)vk, (UINT)code & 0xFF, state, s, 8, 4, GetKeyboardLayout(0));
  if (n == 2 && IS_SURROGATE_PAIR(s[0], s[1])) return 0x10000 + ((s[0] - 0xD800u) << 10) + (s[1] - 0xDC00u);
  if (n < 0) return s[0]; // a dead key, its sign
  // Pressed by itself a dead key waits already (TranslateMessage comes first), and is asked for once more: both signs come.
  return n > 0 && n <= 8 ? s[n - 1] : 0;
}
// Tells what is printed on the pressed key, and gives `mods` without Control and Alt where they are AltGr: also pressed by
// hand they are, on a key that has a character there.
static int32_t printed(WPARAM vk, int code, int32_t mods) {
  int altgr = (mods & (2 | 4)) == (2 | 4) || (held(VK_RMENU) && held(VK_CONTROL) && !(mods & (2 | 4)));
  uint32_t c = altgr ? types(vk, code, mods & 1, 1) : 0;
  if (c > ' ') {
    vui_key_prints(code, c, c);
    return mods & ~(2 | 4);
  }
  vui_key_prints(code, types(vk, code, 0, 0), types(vk, code, 1, 0));
  return mods;
}

static void key(vui_window *w, WPARAM vk, LPARAM lp, int down) {
  if (vk == VK_PROCESSKEY) return; // the input method's
  int code = HIWORD(lp) & (VUI_CODES - 1);
  if (!code) code = (int)MapVirtualKeyW((UINT)vk, MAPVK_VK_TO_VSC); // from a program that sends keys
  if (!code) return;
  if (code == 0x136) code = 0x36; // the right Shift, which some keyboards call an extended one
  if (code == 0x1D && down) {
    // AltGr's left Control: the right Alt comes with it, at the same time.
    MSG next;
    if (PeekMessageW(&next, NULL, 0, 0, PM_NOREMOVE) &&
        (next.message == WM_KEYDOWN || next.message == WM_SYSKEYDOWN) && next.wParam == VK_MENU &&
        (HIWORD(next.lParam) & KF_EXTENDED) && next.time == (DWORD)GetMessageTime())
      return;
  }
  int32_t mods = vui_mods_now(w);
  if (!down && vk == VK_SHIFT) {
    // With both down Windows tells of the last one's release only.
    if (code == 0x2A || !(mods & 1)) vui_told_key(w, 0x2A, 0, mods, NULL);
    if (code == 0x36 || !(mods & 1)) vui_told_key(w, 0x36, 0, mods, NULL);
    return;
  }
  if (down) mods = printed(vk, code, mods);
  // What it types comes as messages of its own. With Control: the letter it has in the user's layout.
  UINT letter = mods & 2 ? MapVirtualKeyW((UINT)vk, MAPVK_VK_TO_CHAR) : 0;
  char text[2] = {letter > ' ' && letter < 0x7F ? (char)letter : 0, 0};
  vui_told_key(w, code, !down ? 0 : lp & (1 << 30) ? 2 : 1, mods, text[0] ? text : NULL);
}

// A UTF-16 unit that a key typed.
static void typed(vui_window *w, uint16_t c) {
  win_window *o = vui_win_of(w);
  wchar_t s[2] = {c, 0};
  int n = 1;
  if (c >= 0xD800 && c < 0xDC00) {
    o->high = c;
    return;
  }
  if (c >= 0xDC00 && c < 0xE000) {
    if (!o->high) return;
    s[0] = o->high;
    s[1] = c;
    n = 2;
  }
  o->high = 0;
  // Control and Space is one. With Alt too it is a letter of the keyboard's third row.
  if ((vui_mods_now(w) & (2 | 4)) == 2) return;
  char *text = vui_narrow(s, n);
  vui_told_text(w, text);
  free(text);
}

// The buttons a mouse message says are down.
static unsigned down_of(WPARAM wp) {
  WORD k = GET_KEYSTATE_WPARAM(wp);
  return (k & MK_LBUTTON ? 1u : 0) | (k & MK_RBUTTON ? 2u : 0) | (k & MK_MBUTTON ? 4u : 0) |
         (k & MK_XBUTTON1 ? 8u : 0) | (k & MK_XBUTTON2 ? 16u : 0);
}
// Lets go of the buttons told down, all but those of `still` (a bit each).
static void buttons_up(vui_window *w, unsigned still) {
  for (int i = 0; i < VUI_MOUSE_BUTTONS; i++)
    if (w->buttons[i] && !(still >> i & 1)) vui_told_button(w, i, 0, w->pointer_x, w->pointer_y, vui_mods_now(w), 0);
}
void vui_let_go(vui_window *w) {
  static const int keys[VUI_MOUSE_BUTTONS] = {VK_LBUTTON, VK_RBUTTON, VK_MBUTTON, VK_XBUTTON1, VK_XBUTTON2};
  unsigned still = 0;
  for (int i = 0; i < VUI_MOUSE_BUTTONS; i++) still |= held(keys[i]) ? 1u << i : 0;
  buttons_up(w, still);
}

// Two fingers on a precision touchpad: Windows makes a wheel of them, with a Control that nobody holds. It doesn't say when
// they are lifted: the pinch is over when nothing more comes for a while, or something else does.
enum { PINCH_TIMER = 1, PINCH_OVER = 200 }; // milliseconds
static void pinch(vui_window *w, int32_t phase, double larger) {
  win_window *o = vui_win_of(w);
  o->pinching = phase != VUI_PHASE_END;
  if (o->pinching) SetTimer(o->hwnd, PINCH_TIMER, PINCH_OVER, NULL);
  else KillTimer(o->hwnd, PINCH_TIMER);
  vui_told_pinch(w, (vui_event){.x = larger, .b = phase, .c = vui_mods_now(w), .z = vui_now(), .at_x = o->pinch_x,
                                .at_y = o->pinch_y});
}
static void end_pinch(vui_window *w) {
  if (vui_win_of(w)->pinching) pinch(w, VUI_PHASE_END, 0);
}
static void pinched(vui_window *w, double steps, POINT at) {
  win_window *o = vui_win_of(w);
  o->pinch_x = at.x / w->scale;
  o->pinch_y = at.y / w->scale;
  if (!o->pinching) pinch(w, VUI_PHASE_BEGIN, 0);
  // As programs zoom by a wheel: a tenth for each of its steps, and as much back.
  pinch(w, VUI_PHASE_MOVE, pow(1.1, steps) - 1);
}

static void button(vui_window *w, int n, int down, LPARAM lp) {
  win_window *o = vui_win_of(w);
  int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
  o->last_x = x;
  o->last_y = y;
  if (down) {
    end_pinch(w);
    DWORD at = (DWORD)GetMessageTime();
    int close = abs(x - o->click_x) <= GetSystemMetrics(SM_CXDOUBLECLK) / 2 &&
                abs(y - o->click_y) <= GetSystemMetrics(SM_CYDOUBLECLK) / 2;
    int more = o->clicks && o->click == n && close && at - o->click_at <= GetDoubleClickTime();
    o->clicks = more ? o->clicks + 1 : 1;
    o->click = n;
    o->click_at = at;
    o->click_x = x;
    o->click_y = y;
    SetCapture(o->hwnd); // its release is ours too, wherever the pointer is then
  }
  vui_told_button(w, n, down, x / w->scale, y / w->scale, vui_mods_now(w), o->clicks);
  int any = 0;
  for (int i = 0; i < VUI_MOUSE_BUTTONS; i++) any |= w->buttons[i];
  if (!any && GetCapture() == o->hwnd) ReleaseCapture();
}

void vui_pointer_gone(vui_window *w) {
  win_window *o = vui_win_of(w);
  if (!o->inside) return;
  TRACKMOUSEEVENT t = {.cbSize = sizeof t, .dwFlags = TME_CANCEL | TME_LEAVE, .hwndTrack = o->hwnd};
  TrackMouseEvent(&t);
  o->inside = 0;
  o->last_x = o->last_y = INT32_MIN;
  vui_told_pointer_left(w);
}
static void moved(vui_window *w, WPARAM wp, LPARAM lp) {
  win_window *o = vui_win_of(w);
  if (!o->inside) {
    TRACKMOUSEEVENT t = {.cbSize = sizeof t, .dwFlags = TME_LEAVE, .hwndTrack = o->hwnd};
    TrackMouseEvent(&t);
  }
  o->inside = 1;
  buttons_up(w, down_of(wp)); // a release went elsewhere
  int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
  // Windows sends one also when only the windows changed.
  if (x == o->last_x && y == o->last_y) return;
  o->last_x = x;
  o->last_y = y;
  vui_told_pointer(w, x / w->scale, y / w->scale, vui_mods_now(w), 0);
}

static void wheel(vui_window *w, WPARAM wp, LPARAM lp, int across) {
  double steps = GET_WHEEL_DELTA_WPARAM(wp) / (double)WHEEL_DELTA;
  POINT at = {GET_X_LPARAM(lp), GET_Y_LPARAM(lp)}; // of the screen
  ScreenToClient(vui_win_of(w)->hwnd, &at);
  if (vui_hole_at(w, at)) return; // Windows may send it to who has the keyboard
  if (!across && (GET_KEYSTATE_WPARAM(wp) & MK_CONTROL) && !held(VK_CONTROL)) {
    pinched(w, steps, at);
    return;
  }
  end_pinch(w);
  UINT lines = 3;
  SystemParametersInfoW(across ? SPI_GETWHEELSCROLLCHARS : SPI_GETWHEELSCROLLLINES, 0, &lines, 0);
  double by = steps * (lines == WHEEL_PAGESCROLL ? w->height : lines * 16.0);
  vui_event e = {.c = vui_mods_now(w), .z = vui_now(), .at_x = at.x / w->scale, .at_y = at.y / w->scale};
  // The content moves the other way than the wheel tilts; with Shift a wheel goes across.
  if (across) e.x = -by;
  else if (e.c & 1) e.x = by;
  else e.y = by;
  vui_told_scroll(w, e);
}

// Windows can't part the pointer from the mouse: it is held in one pixel, and the mouse is read by itself. Both end
// when another app comes in front, and with the process.
void vui_lock(vui_window *w, int on) {
  win_window *o = vui_win_of(w);
  o->placed = 0;
  RAWINPUTDEVICE mouse = {1, 2, on ? 0 : RIDEV_REMOVE, on ? o->hwnd : NULL};
  RegisterRawInputDevices(&mouse, 1, sizeof mouse);
  if (on) {
    GetCursorPos(&o->pointer);
    // In the middle: a click must not land in another app's window, nor on the title bar.
    RECT r;
    GetClientRect(o->hwnd, &r);
    POINT at = {r.right / 2, r.bottom / 2};
    ClientToScreen(o->hwnd, &at);
    SetCursorPos(at.x, at.y);
    RECT one = {at.x, at.y, at.x + 1, at.y + 1};
    ClipCursor(&one);
    SetCursor(NULL);
  } else {
    ClipCursor(NULL);
    SetCursorPos(o->pointer.x, o->pointer.y);
    SetCursor(vui_cursor_of(w->cursor));
  }
}
// From a mouse that tells places and not steps, as a remote desktop's and a virtual machine's: how far it is from the last.
// They count from 0 to 65535 across the display, or across all of them.
static void placed(win_window *o, const RAWINPUT *in, double *x, double *y) {
  const RAWMOUSE *m = &in->data.mouse;
  int all = m->usFlags & MOUSE_VIRTUAL_DESKTOP;
  if (o->placed && o->mouse == in->header.hDevice) {
    *x = (m->lLastX - o->mouse_x) * (double)GetSystemMetrics(all ? SM_CXVIRTUALSCREEN : SM_CXSCREEN) / 65535;
    *y = (m->lLastY - o->mouse_y) * (double)GetSystemMetrics(all ? SM_CYVIRTUALSCREEN : SM_CYSCREEN) / 65535;
  } else {
    *x = *y = 0;
  }
  o->placed = 1;
  o->mouse = in->header.hDevice;
  o->mouse_x = m->lLastX;
  o->mouse_y = m->lLastY;
}
// Windows tells of the mouse's own steps only, not what the pointer would have made of them.
static void raw_input(vui_window *w, LPARAM lp) {
  RAWINPUT in;
  UINT size = sizeof in;
  if (GetRawInputData((HRAWINPUT)lp, RID_INPUT, &in, &size, sizeof(RAWINPUTHEADER)) == (UINT)-1 ||
      in.header.dwType != RIM_TYPEMOUSE)
    return;
  double x = in.data.mouse.lLastX, y = in.data.mouse.lLastY;
  if (in.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE) placed(vui_win_of(w), &in, &x, &y);
  if (x != 0 || y != 0) vui_told_delta(w, x / w->scale, y / w->scale, x, y, vui_mods_now(w));
}

// Gives 1 when the message was the input's, with its `result`.
int vui_input_message(vui_window *w, UINT m, WPARAM wp, LPARAM lp, LRESULT *result) {
  win_window *o = vui_win_of(w);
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
    case WM_SYSCHAR:
      return wp != ' '; // Alt and Space opens the window's menu; with another key Windows would only beep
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
      vui_pointer_gone(w);
      return 1;
    case WM_MOUSEWHEEL:
    case WM_MOUSEHWHEEL:
      wheel(w, wp, lp, m == WM_MOUSEHWHEEL);
      return 1;
    case WM_TIMER:
      if (wp != PINCH_TIMER) return 0;
      end_pinch(w);
      return 1;
    case WM_CAPTURECHANGED:
      if ((HWND)lp != o->hwnd) buttons_up(w, 0);
      vui_holes(w);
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
      vui_told_keyboard(w, m == WM_SETFOCUS);
      return 1;
    case WM_ENABLE: // a dialog of its own is open, or gone
      w->covered = !wp;
      vui_keyboard(w);
      return 1;
  }
  return 0;
}
