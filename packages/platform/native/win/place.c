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
    SetWindowLongPtrW(o->hwnd, GWL_STYLE, (style & ~(LONG_PTR)WS_OVERLAPPEDWINDOW) | WS_POPUP);
    SetWindowPos(o->hwnd, HWND_TOP, r->left, r->top, r->right - r->left, r->bottom - r->top,
                 SWP_FRAMECHANGED | SWP_NOACTIVATE);
  } else {
    SetWindowLongPtrW(o->hwnd, GWL_STYLE, (style & ~(LONG_PTR)WS_POPUP) | WS_OVERLAPPEDWINDOW);
    if (w->hide) o->before.showCmd = SW_HIDE;
    SetWindowPlacement(o->hwnd, &o->before);
    SetWindowPos(o->hwnd, NULL, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
  }
  vui_ours--;
  vui_told_full(w, on);
}
