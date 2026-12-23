// A title bar the program draws. Windows is told which of its parts the pointer is on, and does the rest: it moves and
// maximises by the caption, and shows its choice of places over the maximise button.
#include "win.h"

int vui_no_bar(vui_window *w) { return w->title_bar == 2 || (w->title_bar == 1 && w->parts); }

void vui_parts(vui_window *w) {
  win_window *o = vui_win_of(w);
  if (w->title_bar != 1 || o->bare) return;
  o->bare = 1;
  // The OS's bar goes, and the content stays as large as it was, but where the window's size is the display's.
  RECT r = vui_outer(w, w->width, w->height);
  int fixed = w->full || w->minimised || IsZoomed(o->hwnd);
  vui_ours++;
  SetWindowPos(o->hwnd, NULL, 0, 0, r.right - r.left, r.bottom - r.top,
               SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED | (fixed ? SWP_NOSIZE : 0));
  vui_ours--;
}

// What Windows calls the part at a point of the desktop; HTCLIENT: the program's own.
static int part_at(vui_window *w, LPARAM at) {
  POINT p = {GET_X_LPARAM(at), GET_Y_LPARAM(at)};
  ScreenToClient(vui_win_of(w)->hwnd, &p);
  switch (vui_part_at(w, p.x / w->scale, p.y / w->scale)) {
    case VUI_BUTTON_MINIMISE: return HTMINBUTTON;
    case VUI_BUTTON_MAXIMISE: return HTMAXBUTTON;
    case VUI_BUTTON_CLOSE: return HTCLOSE;
    case VUI_CAPTION: return HTCAPTION;
    default: return HTCLIENT;
  }
}
static int button_of(WPARAM part) {
  return part == HTMINBUTTON   ? VUI_BUTTON_MINIMISE
         : part == HTMAXBUTTON ? VUI_BUTTON_MAXIMISE
         : part == HTCLOSE     ? VUI_BUTTON_CLOSE
                               : VUI_BUTTON_NONE;
}

static void tell(vui_window *w, int over, int down) {
  win_window *o = vui_win_of(w);
  if (o->over == over && o->down == down) return;
  o->over = over;
  o->down = down;
  vui_event e = vui_event_of(w, VUI_TITLE_PART);
  e.a = over;
  e.b = down;
  vui_push(e);
  vui_wake(NULL);
}

int vui_title_message(vui_window *w, UINT m, WPARAM wp, LPARAM lp, LRESULT *result) {
  win_window *o = vui_win_of(w);
  if (m == WM_NCHITTEST && vui_no_bar(w) && !w->full) {
    *result = DefWindowProcW(o->hwnd, m, wp, lp);
    if (*result != HTCLIENT) return 1; // an edge
    RECT r;
    GetWindowRect(o->hwnd, &r);
    if (!IsZoomed(o->hwnd) && GET_Y_LPARAM(lp) < r.top + (int)(4 * w->scale)) *result = HTTOP;
    else if (o->bare) *result = part_at(w, lp);
    return 1;
  }
  if (!o->bare) return 0;
  int button = button_of(wp);
  *result = 0;
  switch (m) {
    case WM_NCMOUSEMOVE:
      if (button && !o->over) {
        TRACKMOUSEEVENT t = {.cbSize = sizeof t, .dwFlags = TME_LEAVE | TME_NONCLIENT, .hwndTrack = o->hwnd};
        TrackMouseEvent(&t);
      }
      tell(w, button, button && button == o->over && o->down);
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
      int pressed = o->down && o->over == button;
      tell(w, button, 0);
      if (!pressed) return 1;
      if (button == VUI_BUTTON_CLOSE) PostMessageW(o->hwnd, WM_CLOSE, 0, 0); // SC_CLOSE is nothing to a hidden window
      WPARAM does = button == VUI_BUTTON_MINIMISE ? SC_MINIMIZE : IsZoomed(o->hwnd) ? SC_RESTORE : SC_MAXIMIZE;
      if (button != VUI_BUTTON_CLOSE) PostMessageW(o->hwnd, WM_SYSCOMMAND, does, 0);
      return 1;
    }
  }
  return 0;
}
