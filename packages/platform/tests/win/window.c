// platform (internal): what native/win tells of Windows' messages, on real windows that are never shown. The messages
// are sent to the window's own procedure, so nothing reaches another program. win.test.velt builds and runs it with all
// of native/common and native/win.
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "../../native/win/win.h"
#include <imm.h>

static int wrong;
#define HOLDS(what) ((what) ? (void)0 : (void)(wrong = 1, printf("line %d: not %s\n", __LINE__, #what)))

static vui_window *w;
static HWND hwnd;
static char told[4096];
static void add(const char *format, ...) {
  va_list more;
  va_start(more, format);
  size_t n = strlen(told);
  vsnprintf(told + n, sizeof told - n, format, more);
  va_end(more);
}
static const char *all(void) {
  told[0] = 0;
  for (vui_event e; (e = vui_next_event()).kind;) {
    switch (e.kind) {
      case VUI_KEY: add("key %d %d mods %d; ", e.a, e.b, e.c & 15); break;
      case VUI_TEXT: add("text %x; ", (unsigned)e.a); break;
      case VUI_EDIT: add("edit %d; ", e.a); break;
      case VUI_COMMIT: add("commit %s %d-%d; ", e.text, e.c, e.d); break;
      case VUI_COMPOSE: add("compose %s; ", e.text); break;
      case VUI_MOUSE_MOVE: add("move %g,%g; ", e.x, e.y); break;
      case VUI_MOUSE_BUTTON: add("button %d %d x%d at %g,%g; ", e.a, e.b, e.d, e.x, e.y); break;
      case VUI_SCROLL: add("scroll %d,%d; ", e.x > 0 ? 1 : e.x < 0 ? -1 : 0, e.y > 0 ? 1 : e.y < 0 ? -1 : 0); break;
      case VUI_PINCH: add("pinch %d %.3f at %g,%g; ", e.b, e.x, e.at_x, e.at_y); break;
      case VUI_TOUCH: add("finger %d %d at %g,%g wide %g; ", e.a, e.b, e.x, e.y, e.w); break;
      case VUI_RESIZE: add("size %gx%g%s; ", e.x, e.y, e.a ? "" : " for now"); break;
      case VUI_FULL_SCREEN: add("full %d; ", e.a); break;
      case VUI_TITLE_PART: add("part %d %d; ", e.a, e.b); break;
      case VUI_CLOSE: add("close; "); break;
      case VUI_FRAME: add("frame; "); break;
      case VUI_CLIPBOARD: add("clipboard %s; ", e.a ? e.text : "none"); break;
      case VUI_MOVE: add("place %g,%g%s; ", e.x, e.y, e.a ? "" : " for now"); break;
      case VUI_MAXIMISED: add("maximised %d; ", e.a); break;
      case VUI_DARK: add("dark %d; ", e.a); break;
      case VUI_ACCENT: add("accent %x; ", (unsigned)e.a); break;
      case VUI_TEXT_SCALE: add("text size %g; ", e.x); break;
      default: break;
    }
  }
  return told;
}
static int is(const char *what) {
  if (!strcmp(all(), what)) return 1;
  printf("  told %s\n", told);
  return 0;
}

// A key by its scan code, as Windows sends it.
static void key(UINT m, WPARAM vk, int code, int again) {
  int up = m == WM_KEYUP || m == WM_SYSKEYUP;
  SendMessageW(hwnd, m, vk, 1 | (LPARAM)(code & 0xFF) << 16 | (code & 0x100 ? 1 << 24 : 0) |
                                (up ? (LPARAM)3 << 30 : again ? 1 << 30 : 0));
}
// What this thread takes for held: nobody else's keyboard state.
static void hold(int vk, int on) {
  BYTE keys[256];
  GetKeyboardState(keys);
  keys[vk] = on ? 0x80 : 0;
  if (vk == VK_LCONTROL) keys[VK_CONTROL] = keys[vk];
  SetKeyboardState(keys);
}
static void the_keys(void) {
  key(WM_KEYDOWN, 'W', 0x11, 0);
  key(WM_KEYDOWN, 'W', 0x11, 1);
  key(WM_KEYUP, 'W', 0x11, 0);
  key(WM_KEYUP, 'W', 0x11, 0); // told up already
  HOLDS(is("key 87 1 mods 0; key 87 2 mods 0; key 87 0 mods 0; "));
  key(WM_KEYDOWN, VK_LEFT, 0x14B, 0); // the arrow, and the number pad's 4 at the same place without E0
  key(WM_KEYDOWN, VK_NUMPAD4, 0x4B, 0);
  key(WM_KEYUP, VK_LEFT, 0x14B, 0);
  key(WM_KEYUP, VK_NUMPAD4, 0x4B, 0);
  HOLDS(is("key 263 1 mods 0; key 324 1 mods 0; key 263 0 mods 0; key 324 0 mods 0; "));
  SendMessageW(hwnd, WM_CHAR, 0xE5, 1);
  SendMessageW(hwnd, WM_CHAR, 0xD83D, 1);
  SendMessageW(hwnd, WM_CHAR, 0xDE00, 1);
  SendMessageW(hwnd, WM_CHAR, 13, 1);
  HOLDS(is("text e5; text 1f600; "));
  hold(VK_LCONTROL, 1);
  SendMessageW(hwnd, WM_CHAR, ' ', 1);
  hold(VK_LCONTROL, 0);
  HOLDS(is(""));
  key(WM_KEYDOWN, VK_PROCESSKEY, 0x1E, 0);
  key(WM_KEYUP, 'A', 0x1E, 0);
  HOLDS(is(""));
}

static void the_mouse(void) {
  LPARAM at = MAKELPARAM((int)(20 * w->scale), (int)(10 * w->scale));
  SendMessageW(hwnd, WM_MOUSEMOVE, 0, at);
  SendMessageW(hwnd, WM_MOUSEMOVE, 0, at); // Windows sends such ones
  HOLDS(is("move 20,10; "));
  for (int i = 0; i < 2; i++) {
    SendMessageW(hwnd, WM_LBUTTONDOWN, MK_LBUTTON, at);
    SendMessageW(hwnd, WM_LBUTTONUP, 0, at);
  }
  HOLDS(is("button 0 1 x1 at 20,10; button 0 0 x1 at 20,10; button 0 1 x2 at 20,10; button 0 0 x2 at 20,10; "));
  // The release went elsewhere: the next move tells.
  SendMessageW(hwnd, WM_RBUTTONDOWN, MK_RBUTTON, at);
  SendMessageW(hwnd, WM_MOUSEMOVE, 0, at);
  HOLDS(is("button 1 1 x1 at 20,10; button 1 0 x0 at 20,10; "));
  SendMessageW(hwnd, WM_MOUSEWHEEL, MAKEWPARAM(0, WHEEL_DELTA), 0);
  SendMessageW(hwnd, WM_MOUSEHWHEEL, MAKEWPARAM(0, WHEEL_DELTA), 0);
  SendMessageW(hwnd, WM_MOUSEWHEEL, MAKEWPARAM(MK_SHIFT, WHEEL_DELTA), 0);
  HOLDS(is("scroll 0,1; scroll -1,0; scroll 0,1; ")); // Shift is asked of the keyboard, where it is up
}

// A mouse that is read by itself, played.
static RAWINPUT read;
static UINT WINAPI play_input(HRAWINPUT which, UINT what, void *into, UINT *size, UINT header) {
  (void)which, (void)what, (void)header;
  memcpy(into, &read, sizeof read);
  return *size = sizeof read;
}
UINT(WINAPI *__imp_GetRawInputData)(HRAWINPUT, UINT, void *, UINT *, UINT) = play_input;
static vui_event stepped(USHORT flags, LONG x, LONG y) {
  read.header.dwType = RIM_TYPEMOUSE;
  read.data.mouse.usFlags = flags;
  read.data.mouse.lLastX = x;
  read.data.mouse.lLastY = y;
  SendMessageW(hwnd, WM_INPUT, RIM_INPUT, 0);
  vui_event e = vui_next_event();
  all();
  return e;
}
static int near_to(double a, double b) { return fabs(a - b) < 1e-6; }
static void the_locked_mouse(void) {
  w->locked = 1; // not by the system: the pointer is the user's
  vui_event e = stepped(MOUSE_MOVE_RELATIVE, 6, -3);
  HOLDS(e.kind == VUI_MOUSE_DELTA && near_to(e.x, 6 / w->scale) && e.z == 6 && e.w == -3);
  // One that tells places: its first says nothing of how far.
  HOLDS(stepped(MOUSE_MOVE_ABSOLUTE, 30000, 20000).kind == VUI_NONE);
  e = stepped(MOUSE_MOVE_ABSOLUTE, 30655, 19345);
  double wide = GetSystemMetrics(SM_CXSCREEN), high = GetSystemMetrics(SM_CYSCREEN);
  HOLDS(e.kind == VUI_MOUSE_DELTA && near_to(e.z, 655 * wide / 65535) && near_to(e.w, -655 * high / 65535));
  HOLDS(near_to(e.x, e.z / w->scale) && near_to(e.y, e.w / w->scale));
  HOLDS(stepped(MOUSE_MOVE_ABSOLUTE, 30655, 19345).kind == VUI_NONE);
  // Another one has a place of its own.
  read.header.hDevice = (HANDLE)1;
  HOLDS(stepped(MOUSE_MOVE_ABSOLUTE, 100, 100).kind == VUI_NONE);
  read.header.hDevice = NULL;
  w->locked = 0;
}

// The program closes a window while that one's menu is open: the others have the keyboard again.
static void the_menu(void) {
  vui_window *other = vui_window_open("", 0, 0, 100, 100, 1, 0);
  HWND its = vui_window_surface(other);
  SendMessageW(its, WM_SETFOCUS, 0, 0);
  HOLDS(vui_keyed() == other);
  SendMessageW(its, WM_ENTERMENULOOP, 0, 0);
  HOLDS(vui_keyed() == NULL);
  vui_window_close(other);
  HOLDS(vui_keyed() == NULL);
  SendMessageW(hwnd, WM_SETFOCUS, 0, 0);
  HOLDS(vui_keyed() == w);
  // One that ends as it should.
  SendMessageW(hwnd, WM_ENTERMENULOOP, 0, 0);
  SendMessageW(hwnd, WM_EXITMENULOOP, 0, 0);
  HOLDS(vui_keyed() == w);
  SendMessageW(hwnd, WM_KILLFOCUS, 0, 0);
  all();
}

static void run_posted(void) {
  for (MSG m; PeekMessageW(&m, hwnd, 0, 0, PM_REMOVE);) DispatchMessageW(&m);
}
// A touchpad's pinch is a wheel with a Control that nobody holds.
static void the_pinch(void) {
  POINT p = {(LONG)(20 * w->scale), (LONG)(10 * w->scale)};
  ClientToScreen(hwnd, &p);
  LPARAM at = MAKELPARAM(p.x, p.y);
  WPARAM larger = MAKEWPARAM(MK_CONTROL, WHEEL_DELTA), smaller = MAKEWPARAM(MK_CONTROL, -WHEEL_DELTA);
  SendMessageW(hwnd, WM_MOUSEWHEEL, larger, at);
  SendMessageW(hwnd, WM_MOUSEWHEEL, smaller, at);
  HOLDS(is("pinch 2 0.000 at 20,10; pinch 3 0.100 at 20,10; pinch 3 -0.091 at 20,10; "));
  // Nothing more comes: it is over, once.
  double since = vui_now();
  while (vui_win_of(w)->pinching && vui_now() - since < 5) {
    MsgWaitForMultipleObjects(0, NULL, FALSE, 100, QS_ALLINPUT);
    run_posted();
  }
  HOLDS(is("pinch 4 0.000 at 20,10; "));
  // Something else comes: it is over before that.
  SendMessageW(hwnd, WM_MOUSEWHEEL, larger, at);
  all();
  SendMessageW(hwnd, WM_MOUSEWHEEL, MAKEWPARAM(0, WHEEL_DELTA), at);
  HOLDS(is("pinch 4 0.000 at 20,10; scroll 0,1; "));
  // With the key held it is a wheel.
  hold(VK_LCONTROL, 1);
  SendMessageW(hwnd, WM_MOUSEWHEEL, larger, at);
  hold(VK_LCONTROL, 0);
  HOLDS(is("scroll 0,1; "));
}

// Windows is asked about a finger by its number. These answer in its place: a finger that Windows itself made up would
// reach whatever window is in front.
static POINTER_INPUT_TYPE played_type;
static POINTER_TOUCH_INFO played;
static BOOL WINAPI play_type(UINT32 id, POINTER_INPUT_TYPE *type) {
  *type = played_type;
  return id >= 7;
}
static BOOL WINAPI play_touch(UINT32 id, POINTER_TOUCH_INFO *t) {
  *t = played;
  return id >= 7;
}
BOOL (WINAPI *__imp_GetPointerType)(UINT32, POINTER_INPUT_TYPE *) = play_type;
BOOL (WINAPI *__imp_GetPointerTouchInfo)(UINT32, POINTER_TOUCH_INFO *) = play_touch;
static void finger(UINT m, int id, double x, double y, POINTER_FLAGS flags) {
  POINT p = {(LONG)lround(x * w->scale), (LONG)lround(y * w->scale)};
  ClientToScreen(hwnd, &p);
  played.pointerInfo.ptPixelLocation = p;
  played.pointerInfo.pointerFlags = flags;
  played.touchMask = TOUCH_MASK_CONTACTAREA;
  played.rcContact = (RECT){p.x, p.y, p.x + (LONG)lround(8 * w->scale), p.y + 1};
  SendMessageW(hwnd, m, MAKEWPARAM(id, 0), MAKELPARAM(p.x, p.y));
}
static void the_fingers(void) {
  played_type = PT_TOUCH;
  finger(WM_POINTERUPDATE, 7, 5, 5, POINTER_FLAG_INRANGE); // near, but not down
  finger(WM_POINTERDOWN, 7, 20, 10, POINTER_FLAG_INCONTACT);
  finger(WM_POINTERDOWN, 9, 40, 30, POINTER_FLAG_INCONTACT);
  finger(WM_POINTERUPDATE, 9, 41, 30, POINTER_FLAG_INCONTACT);
  finger(WM_POINTERUPDATE, 7, -20, 10, POINTER_FLAG_INCONTACT); // outside, and still the window's
  finger(WM_POINTERUP, 7, -20, 10, 0);
  finger(WM_POINTERUP, 9, 41, 30, POINTER_FLAG_CANCELED);
  HOLDS(is("finger 0 1 at 20,10 wide 8; finger 1 1 at 40,30 wide 8; finger 1 2 at 41,30 wide 8; "
           "finger 0 2 at -20,10 wide 8; finger 0 3 at -20,10 wide 8; finger 1 4 at 41,30 wide 8; "));
  // Another window took it.
  finger(WM_POINTERDOWN, 7, 20, 10, POINTER_FLAG_INCONTACT);
  finger(WM_POINTERCAPTURECHANGED, 7, 20, 10, POINTER_FLAG_INCONTACT);
  finger(WM_POINTERUP, 7, 20, 10, 0);
  HOLDS(is("finger 0 1 at 20,10 wide 8; finger 0 4 at 20,10 wide 8; "));
  // A pen is Windows' to make a mouse of.
  played_type = PT_PEN;
  finger(WM_POINTERDOWN, 7, 20, 10, POINTER_FLAG_INCONTACT);
  finger(WM_POINTERUP, 7, 20, 10, 0);
  HOLDS(!strstr(all(), "finger"));
}

static LRESULT part_under(double x, double y) {
  POINT p = {(LONG)(x * w->scale), (LONG)(y * w->scale)};
  ClientToScreen(hwnd, &p);
  return SendMessageW(hwnd, WM_NCHITTEST, 0, MAKELPARAM(p.x, p.y));
}
static void the_title_bar(void) {
  HOLDS(vui_window_has_title_bar(w));
  double buttons[12] = {200, 0, 30, 30, 230, 0, 30, 30, 260, 0, 30, 30}, caption[4] = {0, 0, 290, 30};
  vui_window_set_title_parts(w, buttons, caption, 1);
  HOLDS(!vui_window_has_title_bar(w));
  HOLDS(vui_window_width(w) == 300 && vui_window_height(w) == 200);
  RECT all_of_it;
  POINT content = {0, 0};
  GetWindowRect(hwnd, &all_of_it);
  ClientToScreen(hwnd, &content);
  HOLDS(content.y == all_of_it.top);
  HOLDS(part_under(100, 15) == HTCAPTION);
  HOLDS(part_under(215, 15) == HTMINBUTTON); // it lies over the caption
  HOLDS(part_under(245, 15) == HTMAXBUTTON);
  HOLDS(part_under(100, 60) == HTCLIENT);
  HOLDS(part_under(100, 1) == HTTOP);
  all();
  SendMessageW(hwnd, WM_NCMOUSEMOVE, HTCLOSE, 0);
  SendMessageW(hwnd, WM_NCLBUTTONDOWN, HTCLOSE, 0);
  SendMessageW(hwnd, WM_NCLBUTTONUP, HTCLOSE, 0);
  run_posted();
  all();
  HOLDS(!strncmp(told, "part 3 0; part 3 1; part 3 0; ", 30) && strstr(told, "close; "));
  // Let go of beside it: nothing.
  SendMessageW(hwnd, WM_NCMOUSEMOVE, HTCLOSE, 0);
  SendMessageW(hwnd, WM_NCLBUTTONDOWN, HTCLOSE, 0);
  SendMessageW(hwnd, WM_NCMOUSEMOVE, HTCAPTION, 0);
  run_posted();
  HOLDS(!strstr(all(), "close"));
}

static void the_size(void) {
  vui_window_set_size(w, 400, 250);
  HOLDS(is("size 400x250; "));
  RECT r;
  GetClientRect(hwnd, &r);
  HOLDS(r.right == lround(400 * w->scale) && r.bottom == lround(250 * w->scale));
  vui_window_set_min_size(w, 350, 220);
  vui_window_set_size(w, 100, 100);
  HOLDS(is("size 350x220; "));
  MINMAXINFO i = {0};
  SendMessageW(hwnd, WM_GETMINMAXINFO, 0, (LPARAM)&i);
  GetWindowRect(hwnd, &r);
  HOLDS(i.ptMinTrackSize.x == r.right - r.left && i.ptMinTrackSize.y == r.bottom - r.top);
  vui_window_set_position(w, 60, 70);
  HOLDS(is("place 60,70; "));
  HOLDS(vui_window_x(w) == 60 && vui_window_y(w) == 70);
  vui_window_set_min_size(w, 0, 0);
  vui_window_set_size(w, 300, 200);
  all();
}

// Maximised by the message alone: nothing is shown.
static void the_largest(void) {
  LPARAM as_it_is = MAKELPARAM(300, 200);
  SendMessageW(hwnd, WM_SIZE, SIZE_MAXIMIZED, as_it_is);
  HOLDS(is("maximised 1; "));
  vui_window_set_position(w, 80, 90);
  HOLDS(is("place 80,90 for now; "));
  SendMessageW(hwnd, WM_SIZE, SIZE_RESTORED, as_it_is);
  HOLDS(is("maximised 0; "));
  vui_window_set_position(w, 60, 70);
  HOLDS(is("place 60,70; "));
}

static void the_room(void) {
  vui_screen all_of_them[16];
  int32_t n = vui_screens(all_of_them, 16);
  HOLDS(n == GetSystemMetrics(SM_CMONITORS));
  RECT room;
  SystemParametersInfoW(SPI_GETWORKAREA, 0, &room, 0); // the main one's
  double main = GetDpiForSystem() / 96.0;
  vui_screen *s = &all_of_them[0];
  HOLDS(near_to(s->x, room.left / main) && near_to(s->y, room.top / main));
  HOLDS(near_to(s->width, (room.right - room.left) / main) && near_to(s->height, (room.bottom - room.top) / main));
  HOLDS(near_to(s->point, 1));
  HOLDS(vui_screens(NULL, 0) == n);

  // The frame, told before there is a window, is the one that windows get.
  double sides[4];
  vui_frame_around(0, sides);
  RECT outer, inner;
  POINT content = {0, 0};
  GetWindowRect(hwnd, &outer);
  GetClientRect(hwnd, &inner);
  ClientToScreen(hwnd, &content);
  // Its place is that of what is seen of it.
  HOLDS(fabs(sides[0] - (content.x / w->scale - vui_window_x(w))) < 1.01);
  HOLDS(near_to(sides[1], (content.y - outer.top) / w->scale));
  HOLDS(sides[2] == sides[0] && sides[3] == sides[0]);
  vui_frame_around(2, sides);
  HOLDS(sides[1] == 0 && sides[0] > 0);
}

static void the_text(void) {
  vui_window_set_text_input(w, 1, 10, 20, 1, 16, "ab\xc3\xa5 cd", 100, 103, 103);
  SendMessageW(hwnd, WM_CHAR, 'x', 1);
  HOLDS(is("commit x -1--1; "));
  hold(VK_LCONTROL, 1);
  key(WM_KEYDOWN, 'Z', 0x15, 0); // Z where a US keyboard has Y, as a German one
  hold(VK_LCONTROL, 0);
  key(WM_KEYUP, 'Z', 0x15, 0);
  all();
  char undo[32];
  snprintf(undo, sizeof undo, "edit %d; ", VUI_EDIT_UNDO);
  HOLDS(strstr(told, undo) != NULL);
  // Converting once more what was typed: the input method is given the text, and says which part.
  vui_window_set_text_input(w, 1, 10, 20, 1, 16, "ab\xc3\xa5 cd", 100, 103, 103);
  LRESULT room = SendMessageW(hwnd, WM_IME_REQUEST, IMR_RECONVERTSTRING, 0);
  HOLDS(room == (LRESULT)sizeof(RECONVERTSTRING) + 14);
  struct {
    RECONVERTSTRING is;
    wchar_t text[16];
  } r = {.is.dwSize = sizeof r};
  HOLDS(SendMessageW(hwnd, WM_IME_REQUEST, IMR_RECONVERTSTRING, (LPARAM)&r) == room);
  HOLDS(!wcscmp((const wchar_t *)((const char *)&r + r.is.dwStrOffset), L"ab\u00e5 cd"));
  HOLDS(r.is.dwStrLen == 6 && r.is.dwCompStrOffset == 6 && r.is.dwCompStrLen == 0);
  RECONVERTSTRING small = {.dwSize = sizeof small};
  HOLDS(SendMessageW(hwnd, WM_IME_REQUEST, IMR_RECONVERTSTRING, (LPARAM)&small) == 0);
  IMECHARPOSITION at = {.dwSize = sizeof at};
  POINT caret = {(LONG)lround(10 * w->scale), (LONG)lround(20 * w->scale)};
  ClientToScreen(hwnd, &caret);
  HOLDS(SendMessageW(hwnd, WM_IME_REQUEST, IMR_QUERYCHARPOSITION, (LPARAM)&at) == 1);
  HOLDS(at.pt.x == caret.x && at.pt.y == caret.y);
  // It ends in the middle.
  vui_told_mark(w, "ka", (vui_span){2, 2}, (vui_span){-1, -1}, (vui_span){-1, -1});
  SendMessageW(hwnd, WM_IME_ENDCOMPOSITION, 0, 0);
  HOLDS(is("compose ka; compose ; "));
  vui_window_set_text_input(w, 0, 0, 0, 0, 0, "", -1, 0, 0);
  SendMessageW(hwnd, WM_CHAR, 'x', 1);
  HOLDS(is("text 78; "));
}

// The user's settings, played: for this process a key of its own, gone with it, stands in their place.
static void set(HKEY at, const wchar_t *key, const wchar_t *name, DWORD value) {
  RegSetKeyValueW(at, key, name, REG_DWORD, &value, sizeof value);
}
static void the_wishes(void) {
  const wchar_t *apps = L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize";
  const wchar_t *dwm = L"Software\\Microsoft\\Windows\\DWM";
  wchar_t name[64];
  HKEY own;
  swprintf(name, 64, L"Software\\velvet test %lu", GetCurrentProcessId());
  if (RegCreateKeyExW(HKEY_CURRENT_USER, name, 0, NULL, 0, KEY_ALL_ACCESS, NULL, &own, NULL)) {
    printf("no key for the settings\n");
    wrong = 1;
    return;
  }
  RegOverridePredefKey(HKEY_CURRENT_USER, own);
  HOLDS(vui_dark() == 0 && vui_accent() == -1); // not set
  SendMessageW(hwnd, WM_SETTINGCHANGE, 0, 0);
  all();
  set(own, apps, L"AppsUseLightTheme", 0);
  set(own, dwm, L"AccentColor", 0xFFD47800);
  SendMessageW(hwnd, WM_SETTINGCHANGE, 0, (LPARAM)L"ImmersiveColorSet");
  HOLDS(is("dark 1; accent 78d4; "));
  set(own, dwm, L"AccentColor", 0xFF2311E8);
  SendMessageW(hwnd, WM_DWMCOLORIZATIONCOLORCHANGED, 0, 0);
  HOLDS(is("accent e81123; "));
  SendMessageW(hwnd, WM_SETTINGCHANGE, 0, 0); // the same again
  HOLDS(is(""));
  RegOverridePredefKey(HKEY_CURRENT_USER, NULL);
  RegDeleteTreeW(HKEY_CURRENT_USER, name);
  RegCloseKey(own);
  SendMessageW(hwnd, WM_SETTINGCHANGE, 0, 0);
  all();
}

// The size of text. Windows tells a change on a thread of its own: another thread plays it here, so the PC's setting stays.
static DWORD WINAPI windows_tells(void *times) {
  vui_win_text_size_told(*(double *)times);
  return 0;
}
static void elsewhere(double times) {
  HANDLE thread = CreateThread(NULL, 0, windows_tells, &times, 0, NULL);
  WaitForSingleObject(thread, INFINITE);
  CloseHandle(thread);
}
static void first_thread_hears(void) {
  for (MSG m; PeekMessageW(&m, vui_hub, VUI_WISHES, VUI_WISHES, PM_REMOVE);) DispatchMessageW(&m);
}
static void the_text_size(void) {
  double really = vui_text_scale();
  HOLDS(vui_win_text_size_known()); // Windows itself answered, and not with nonsense
  HOLDS(really >= 1 && really <= 2.25);
  all();
  double more = really == 1.5 ? 1.25 : 1.5;
  char says[32];
  snprintf(says, sizeof says, "text size %g; ", more);
  elsewhere(more);
  HOLDS(is("")); // no window is told from that thread
  first_thread_hears();
  HOLDS(vui_text_scale() == more);
  HOLDS(is(says));
  elsewhere(more); // the same again
  first_thread_hears();
  HOLDS(is(""));
  elsewhere(9); // held, as every system's
  first_thread_hears();
  HOLDS(is("text size 3.5; "));
  elsewhere(really);
  first_thread_hears();
  all();
}

// Only where nobody's clipboard is at stake: the window station of a service has one of its own.
static int alone(void) {
  USEROBJECTFLAGS f = {0};
  return GetUserObjectInformationW(GetProcessWindowStation(), UOI_FLAGS, &f, sizeof f, NULL) && !(f.dwFlags & WSF_VISIBLE);
}
// Another program that holds the clipboard open.
static HANDLE holds, let_go;
static DWORD WINAPI holder(void *context) {
  (void)context;
  HWND own = CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, NULL, NULL, NULL);
  HOLDS(OpenClipboard(own));
  SetEvent(holds);
  WaitForSingleObject(let_go, INFINITE);
  CloseClipboard();
  DestroyWindow(own);
  SetEvent(holds);
  return 0;
}
// Puts `n` times `c` there, as another program would.
static void copied(size_t n, wchar_t c) {
  HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, (n + 1) * sizeof c);
  wchar_t *s = GlobalLock(g);
  for (size_t i = 0; i < n; i++) s[i] = c;
  s[n] = 0;
  GlobalUnlock(g);
  HOLDS(OpenClipboard(vui_hub));
  EmptyClipboard();
  SetClipboardData(CF_UNICODETEXT, g);
  CloseClipboard();
}
// What the thread that asks hands over: native/common refuses what is too long as well, but only once it is there.
static WNDPROC hub_proc;
static int64_t handed;
static LRESULT CALLBACK watch(HWND h, UINT m, WPARAM wp, LPARAM lp) {
  if (m == VUI_CLIP) handed = lp ? (int64_t)strlen((const char *)lp) : -1;
  return CallWindowProcW(hub_proc, h, m, wp, lp);
}
static const struct {
  size_t n;
  wchar_t c;
  int64_t comes;
} LONG_ONES[] = {{VUI_PASTE_MOST, 'x', VUI_PASTE_MOST},
                 {VUI_PASTE_MOST + 1, 'x', -1},
                 {VUI_PASTE_MOST / 3, 0x20AC, VUI_PASTE_MOST / 3 * 3},
                 {VUI_PASTE_MOST / 3 + 1, 0x20AC, -1}};
static int one;
static int step;
static double began;
static int64_t changes;
static void turn(void *context) {
  (void)context;
  all();
  if (step == 0) {
    // A window that nobody sees gets its frame late, but gets it.
    began = vui_now();
    vui_window_request_frame(w);
    step = 1;
  } else if (step == 1 && strstr(told, "frame; ")) {
    HOLDS(vui_now() - began > 0.2 && vui_now() - began < 5);
    step = 3;
    if (alone()) {
      step = 2;
      changes = vui_test_clipboard_changes();
      vui_clipboard_set("a\nb\r\n\xf0\x9f\x98\x80");
      HOLDS(vui_test_clipboard_changes() > changes);
      HOLDS(OpenClipboard(NULL));
      const wchar_t *there = GlobalLock(GetClipboardData(CF_UNICODETEXT));
      HOLDS(there && !wcscmp(there, L"a\r\nb\r\n\xD83D\xDE00"));
      CloseClipboard();
      vui_window_ask_clipboard(w);
    }
  } else if (step == 2 && strstr(told, "clipboard")) {
    HOLDS(!strcmp(told, "clipboard a\nb\n\xf0\x9f\x98\x80; "));
    // An answer from before something else was copied: it isn't given.
    w->clip_asked = 1; // by itself, as one thread asks at a time
    vui_clip_told(_strdup("old"), (DWORD)changes);
    step = 4;
  } else if (step == 4 && strstr(told, "clipboard")) {
    HOLDS(!strcmp(told, "clipboard a\nb\n\xf0\x9f\x98\x80; "));
    // What can't be put there is ours for as long as we try, and no longer.
    holds = CreateEventW(NULL, FALSE, FALSE, NULL);
    let_go = CreateEventW(NULL, FALSE, FALSE, NULL);
    CloseHandle(CreateThread(NULL, 0, holder, NULL, 0, NULL));
    WaitForSingleObject(holds, 10000);
    vui_clipboard_set("mine");
    vui_window_ask_clipboard(w);
    step = 5;
  } else if (step == 5 && strstr(told, "clipboard")) {
    if (!strcmp(told, "clipboard mine; ")) {
      vui_window_ask_clipboard(w); // still trying: too_long ends it if that never does
    } else {
      HOLDS(!strcmp(told, "clipboard none; "));
      SetEvent(let_go);
      WaitForSingleObject(holds, 10000);
      vui_window_ask_clipboard(w);
      step = 6;
    }
  } else if (step == 6 && strstr(told, "clipboard")) {
    HOLDS(!strcmp(told, "clipboard a\nb\n\xf0\x9f\x98\x80; "));
    hub_proc = (WNDPROC)SetWindowLongPtrW(vui_hub, GWLP_WNDPROC, (LONG_PTR)watch);
    copied(LONG_ONES[0].n, LONG_ONES[0].c);
    vui_window_ask_clipboard(w);
    step = 7;
  } else if (step == 7 && strstr(told, "clipboard")) {
    HOLDS(handed == LONG_ONES[one].comes);
    HOLDS(!strcmp(told, "clipboard none; ") == (handed < 0));
    if (++one < 4) {
      copied(LONG_ONES[one].n, LONG_ONES[one].c);
      vui_window_ask_clipboard(w);
    } else {
      SetWindowLongPtrW(vui_hub, GWLP_WNDPROC, (LONG_PTR)hub_proc);
      step = 3;
    }
  }
  if (step == 3) vui_stop();
}
static void too_long(vui_window *x, int32_t n) {
  (void)x, (void)n;
  printf("no answer in step %d\n", step);
  wrong = 1;
  vui_stop();
}

// This program has no icon: the first one of a program is played, and Windows' own is the one that a program gets without.
// (Both are real ones: Windows makes no window class with another.)
static HICON icons[2];
static HICON WINAPI play_icon(HINSTANCE of, LPCWSTR name) {
  if (of && (of != GetModuleHandleW(NULL) || name != MAKEINTRESOURCEW(1))) return NULL;
  BYTE bits[32] = {0};
  HICON *icon = &icons[of ? 0 : 1];
  if (!*icon) *icon = CreateIcon(GetModuleHandleW(NULL), 16, 16, 1, 1, bits, bits);
  return *icon;
}
HICON(WINAPI *__imp_LoadIconW)(HINSTANCE, LPCWSTR) = play_icon;

int main(void) {
  HOLDS(vui_begin() == 0);
  w = vui_window_open("caf\xc3\xa9", 40, 50, 300, 200, 1, 0);
  if (!w) return printf("no window\n"), 1;
  hwnd = vui_window_surface(w);
  HOLDS(IsWindow(hwnd) && !IsWindowVisible(hwnd));
  HOLDS(icons[0] && GetClassLongPtrW(hwnd, GCLP_HICON) == (ULONG_PTR)icons[0]);
  wchar_t name[16];
  GetWindowTextW(hwnd, name, 16);
  HOLDS(!wcscmp(name, L"caf\u00e9"));
  HOLDS(is("size 300x200; "));
  HOLDS(vui_window_x(w) == 40 && vui_window_y(w) == 50);
  the_keys();
  the_mouse();
  the_locked_mouse();
  the_menu();
  the_pinch();
  the_fingers();
  the_size();
  the_largest();
  the_room();
  the_title_bar();
  the_text();
  the_wishes();
  the_text_size();
  vui_after(20, NULL, too_long, 0);
  vui_run(turn, NULL);
  vui_window_close(w);
  HOLDS(!IsWindow(hwnd));
  vui_end();
  return wrong;
}
