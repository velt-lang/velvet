// Windows: a title bar the program draws. Windows is told which of its parts the pointer is on, and does the rest:
// it moves and maximises by the caption, and shows its choice of places over the maximise button.
#include "win.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

int32_t vui_draws_title_buttons(void) { return 0; }

int32_t vui_window_has_title_bar(vui_window *w) { return !vui_no_bar(w); }

int vui_no_bar(vui_window *w) { return w->title_bar == 2 || (w->title_bar == 1 && w->parted); }

void vui_window_set_title_parts(vui_window *w, const double *buttons, const double *captions, int32_t count) {
  if (w->title_bar != 1) return;
  double *kept = malloc(((size_t)count + 1) * 4 * sizeof *kept);
  if (!kept) return;
  memcpy(kept, captions, (size_t)count * 4 * sizeof *kept);
  free(w->captions);
  w->captions = kept;
  w->caption_count = count;
  memcpy(w->title_buttons, buttons, sizeof w->title_buttons);
  if (w->parted) return;
  double width = vui_window_width(w), height = vui_window_height(w);
  w->parted = 1;
  // The OS's bar goes, and the content stays as large as it was, but where the window's size is the display's.
  RECT r = vui_outer(w, (int)lround(width * w->scale), (int)lround(height * w->scale));
  int fixed = w->full || w->minimised || IsZoomed(w->hwnd);
  SetWindowPos(w->hwnd, NULL, 0, 0, r.right - r.left, r.bottom - r.top,
               SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED | (fixed ? SWP_NOSIZE : 0));
}

void vui_title_closed(vui_window *w) { free(w->captions); }

static int within(const double *r, double x, double y) {
  return r[2] > 0 && x >= r[0] && y >= r[1] && x < r[0] + r[2] && y < r[1] + r[3];
}

// What Windows calls the part at a point of the desktop; HTCLIENT: the program's own.
static int part_at(vui_window *w, LPARAM at) {
  static const int names[] = {HTMINBUTTON, HTMAXBUTTON, HTCLOSE};
  POINT p = {GET_X_LPARAM(at), GET_Y_LPARAM(at)};
  ScreenToClient(w->hwnd, &p);
  double x = p.x / w->scale, y = p.y / w->scale;
  for (int i = 0; i < 3; i++) {
    if (within(w->title_buttons + i * 4, x, y)) return names[i];
  }
  for (int i = 0; i < w->caption_count; i++) {
    if (within(w->captions + i * 4, x, y)) return HTCAPTION;
  }
  return HTCLIENT;
}

static int button_of(WPARAM part) {
  return part == HTMINBUTTON   ? VUI_BUTTON_MINIMISE
         : part == HTMAXBUTTON ? VUI_BUTTON_MAXIMISE
         : part == HTCLOSE     ? VUI_BUTTON_CLOSE
                               : VUI_BUTTON_NONE;
}

static void tell(vui_window *w, int over, int down) {
  if (w->title_over == over && w->title_down == down) return;
  w->title_over = over;
  w->title_down = down;
  vui_event e = vui_event_of(w, VUI_TITLE_PART);
  e.a = over;
  e.b = down;
  vui_push(e);
  vui_wake(NULL);
}

int vui_title_message(vui_window *w, UINT m, WPARAM wp, LPARAM lp, LRESULT *result) {
  if (m == WM_NCHITTEST && vui_no_bar(w) && !w->full) {
    *result = DefWindowProcW(w->hwnd, m, wp, lp);
    if (*result != HTCLIENT) return 1; // an edge
    RECT r;
    GetWindowRect(w->hwnd, &r);
    if (!IsZoomed(w->hwnd) && GET_Y_LPARAM(lp) < r.top + (int)(4 * w->scale)) *result = HTTOP;
    else if (w->parted) *result = part_at(w, lp);
    return 1;
  }
  if (!w->parted) return 0;
  int button = button_of(wp);
  *result = 0;
  switch (m) {
    case WM_NCMOUSEMOVE:
      if (button && !w->title_over) {
        TRACKMOUSEEVENT t = {.cbSize = sizeof t, .dwFlags = TME_LEAVE | TME_NONCLIENT, .hwndTrack = w->hwnd};
        if (!w->ghost) TrackMouseEvent(&t);
      }
      tell(w, button, button && button == w->title_over && w->title_down);
      return 0; // Windows' own choice of places comes by this message
    case WM_NCMOUSELEAVE:
      tell(w, VUI_BUTTON_NONE, 0);
      return 0;
    // Never Windows' own answer: it would draw a button of its own, in a loop of its own.
    case WM_NCLBUTTONDOWN:
    case WM_NCLBUTTONDBLCLK:
      if (!button) return 0;
      tell(w, button, 1);
      return 1;
    case WM_NCLBUTTONUP: {
      if (!button) return 0;
      int pressed = w->title_down && w->title_over == button;
      tell(w, button, 0);
      if (pressed) {
        PostMessageW(w->hwnd, WM_SYSCOMMAND,
                     button == VUI_BUTTON_MINIMISE ? SC_MINIMIZE
                     : button == VUI_BUTTON_CLOSE  ? SC_CLOSE
                     : IsZoomed(w->hwnd)           ? SC_RESTORE
                                                   : SC_MAXIMIZE,
                     0);
      }
      return 1;
    }
  }
  return 0;
}

void vui_title_sized(vui_window *w) {
  int now = IsZoomed(w->hwnd) && !w->full;
  if (now == w->maximised) return;
  w->maximised = now;
  vui_event e = vui_event_of(w, VUI_MAXIMISED);
  e.a = now;
  vui_push(e);
}
