// A see-through window. Where it isn't solid the pointer belongs to what is behind it. An answer for each point
// (HTTRANSPARENT) loses another program's clicks, so all of the window lets the pointer through while that is over a hole.
#include "win.h"

// Seconds between two looks, while the pointer is over a hole: Windows tells us nothing of it then.
static const double AGAIN = 0.008;

// What began in the window stays its own until it is over. (Not any button: files dragged here from elsewhere hold one too.)
static int holds(vui_window *w) {
  int any = w->locked || w->resizing;
  for (int i = 0; i < VUI_MOUSE_BUTTONS; i++) any |= w->buttons[i];
  return any;
}
int vui_hole_at(vui_window *w, POINT at) {
  return (w->flags & VUI_WINDOW_CLEAR) && !holds(w) && !vui_solid_at(w, at.x / w->scale, at.y / w->scale);
}

static void again(vui_window *w, int32_t n) {
  (void)n;
  vui_win_of(w)->looking = 0;
  vui_holes(w);
}
void vui_holes(vui_window *w) {
  win_window *o = vui_win_of(w);
  if (!(w->flags & VUI_WINDOW_CLEAR)) return;
  POINT p;
  RECT r;
  GetClientRect(o->hwnd, &r);
  int through = w->visible && !w->minimised && GetCursorPos(&p) && ScreenToClient(o->hwnd, &p) && PtInRect(&r, p) &&
                vui_hole_at(w, p);
  if (through != o->through) {
    o->through = through;
    LONG_PTR ex = GetWindowLongPtrW(o->hwnd, GWL_EXSTYLE) & ~(LONG_PTR)WS_EX_TRANSPARENT;
    SetWindowLongPtrW(o->hwnd, GWL_EXSTYLE, through ? ex | WS_EX_TRANSPARENT : ex);
    if (through) vui_pointer_gone(w);
  }
  // Else its own messages say when to look: the pointer comes to a hole through them.
  if (!through || o->looking) return;
  o->looking = 1;
  vui_after(AGAIN, w, again, 0);
}

// What Windows calls a point of the desktop. The window has no frame, so its solid outermost points are the edges to
// resize it by.
LRESULT vui_clear_part(vui_window *w, LPARAM at) {
  HWND hwnd = vui_win_of(w)->hwnd;
  vui_holes(w);
  POINT p = {GET_X_LPARAM(at), GET_Y_LPARAM(at)};
  ScreenToClient(hwnd, &p);
  if (vui_hole_at(w, p)) return HTTRANSPARENT;
  if (w->full) return HTCLIENT;
  RECT r;
  GetClientRect(hwnd, &r);
  int edge = (int)(4 * w->scale);
  int across = p.x < edge ? HTLEFT : p.x >= r.right - edge ? HTRIGHT : 0;
  if (p.y < edge) return across == HTLEFT ? HTTOPLEFT : across ? HTTOPRIGHT : HTTOP;
  if (p.y >= r.bottom - edge) return across == HTLEFT ? HTBOTTOMLEFT : across ? HTBOTTOMRIGHT : HTBOTTOM;
  return across ? across : HTCLIENT;
}
