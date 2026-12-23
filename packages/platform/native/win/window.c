// Windows: an HWND of our class, whose messages become events. The GPU draws into the HWND itself.
#include "win.h"

#include <math.h>
#include <stdlib.h>
#include <dwmapi.h>

vui_window *vui_front;

vui_event vui_event_of(vui_window *w, int32_t kind) {
  vui_event e = {0};
  e.kind = kind;
  e.window = w;
  return e;
}

double vui_now(void) {
  LARGE_INTEGER now, second;
  QueryPerformanceCounter(&now);
  QueryPerformanceFrequency(&second);
  return (double)now.QuadPart / (double)second.QuadPart;
}

double vui_main_scale(void) { return GetDpiForSystem() / 96.0; }

static void size_of(vui_window *w, double *width, double *height) {
  RECT r;
  GetClientRect(w->hwnd, &r);
  *width = r.right / w->scale;
  *height = r.bottom / w->scale;
}

void vui_push_size(vui_window *w) {
  vui_event e = vui_event_of(w, VUI_RESIZE);
  size_of(w, &e.x, &e.y);
  e.z = w->scale;
  vui_push(e);
}

static LRESULT CALLBACK proc(HWND hwnd, UINT m, WPARAM wp, LPARAM lp) {
  vui_window *w = (vui_window *)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
  if (!w) {
    return DefWindowProcW(hwnd, m, wp, lp);
  }
  LRESULT result = 0;
  if (vui_input_message(w, m, wp, lp, &result)) {
    return result;
  }
  switch (m) {
    case WM_CLOSE:
      vui_push(vui_event_of(w, VUI_CLOSE)); // the program decides
      vui_wake(NULL);
      return 0;
    case WM_ERASEBKGND:
      return 1;
    case WM_PAINT:
      ValidateRect(hwnd, NULL); // what the GPU drew stays with the desktop
      return 0;
    case WM_NCCALCSIZE:
      if (wp && w->title_bar == 2) {
        // The content goes up to the window's top; the edges at its sides and below stay, to resize it by.
        RECT *r = &((NCCALCSIZE_PARAMS *)lp)->rgrc[0];
        LONG top = r->top;
        DefWindowProcW(hwnd, m, wp, lp);
        UINT dpi = GetDpiForWindow(hwnd);
        // Maximised, a window hangs over the display by its edge.
        r->top = top + (IsZoomed(hwnd) && !w->full ? GetSystemMetricsForDpi(SM_CYSIZEFRAME, dpi) +
                                                         GetSystemMetricsForDpi(SM_CXPADDEDBORDER, dpi)
                                                   : 0);
        return 0;
      }
      break;
    case WM_NCHITTEST:
      if (w->title_bar == 2 && !w->full && !IsZoomed(hwnd)) {
        RECT r;
        GetWindowRect(hwnd, &r);
        if (GET_Y_LPARAM(lp) >= r.top && GET_Y_LPARAM(lp) < r.top + (int)(4 * w->scale)) {
          return HTTOP;
        }
      }
      break;
    case WM_GETMINMAXINFO: {
      MINMAXINFO *i = (MINMAXINFO *)lp;
      RECT r = vui_outer(w, (int)lround(w->min_width * w->scale), (int)lround(w->min_height * w->scale));
      i->ptMinTrackSize = (POINT){r.right - r.left, r.bottom - r.top};
      i->ptMaxTrackSize = (POINT){32767, 32767};
      return 0;
    }
    case WM_SIZE:
      w->minimised = wp == SIZE_MINIMIZED;
      if (!w->minimised) {
        vui_push_size(w);
        // Windows shows the new size when this returns: draw it first.
        vui_turn_now();
      }
      return 0;
    case WM_WINDOWPOSCHANGING:
      return 0; // else Windows makes a small one as wide as its title bar's buttons need
    case WM_WINDOWPOSCHANGED:
      result = DefWindowProcW(hwnd, m, wp, lp); // sends WM_SIZE, in which the program may close it
      if (GetWindowLongPtrW(hwnd, GWLP_USERDATA)) {
        vui_moved(w);
        vui_settle(w);
      }
      return result;
    case WM_DPICHANGED: {
      w->scale = HIWORD(wp) / 96.0;
      const RECT *r = (const RECT *)lp;
      SetWindowPos(hwnd, NULL, r->left, r->top, r->right - r->left, r->bottom - r->top,
                   SWP_NOZORDER | SWP_NOACTIVATE);
      if (GetWindowLongPtrW(hwnd, GWLP_USERDATA)) {
        vui_push_size(w); // the pixels may be as many as before
        vui_turn_now();
      }
      return 0;
    }
    case WM_ENTERSIZEMOVE:
      w->resizing = 1;
      return 0;
    case WM_EXITSIZEMOVE:
      w->resizing = 0;
      // The press that dragged it was let go in Windows' own loop.
      vui_buttons_up(w, 0);
      vui_push_size(w);
      vui_wake(NULL);
      return 0;
    case WM_ENTERMENULOOP:
      vui_menu(1);
      return 0;
    case WM_EXITMENULOOP:
      vui_menu(-1);
      return 0;
    case WM_SYSCOMMAND:
      // Alt or F10 by itself opens a menu that isn't there, and the keyboard would be gone.
      if ((wp & 0xFFF0) == SC_KEYMENU && lp == 0) {
        return 0;
      }
      break;
  }
  return DefWindowProcW(hwnd, m, wp, lp);
}

// UTF-16 of `text`, for the caller to free.
static wchar_t *wide(const char *text) {
  int n = MultiByteToWideChar(CP_UTF8, 0, text, -1, NULL, 0);
  wchar_t *s = calloc((size_t)n + 1, sizeof *s);
  if (s) MultiByteToWideChar(CP_UTF8, 0, text, -1, s, n);
  return s;
}

vui_window *vui_window_open(const char *title, double x, double y, double width, double height,
                            int32_t title_bar) {
  static ATOM made;
  HINSTANCE us = GetModuleHandleW(NULL);
  if (!made) {
    WNDCLASSEXW c = {.cbSize = sizeof c, .lpfnWndProc = proc, .hInstance = us, .lpszClassName = L"velvet window",
                     .hIcon = LoadIconW(NULL, IDI_APPLICATION)};
    made = RegisterClassExW(&c);
  }
  vui_window *w = calloc(1, sizeof *w);
  if (!w) {
    return NULL;
  }
  w->title_bar = title_bar;
  w->ghost = vui_ghosts();
  w->cursor = "default";
  w->last_x = w->last_y = INT32_MIN;
  // On its display first: that one's scale tells how large it is.
  double main = vui_main_scale();
  int left = isnan(x) ? 0 : (int)lround(x * main), top = isnan(y) ? 0 : (int)lround(y * main);
  wchar_t *name = wide(title);
  // A ghost is no window of the taskbar's, should anything show it.
  w->hwnd = CreateWindowExW(w->ghost ? WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE : 0, L"velvet window", name ? name : L"",
                            WS_OVERLAPPEDWINDOW, left, top, 0, 0, NULL, NULL, us, NULL);
  free(name);
  if (!w->hwnd) {
    free(w);
    return NULL;
  }
  w->scale = GetDpiForWindow(w->hwnd) / 96.0;
  SetWindowLongPtrW(w->hwnd, GWLP_USERDATA, (LONG_PTR)w);
  RECT size = vui_outer(w, (int)lround(width * w->scale), (int)lround(height * w->scale));
  int wide_ = size.right - size.left, high = size.bottom - size.top;
  if (isnan(x) || isnan(y)) {
    MONITORINFO on = {.cbSize = sizeof on};
    GetMonitorInfoW(MonitorFromPoint((POINT){0, 0}, MONITOR_DEFAULTTOPRIMARY), &on);
    if (isnan(x)) left = (on.rcWork.left + on.rcWork.right - wide_) / 2;
    if (isnan(y)) top = (on.rcWork.top + on.rcWork.bottom - high) / 2;
  }
  // FRAMECHANGED: the title bar's place is asked for anew, now that `w` is there to answer.
  SetWindowPos(w->hwnd, NULL, left, top, wide_, high, SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
  w->next = vui_front;
  vui_front = w;
  vui_push_size(w);
  vui_pads_greet(w);
  RECT r;
  GetWindowRect(w->hwnd, &r);
  w->x = r.left;
  w->y = r.top;
  w->placed = 1; // its first place is no move
  return w;
}

void vui_window_close(vui_window *w) {
  vui_input_closed(w);
  vui_ghost_closed(w);
  for (vui_window **at = &vui_front; *at; at = &(*at)->next) {
    if (*at == w) {
      *at = w->next;
      break;
    }
  }
  SetWindowLongPtrW(w->hwnd, GWLP_USERDATA, 0); // it hears nothing of its own end
  DestroyWindow(w->hwnd);
  vui_forget(w);
  free(w);
}

void vui_window_set_title(vui_window *w, const char *title) {
  wchar_t *name = wide(title);
  if (name) SetWindowTextW(w->hwnd, name);
  free(name);
}

double vui_window_width(vui_window *w) {
  double width, height;
  size_of(w, &width, &height);
  return width;
}
double vui_window_height(vui_window *w) {
  double width, height;
  size_of(w, &width, &height);
  return height;
}
double vui_window_scale(vui_window *w) { return w->scale; }
void *vui_window_surface(vui_window *w) { return w->hwnd; }
int32_t vui_window_resizing(vui_window *w) { return w->resizing; }
