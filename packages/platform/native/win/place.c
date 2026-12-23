// A window's place, size limits, visibility, focus and full screen. Places are pixels of the desktop that all
// displays share, divided by the main display's scale: displays with other scales leave no gaps then, and a
// place given comes back the same.
#include "win.h"

#include <math.h>

double vui_window_x(vui_window *w) {
  RECT r;
  GetWindowRect(w->hwnd, &r);
  return r.left / vui_main_scale();
}
double vui_window_y(vui_window *w) {
  RECT r;
  GetWindowRect(w->hwnd, &r);
  return r.top / vui_main_scale();
}

void vui_moved(vui_window *w) {
  RECT r;
  GetWindowRect(w->hwnd, &r);
  // Minimised, Windows puts it far away.
  if (!w->placed || w->minimised || IsIconic(w->hwnd) || (r.left == w->x && r.top == w->y)) {
    return;
  }
  w->x = r.left;
  w->y = r.top;
  vui_event e = vui_event_of(w, VUI_MOVE);
  e.x = vui_window_x(w);
  e.y = vui_window_y(w);
  vui_push(e);
  vui_wake(NULL);
}

void vui_window_set_position(vui_window *w, double x, double y) {
  double main = vui_main_scale();
  SetWindowPos(w->hwnd, NULL, (int)lround(x * main), (int)lround(y * main), 0, 0,
               SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
}

RECT vui_outer(vui_window *w, int width, int height) {
  RECT r = {0, 0, width, height};
  AdjustWindowRectExForDpi(&r, (DWORD)GetWindowLongW(w->hwnd, GWL_STYLE), FALSE,
                           (DWORD)GetWindowLongW(w->hwnd, GWL_EXSTYLE), (UINT)lround(w->scale * 96));
  if (vui_no_bar(w)) {
    r.top = 0; // see WM_NCCALCSIZE
  }
  return r;
}

void vui_window_set_size(vui_window *w, double width, double height) {
  RECT r = vui_outer(w, (int)lround(fmax(width, w->min_width) * w->scale),
                     (int)lround(fmax(height, w->min_height) * w->scale));
  SetWindowPos(w->hwnd, NULL, 0, 0, r.right - r.left, r.bottom - r.top,
               SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
}

void vui_window_set_min_size(vui_window *w, double width, double height) {
  w->min_width = width;
  w->min_height = height;
  double now_width = vui_window_width(w), now_height = vui_window_height(w);
  if (now_width < width || now_height < height) {
    vui_window_set_size(w, now_width, now_height);
  }
}

int vui_on_screen(vui_window *w) { return w->shown && !w->minimised; }
int32_t vui_window_visible(vui_window *w) { return vui_on_screen(w); }

static void to_front(vui_window *w) {
  for (vui_window **at = &vui_front; *at; at = &(*at)->next) {
    if (*at == w) {
      *at = w->next;
      w->next = vui_front;
      vui_front = w;
      return;
    }
  }
}

void vui_window_set_visible(vui_window *w, int32_t visible) {
  w->shown = visible;
  if (visible) {
    to_front(w);
  } else if (w->full) {
    // It comes back as a window.
    w->want_full = 0;
    vui_settle(w);
  }
  if (!w->ghost) {
    ShowWindow(w->hwnd, visible ? SW_SHOWNOACTIVATE : SW_HIDE);
    if (visible) {
      SetWindowPos(w->hwnd, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    }
  }
  vui_settle(w);
}

void vui_window_focus(vui_window *w) {
  vui_window_set_visible(w, 1);
  w->asked++;
  if (w->ghost) {
    vui_ghost_focus(w);
    return;
  }
  if (IsIconic(w->hwnd)) {
    ShowWindow(w->hwnd, SW_RESTORE);
  }
  // Windows lets only the app in front, or one it just started, do this; else the taskbar's button blinks.
  SetForegroundWindow(w->hwnd);
}

// Windows has no full screen of its own: it is a window without edges, as large as the display.
static void go(vui_window *w, int on) {
  w->full = on;
  w->changes++;
  if (!w->ghost) {
    LONG_PTR style = GetWindowLongPtrW(w->hwnd, GWL_STYLE);
    if (on) {
      w->before.length = sizeof w->before;
      GetWindowPlacement(w->hwnd, &w->before);
      MONITORINFO m = {.cbSize = sizeof m};
      GetMonitorInfoW(MonitorFromWindow(w->hwnd, MONITOR_DEFAULTTONEAREST), &m);
      SetWindowLongPtrW(w->hwnd, GWL_STYLE, (style & ~(LONG_PTR)WS_OVERLAPPEDWINDOW) | WS_POPUP);
      SetWindowPos(w->hwnd, HWND_TOP, m.rcMonitor.left, m.rcMonitor.top, m.rcMonitor.right - m.rcMonitor.left,
                   m.rcMonitor.bottom - m.rcMonitor.top, SWP_FRAMECHANGED | SWP_NOACTIVATE);
    } else {
      SetWindowLongPtrW(w->hwnd, GWL_STYLE, (style & ~(LONG_PTR)WS_POPUP) | WS_OVERLAPPEDWINDOW);
      if (!w->shown) w->before.showCmd = SW_HIDE;
      SetWindowPlacement(w->hwnd, &w->before);
      SetWindowPos(w->hwnd, NULL, 0, 0, 0, 0,
                   SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    }
  }
  vui_event e = vui_event_of(w, VUI_FULL_SCREEN);
  e.a = on;
  vui_push(e);
  vui_wake(NULL);
}

void vui_settle(vui_window *w) {
  static int busy; // what `go` does to the window comes back here
  if (!busy && w->want_full != w->full && (vui_on_screen(w) || !w->want_full)) {
    busy = 1;
    go(w, w->want_full);
    busy = 0;
  }
}
void vui_window_set_full_screen(vui_window *w, int32_t on) {
  w->want_full = !!on;
  vui_settle(w);
}

void vui_window_drag(vui_window *w) {
  if (!w->buttons[0]) {
    return;
  }
  if (w->ghost) {
    w->dragged++;
    return;
  }
  // Posted: Windows keeps the thread in a loop of its own until the button is up, and this is a turn.
  ReleaseCapture();
  PostMessageW(w->hwnd, WM_SYSCOMMAND, SC_MOVE | HTCAPTION, 0);
}

// As high as Windows' own would be; 0 while the window has that one, above the content.
double vui_window_title_bar_height(vui_window *w) {
  if (!w->parted) {
    return 0;
  }
  UINT dpi = GetDpiForWindow(w->hwnd);
  return (GetSystemMetricsForDpi(SM_CYCAPTION, dpi) + GetSystemMetricsForDpi(SM_CYSIZEFRAME, dpi) +
          GetSystemMetricsForDpi(SM_CXPADDEDBORDER, dpi)) /
         w->scale;
}
