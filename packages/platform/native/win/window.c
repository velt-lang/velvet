// Windows: an HWND of our class, whose messages are told to native/common. The GPU draws into the HWND itself.
#include "win.h"

#include <math.h>
#include <stdlib.h>

win_window *vui_win_of(vui_window *w) { return w->on == &vui_win ? w->own : NULL; }
vui_window *vui_win_from(HWND hwnd) { return (vui_window *)GetWindowLongPtrW(hwnd, GWLP_USERDATA); }

double vui_main_scale(void) { return GetDpiForSystem() / 96.0; }

wchar_t *vui_wide(const char *text) {
  int n = MultiByteToWideChar(CP_UTF8, 0, text, -1, NULL, 0);
  wchar_t *s = calloc((size_t)n + 1, sizeof *s);
  MultiByteToWideChar(CP_UTF8, 0, text, -1, s, n);
  return s;
}
char *vui_narrow(const wchar_t *text, int n) {
  int m = n ? WideCharToMultiByte(CP_UTF8, 0, text, n, NULL, 0, NULL, NULL) : 0;
  char *s = calloc((size_t)m + 1, 1);
  if (m) WideCharToMultiByte(CP_UTF8, 0, text, n, s, m, NULL, NULL);
  return s;
}

static void sized(vui_window *w, HWND hwnd) {
  RECT r;
  GetClientRect(hwnd, &r);
  vui_told_size(w, r.right / w->scale, r.bottom / w->scale, w->scale);
  // Windows shows the new size when we return: draw it first.
  if (!vui_ours && vui_win_from(hwnd) && !w->resizing) vui_turn_now();
}

static LRESULT CALLBACK proc(HWND hwnd, UINT m, WPARAM wp, LPARAM lp) {
  vui_window *w = vui_win_from(hwnd);
  if (!w) return DefWindowProcW(hwnd, m, wp, lp);
  LRESULT result = 0;
  if (m == WM_GETOBJECT && uia_message(w, hwnd, wp, lp, &result)) return result;
  if (m == WM_NCHITTEST && (w->flags & VUI_WINDOW_CLEAR)) return vui_clear_part(w, lp);
  if (vui_title_message(w, m, wp, lp, &result) || vui_text_message(w, m, wp, lp, &result) ||
      vui_input_message(w, m, wp, lp, &result) || vui_touch_message(w, m, wp))
    return result;
  switch (m) {
    case WM_CLOSE:
      vui_told_close(w); // the program decides
      return 0;
    case WM_ERASEBKGND:
      return 1;
    case WM_PAINT:
      ValidateRect(hwnd, NULL); // what the GPU drew stays with the desktop
      return 0;
    case WM_NCCALCSIZE:
      if (wp && vui_no_bar(w)) {
        // The content goes up to the window's top; the edges at its sides and below stay, to resize it by.
        RECT *r = &((NCCALCSIZE_PARAMS *)lp)->rgrc[0];
        LONG top = r->top;
        DefWindowProcW(hwnd, m, wp, lp);
        UINT dpi = GetDpiForWindow(hwnd);
        // Maximised, a window hangs over the display by its edge.
        int over = IsZoomed(hwnd) && (GetWindowLongW(hwnd, GWL_STYLE) & WS_THICKFRAME);
        r->top = top + (over ? GetSystemMetricsForDpi(SM_CYSIZEFRAME, dpi) + GetSystemMetricsForDpi(SM_CXPADDEDBORDER, dpi)
                             : 0);
        return 0;
      }
      break;
    case WM_GETMINMAXINFO: {
      MINMAXINFO *i = (MINMAXINFO *)lp;
      RECT r = vui_outer(w, w->min_width, w->min_height);
      i->ptMinTrackSize = (POINT){r.right - r.left, r.bottom - r.top};
      i->ptMaxTrackSize = (POINT){32767, 32767};
      MONITORINFO on = {.cbSize = sizeof on};
      if ((w->flags & VUI_WINDOW_CLEAR) && GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &on)) {
        // Maximised, one without a frame would cover the task bar.
        const RECT *room = &on.rcWork;
        i->ptMaxPosition = (POINT){room->left - on.rcMonitor.left, room->top - on.rcMonitor.top};
        i->ptMaxSize = (POINT){room->right - room->left, room->bottom - room->top};
      }
      return 0;
    }
    case WM_SIZE:
      if (wp == SIZE_MINIMIZED) {
        vui_told_minimised(w, 1);
        return 0;
      }
      // (Full screen is no change of it, though Windows says so.)
      if (!w->full && !w->changing) vui_told_maximised(w, wp == SIZE_MAXIMIZED);
      sized(w, hwnd);
      if (vui_win_from(hwnd) && w->minimised) vui_told_minimised(w, 0);
      return 0;
    case WM_WINDOWPOSCHANGING:
      return 0; // else Windows makes a small one as wide as its title bar's buttons need
    case WM_WINDOWPOSCHANGED:
      result = DefWindowProcW(hwnd, m, wp, lp); // sends WM_SIZE, in which the program may close it
      if (vui_win_from(hwnd)) vui_moved(w);
      return result;
    case WM_DPICHANGED: {
      w->scale = HIWORD(wp) / 96.0;
      const RECT *r = (const RECT *)lp;
      SetWindowPos(hwnd, NULL, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
      if (!vui_win_from(hwnd)) return 0;
      vui_told_size_again(w); // the pixels may be as many as before
      vui_turn_now();
      return 0;
    }
    case WM_DISPLAYCHANGE:
      vui_screens_changed();
      break;
    case WM_SETTINGCHANGE:
    case WM_SYSCOLORCHANGE:
    case WM_DWMCOLORIZATIONCOLORCHANGED:
      vui_told_wishes();
      break;
    case WM_ENTERSIZEMOVE:
      w->resizing = 1;
      vui_windows_loop(1);
      return 0;
    case WM_EXITSIZEMOVE:
      vui_windows_loop(0);
      w->resizing = 0;
      vui_let_go(w); // the press that dragged it was let go in Windows' own loop
      vui_told_size_again(w);
      return 0;
    case WM_ENTERMENULOOP:
      vui_windows_loop(1);
      vui_win_of(w)->menu = 1;
      vui_menu(1);
      return 0;
    case WM_EXITMENULOOP:
      vui_windows_loop(0);
      vui_win_of(w)->menu = 0;
      vui_menu(0);
      return 0;
    case WM_SYSCOMMAND:
      // Alt or F10 by itself opens a menu that isn't there, and the keyboard would be gone.
      if ((wp & 0xFFF0) == SC_KEYMENU && lp == 0) return 0;
      break;
  }
  return DefWindowProcW(hwnd, m, wp, lp);
}

static int win_open(vui_window *w) {
  static ATOM made;
  HINSTANCE us = GetModuleHandleW(NULL);
  if (!made) {
    // The program's own, which a package has as its first (scripts/package/pe.pl).
    HICON icon = LoadIconW(us, MAKEINTRESOURCEW(1));
    WNDCLASSEXW c = {.cbSize = sizeof c, .lpfnWndProc = proc, .hInstance = us, .lpszClassName = L"velvet window",
                     .hIcon = icon ? icon : LoadIconW(NULL, IDI_APPLICATION)};
    made = RegisterClassExW(&c);
  }
  // On its display first: that one's scale tells how large it is.
  double main = vui_main_scale();
  int left = isnan(w->x) ? 0 : (int)lround(w->x * main), top = isnan(w->y) ? 0 : (int)lround(w->y * main);
  wchar_t *name = vui_wide(w->title);
  // Without a frame Windows draws no shadow. Without a bitmap of its own what is behind shows; a layered one can let the
  // pointer through (clear.c).
  int clear = w->wanted & VUI_WINDOW_CLEAR;
  DWORD style = clear ? WS_POPUP | WS_SYSMENU | WS_MINIMIZEBOX : WS_OVERLAPPEDWINDOW;
  DWORD more = (clear ? WS_EX_NOREDIRECTIONBITMAP | WS_EX_LAYERED : 0) |
               (w->wanted & VUI_WINDOW_ON_TOP ? WS_EX_TOPMOST : 0);
  HWND hwnd = CreateWindowExW(more, L"velvet window", name, style, left, top, 0, 0, NULL, NULL, us, NULL);
  free(name);
  if (hwnd && clear) SetLayeredWindowAttributes(hwnd, 0, 255, LWA_ALPHA); // until then a layered one isn't shown
  win_window *o = hwnd ? calloc(1, sizeof *o) : NULL;
  if (!o) {
    if (hwnd) DestroyWindow(hwnd);
    return 0;
  }
  o->hwnd = hwnd;
  o->style = style;
  o->last_x = o->last_y = INT32_MIN;
  o->again.from = -1;
  w->own = o;
  w->flags = w->wanted;
  w->scale = GetDpiForWindow(hwnd) / 96.0;
  RECT size = vui_outer(w, w->width, w->height);
  int width = size.right - size.left, height = size.bottom - size.top;
  MONITORINFO on = {.cbSize = sizeof on};
  GetMonitorInfoW(MonitorFromPoint((POINT){0, 0}, MONITOR_DEFAULTTOPRIMARY), &on);
  if (isnan(w->x)) w->x = (on.rcWork.left + on.rcWork.right - width) / 2 / main;
  if (isnan(w->y)) w->y = (on.rcWork.top + on.rcWork.bottom - height) / 2 / main;
  // It hears of its messages once it is where it belongs: its first size and place are no change.
  vui_place(w, w->x, w->y);
  SetWindowPos(hwnd, NULL, 0, 0, width, height, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
  SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)w);
  vui_ours++;
  // FRAMECHANGED: the title bar's place is asked for anew, now that `w` is there to answer.
  SetWindowPos(hwnd, NULL, 0, 0, width, height, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
  vui_ours--;
  vui_text(w);
  RECT r;
  GetClientRect(hwnd, &r);
  w->width = r.right / w->scale;
  w->height = r.bottom / w->scale;
  return 1;
}
static void win_close(vui_window *w) {
  win_window *o = w->own;
  vui_no_files(o);
  vui_choose_closed(o);
  SetWindowLongPtrW(o->hwnd, GWLP_USERDATA, 0); // it hears nothing of its own end
  if (o->menu) {
    // Nor of its menu's: the other windows would wait for that for ever.
    w->key = 0;
    vui_menu(0);
  }
  DestroyWindow(o->hwnd);
  w->own = NULL;
  free(o);
}

static void win_show(vui_window *w, int visible) {
  win_window *o = w->own;
  vui_ours++;
  // Without the keyboard, and as large as it was: SHOWNOACTIVATE would make a maximised one small again.
  // (Windows has no way to show one maximised for the first time that leaves the keyboard where it is.)
  int other = !w->full && !IsIconic(o->hwnd) && !!w->want_max != !!IsZoomed(o->hwnd);
  if (visible && IsIconic(o->hwnd) && w->want_max != w->maximised) vui_win_maximise(w, w->want_max);
  int as_is = IsIconic(o->hwnd) ? SW_SHOWNOACTIVATE : SW_SHOWNA;
  ShowWindow(o->hwnd, !visible ? SW_HIDE : !other ? as_is : w->want_max ? SW_SHOWMAXIMIZED : SW_SHOWNOACTIVATE);
  if (visible) SetWindowPos(o->hwnd, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
  vui_ours--;
  if (visible && o->asking) vui_frame_ask(w);
  vui_holes(w);
}
// Windows lets only the app in front, or one it just started, do this; else the taskbar's button blinks.
static void win_focus(vui_window *w) { SetForegroundWindow(vui_win_of(w)->hwnd); }
// As its own button: the keyboard goes to the next window. WM_SIZE tells of it.
static void win_minimise(vui_window *w) { ShowWindow(vui_win_of(w)->hwnd, SW_MINIMIZE); }
static void win_title(vui_window *w) {
  wchar_t *name = vui_wide(w->title);
  SetWindowTextW(vui_win_of(w)->hwnd, name);
  free(name);
}
static void win_size(vui_window *w, double width, double height) {
  HWND hwnd = vui_win_of(w)->hwnd;
  if (w->full || IsZoomed(hwnd)) return; // its size is the display's
  RECT r = vui_outer(w, width, height);
  vui_ours++;
  SetWindowPos(hwnd, NULL, 0, 0, r.right - r.left, r.bottom - r.top, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
  vui_ours--;
}
static void win_limits(vui_window *w) { (void)w; } // WM_GETMINMAXINFO asks for them
static void win_drag(vui_window *w) {
  // Posted: Windows keeps the thread in a loop of its own until the button is up, and this is a turn.
  ReleaseCapture();
  PostMessageW(vui_win_of(w)->hwnd, WM_SYSCOMMAND, SC_MOVE | HTCAPTION, 0);
}
static int win_top(vui_window *w, int on) {
  HWND hwnd = vui_win_of(w)->hwnd;
  SetWindowPos(hwnd, on ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
  return (GetWindowLongW(hwnd, GWL_EXSTYLE) & WS_EX_TOPMOST) != 0;
}
static void *win_surface(vui_window *w) { return vui_win_of(w)->hwnd; }
static int win_has_bar(vui_window *w) { return !vui_no_bar(w); }

const vui_system vui_win = {.open = win_open, .close = win_close, .show = win_show, .focus = win_focus,
                            .minimise = win_minimise, .title = win_title, .size = win_size, .limits = win_limits,
                            .maximise = vui_win_maximise, .screens = vui_win_screens, .around = vui_win_around,
                            .place = vui_place,
                            .full = vui_full, .drag = win_drag, .cursor = vui_cursor, .frame = vui_frame_ask,
                            .lock = vui_lock, .surface = win_surface, .has_bar = win_has_bar, .parts = vui_parts,
                            .top = win_top, .solid = vui_holes, .files = vui_files,
                            .text = vui_text, .set_clipboard = vui_clip_set, .ask_clipboard = vui_clip_ask,
                            .choose = vui_choose, .choose_front = vui_choose_front};
