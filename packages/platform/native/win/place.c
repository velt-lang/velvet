// A window's place, its size with the edges, and full screen. Places are pixels of the desktop that all displays
// share, divided by the main display's scale: displays with other scales leave no gaps then, and a place given comes
// back the same.
#include "win.h"

#include <dwmapi.h>
#include <math.h>

// How far the window goes on beyond what is seen of it: an edge that is there to be taken hold of.
static int unseen(HWND hwnd) {
  if (!(GetWindowLongW(hwnd, GWL_STYLE) & WS_THICKFRAME) || IsZoomed(hwnd)) return 0;
  RECT all, seen;
  GetWindowRect(hwnd, &all);
  if (SUCCEEDED(DwmGetWindowAttribute(hwnd, DWMWA_EXTENDED_FRAME_BOUNDS, &seen, sizeof seen)) && seen.left > all.left)
    return seen.left - all.left;
  // Before it was ever shown nobody has measured it: all of the edge but the line that is drawn.
  UINT dpi = GetDpiForWindow(hwnd);
  return GetSystemMetricsForDpi(SM_CXSIZEFRAME, dpi) + GetSystemMetricsForDpi(SM_CXPADDEDBORDER, dpi) - 1;
}

void vui_moved(vui_window *w) {
  HWND hwnd = vui_win_of(w)->hwnd;
  if (w->minimised || IsIconic(hwnd)) return; // Windows puts it far away
  RECT r;
  GetWindowRect(hwnd, &r);
  double main = vui_main_scale();
  vui_told_place(w, (r.left + unseen(hwnd)) / main, r.top / main);
}

void vui_place(vui_window *w, double x, double y) {
  HWND hwnd = vui_win_of(w)->hwnd;
  double main = vui_main_scale();
  SetWindowPos(hwnd, NULL, (int)lround(x * main) - unseen(hwnd), (int)lround(y * main), 0, 0,
               SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
}

RECT vui_outer(vui_window *w, double width, double height) {
  HWND hwnd = vui_win_of(w)->hwnd;
  RECT r = {0, 0, (LONG)lround(width * w->scale), (LONG)lround(height * w->scale)};
  AdjustWindowRectExForDpi(&r, (DWORD)GetWindowLongW(hwnd, GWL_STYLE), FALSE, (DWORD)GetWindowLongW(hwnd, GWL_EXSTYLE),
                           (UINT)lround(w->scale * 96));
  if (vui_no_bar(w)) r.top = 0; // see WM_NCCALCSIZE
  return r;
}

// Windows has no full screen of its own: it is a window without edges, as large as the display.
void vui_full(vui_window *w, int on) {
  win_window *o = vui_win_of(w);
  LONG_PTR style = GetWindowLongPtrW(o->hwnd, GWL_STYLE);
  vui_ours++;
  if (on) {
    o->before.length = sizeof o->before;
    GetWindowPlacement(o->hwnd, &o->before);
    MONITORINFO m = {.cbSize = sizeof m};
    GetMonitorInfoW(MonitorFromWindow(o->hwnd, MONITOR_DEFAULTTONEAREST), &m);
    const RECT *r = &m.rcMonitor;
    // Nor maximised any more: Windows would do nothing at the end for one that still is, and leave it as large as now.
    style &= ~(LONG_PTR)WS_MAXIMIZE;
    SetWindowLongPtrW(o->hwnd, GWL_STYLE, (style & ~(LONG_PTR)WS_OVERLAPPEDWINDOW) | WS_POPUP);
    SetWindowPos(o->hwnd, HWND_TOP, r->left, r->top, r->right - r->left, r->bottom - r->top,
                 SWP_FRAMECHANGED | SWP_NOACTIVATE);
  } else {
    SetWindowLongPtrW(o->hwnd, GWL_STYLE, (style & ~(LONG_PTR)WS_POPUP) | o->style);
    if (w->hide) o->before.showCmd = SW_HIDE; // `win_show` makes it maximised again
    else if (w->want_max != w->maximised) o->before.showCmd = w->want_max ? SW_SHOWMAXIMIZED : SW_SHOWNOACTIVATE;
    SetWindowPlacement(o->hwnd, &o->before);
    SetWindowPos(o->hwnd, NULL, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
  }
  vui_ours--;
  if (!on && !w->hide) vui_told_maximised(w, IsZoomed(o->hwnd)); // before the end is told: is its size its own?
  vui_told_full(w, on);
}

// How large a point is on a display, by Windows' own word (from 8.1 on).
static double scale_of(HMONITOR m) {
  typedef HRESULT(WINAPI * ask)(HMONITOR, int, UINT *, UINT *);
  static ask dpi_of;
  static int looked;
  if (!looked) {
    HMODULE lib = LoadLibraryW(L"shcore.dll");
    dpi_of = lib ? (ask)(void *)GetProcAddress(lib, "GetDpiForMonitor") : NULL;
    looked = 1;
  }
  UINT x = 0, y = 0;
  return dpi_of && SUCCEEDED(dpi_of(m, 0, &x, &y)) && x ? x / 96.0 : vui_main_scale();
}
typedef struct {
  vui_screen *all;
  int32_t most, count;
} found;
static BOOL CALLBACK one_screen(HMONITOR m, HDC dc, LPRECT r, LPARAM to) {
  (void)dc; (void)r;
  found *f = (found *)to;
  MONITORINFO i = {.cbSize = sizeof i};
  if (!GetMonitorInfoW(m, &i)) return TRUE;
  double main = vui_main_scale();
  vui_screen s = {i.rcWork.left / main, i.rcWork.top / main, (i.rcWork.right - i.rcWork.left) / main,
                  (i.rcWork.bottom - i.rcWork.top) / main, scale_of(m) / main};
  int32_t at = f->count++;
  if (i.dwFlags & MONITORINFOF_PRIMARY && at && f->most > 0) {
    // The main one is the first.
    if (at < f->most) f->all[at] = f->all[0];
    at = 0;
  }
  if (at < f->most) f->all[at] = s;
  return TRUE;
}
int32_t vui_win_screens(vui_screen *all, int32_t most) {
  found f = {.all = all, .most = most};
  EnumDisplayMonitors(NULL, NULL, one_screen, (LPARAM)&f);
  return f.count;
}

// What is seen of it: places are of that, too (`unseen`).
void vui_win_around(int32_t title_bar, double sides[4]) {
  double scale = vui_main_scale();
  UINT dpi = (UINT)lround(scale * 96);
  RECT r = {0};
  if (!AdjustWindowRectExForDpi(&r, WS_OVERLAPPEDWINDOW, FALSE, 0, dpi)) return;
  int hidden = GetSystemMetricsForDpi(SM_CXSIZEFRAME, dpi) + GetSystemMetricsForDpi(SM_CXPADDEDBORDER, dpi) - 1;
  sides[0] = (-r.left - hidden) / scale;
  sides[1] = title_bar ? 0 : -r.top / scale; // see WM_NCCALCSIZE
  sides[2] = (r.right - hidden) / scale;
  sides[3] = (r.bottom - hidden) / scale;
}

// WM_SIZE tells of it. In full screen the wish waits for its end, in the task bar for the way back.
void vui_win_maximise(vui_window *w, int on) {
  HWND hwnd = vui_win_of(w)->hwnd;
  if (w->full || w->changing) return;
  if (!IsIconic(hwnd)) {
    ShowWindow(hwnd, on ? SW_MAXIMIZE : SW_RESTORE);
    return;
  }
  WINDOWPLACEMENT p = {.length = sizeof p};
  GetWindowPlacement(hwnd, &p);
  p.flags = on ? WPF_RESTORETOMAXIMIZED : 0;
  p.showCmd = SW_SHOWMINNOACTIVE;
  SetWindowPlacement(hwnd, &p);
}
