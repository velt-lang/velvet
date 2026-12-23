// platform (internal): a see-through window of native/win, and files dropped on it. The window is never shown: it is only told
// that it is, where the pointer is comes from here, and the files from an object of ours. win.test.velt builds and runs it.
#define COBJMACROS
#define CINTERFACE
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "../../native/win/win.h"
#include <ole2.h>
#include <shellapi.h>
#include <shlobj.h>

static int wrong;
#define HOLDS(what) ((what) ? (void)0 : (void)(wrong = 1, printf("line %d: not %s\n", __LINE__, #what)))

static vui_window *w;
static HWND hwnd;
static char told[2048];
static int is(const char *what) {
  told[0] = 0;
  for (vui_event e; (e = vui_next_event()).kind;) {
    size_t n = strlen(told), room = sizeof told - n;
    if (e.kind == VUI_MOUSE_MOVE) snprintf(told + n, room, "move %g,%g; ", e.x, e.y);
    if (e.kind == VUI_MOUSE_LEAVE) snprintf(told + n, room, "leave; ");
    if (e.kind == VUI_MOUSE_BUTTON) snprintf(told + n, room, "button %d at %g,%g; ", e.b, e.x, e.y);
    if (e.kind == VUI_SCROLL) snprintf(told + n, room, "scroll; ");
    if (e.kind == VUI_DROP) snprintf(told + n, room, "drop %d at %g,%g %s; ", e.b, e.x, e.y, e.text ? e.text : "-");
  }
  if (!strcmp(told, what)) return 1;
  printf("  told %s\n", told);
  return 0;
}

// The pointer, played: a place in the content, in points.
static POINT pointer;
static BOOL WINAPI play_pointer(LPPOINT at) { return *at = pointer, TRUE; }
BOOL(WINAPI *__imp_GetCursorPos)(LPPOINT) = play_pointer;
static LPARAM point(double x, double y) { return MAKELPARAM((int)lround(x * w->scale), (int)lround(y * w->scale)); }
static POINT on_desktop(double x, double y) {
  POINT p = {(int)lround(x * w->scale), (int)lround(y * w->scale)};
  ClientToScreen(hwnd, &p);
  return p;
}
static LRESULT hit(double x, double y) {
  pointer = on_desktop(x, y);
  return SendMessageW(hwnd, WM_NCHITTEST, 0, MAKELPARAM(pointer.x, pointer.y));
}
static int through(void) { return (GetWindowLongW(hwnd, GWL_EXSTYLE) & WS_EX_TRANSPARENT) != 0; }
// Until the window took the pointer again, which it has to find out by itself.
static int comes_back(void) {
  for (double end = vui_now() + 10; through() && vui_now() < end;) vui_run_due();
  return !through();
}

static void the_window(void) {
  LONG style = GetWindowLongW(hwnd, GWL_STYLE), more = GetWindowLongW(hwnd, GWL_EXSTYLE);
  HOLDS(vui_window_flags(w) == (VUI_WINDOW_CLEAR | VUI_WINDOW_ON_TOP));
  HOLDS((more & WS_EX_NOREDIRECTIONBITMAP) && (more & WS_EX_LAYERED) && (more & WS_EX_TOPMOST));
  HOLDS(!(more & (WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE)));                 // it is in the task bar
  HOLDS(!(style & (WS_CAPTION | WS_THICKFRAME)) && (style & WS_MINIMIZEBOX)); // no frame, and no shadow with it
  RECT r;
  GetClientRect(hwnd, &r);
  HOLDS(r.right == lround(300 * w->scale) && r.bottom == lround(200 * w->scale));
  HOLDS(vui_window_set_on_top(w, 0) == 0 && !(GetWindowLongW(hwnd, GWL_EXSTYLE) & WS_EX_TOPMOST));
  HOLDS(vui_window_set_on_top(w, 1) == 1 && (GetWindowLongW(hwnd, GWL_EXSTYLE) & WS_EX_TOPMOST));
  vui_window *plain = vui_window_open("", 0, 0, 100, 100, 0, VUI_WINDOW_CLEAR);
  HOLDS(vui_window_flags(plain) == 0); // one with a title bar can't be
  HOLDS(!(GetWindowLongW(vui_window_surface(plain), GWL_EXSTYLE) & (WS_EX_LAYERED | WS_EX_NOREDIRECTIONBITMAP)));
  vui_window_close(plain);
  // All of it is solid at first, and its outermost points are there to resize it by.
  HOLDS(hit(150, 100) == HTCLIENT && hit(1, 100) == HTLEFT && hit(299, 100) == HTRIGHT);
  HOLDS(hit(1, 1) == HTTOPLEFT && hit(150, 1) == HTTOP && hit(299, 1) == HTTOPRIGHT);
  HOLDS(hit(1, 199) == HTBOTTOMLEFT && hit(150, 199) == HTBOTTOM && hit(299, 199) == HTBOTTOMRIGHT);
  w->full = 1; // not by the system
  HOLDS(hit(1, 1) == HTCLIENT);
  w->full = 0;
}

static const double PART[4] = {100, 50, 100, 100};
static void the_holes(void) {
  vui_window_set_solid(w, PART, 1);
  HOLDS(hit(150, 100) == HTCLIENT && !through());
  SendMessageW(hwnd, WM_MOUSEMOVE, 0, point(150, 100));
  HOLDS(is("move 150,100; "));
  // Over a hole it is behind's, and the program hears that it left, once.
  HOLDS(hit(50, 50) == HTTRANSPARENT && through());
  HOLDS(hit(1, 1) == HTTRANSPARENT);
  SendMessageW(hwnd, WM_MOUSELEAVE, 0, 0);
  HOLDS(is("leave; "));
  pointer = on_desktop(150, 100); // no message tells of this
  HOLDS(comes_back());
  HOLDS(!vui_win_of(w)->looking); // and it looks no more
  // A press stays the window's until it is let go.
  SendMessageW(hwnd, WM_LBUTTONDOWN, MK_LBUTTON, point(150, 100));
  HOLDS(hit(50, 50) == HTCLIENT && !through());
  SendMessageW(hwnd, WM_MOUSEMOVE, MK_LBUTTON, point(50, 50));
  SendMessageW(hwnd, WM_LBUTTONUP, 0, point(50, 50));
  HOLDS(through());
  HOLDS(is("button 1 at 150,100; move 50,50; button 0 at 50,50; leave; "));
  // The shape changes under a pointer that is still.
  vui_window_set_solid(w, NULL, -1);
  HOLDS(!through());
  vui_window_set_solid(w, NULL, 0);
  HOLDS(through());
  w->locked = 1; // not by the system
  HOLDS(comes_back());
  w->locked = 0;
  vui_window_set_solid(w, PART, 1);
  HOLDS(through());
  // Outside of it, or hidden, it is no longer looked after.
  pointer = on_desktop(400, 50);
  HOLDS(comes_back());
  HOLDS(hit(50, 50) == HTTRANSPARENT);
  w->visible = 0;
  HOLDS(comes_back());
  w->visible = 1;
  // A wheel, which Windows may send to who has the keyboard.
  POINT hole = on_desktop(50, 50), part = on_desktop(150, 100);
  SendMessageW(hwnd, WM_MOUSEWHEEL, MAKEWPARAM(0, WHEEL_DELTA), MAKELPARAM(hole.x, hole.y));
  HOLDS(is(""));
  SendMessageW(hwnd, WM_MOUSEWHEEL, MAKEWPARAM(0, WHEEL_DELTA), MAKELPARAM(part.x, part.y));
  HOLDS(is("scroll; "));
}

// What another program drags: `dragged`, or no files.
static const wchar_t *dragged;
static size_t dragged_size;
static HRESULT STDMETHODCALLTYPE has(IDataObject *d, FORMATETC *f) {
  (void)d;
  return dragged && f->cfFormat == CF_HDROP ? S_OK : DV_E_FORMATETC;
}
static HRESULT STDMETHODCALLTYPE get(IDataObject *d, FORMATETC *f, STGMEDIUM *m) {
  if (has(d, f) != S_OK) return DV_E_FORMATETC;
  *m = (STGMEDIUM){.tymed = TYMED_HGLOBAL, .hGlobal = GlobalAlloc(GHND, sizeof(DROPFILES) + dragged_size)};
  DROPFILES *files = GlobalLock(m->hGlobal);
  *files = (DROPFILES){.pFiles = sizeof *files, .fWide = TRUE};
  memcpy(files + 1, dragged, dragged_size);
  GlobalUnlock(m->hGlobal);
  return S_OK;
}
static IDataObjectVtbl gives = {.QueryGetData = has, .GetData = get};
static IDataObject object = {&gives};

static DWORD effect;
static POINTL at(double x, double y) {
  pointer = on_desktop(x, y);
  effect = DROPEFFECT_COPY | DROPEFFECT_MOVE;
  return (POINTL){pointer.x, pointer.y};
}
static void the_files(void) {
  HOLDS(!vui_win_of(w)->target);
  vui_window_take_files(w, 1);
  IDropTarget *t = vui_win_of(w)->target;
  HOLDS(t && RegisterDragDrop(hwnd, t) == DRAGDROP_E_ALREADYREGISTERED);
  if (!t) return;
  static const wchar_t TWO[] = L"C:\\caf\u00e9\\a b.png\0C:\\\xD83D.png\0D:\\\u65e5\u672c.txt\0";
  dragged = TWO;
  dragged_size = sizeof TWO;
  IDropTarget_DragEnter(t, &object, MK_LBUTTON, at(150, 100), &effect);
  HOLDS(effect == DROPEFFECT_COPY);
  IDropTarget_DragOver(t, MK_LBUTTON, at(150, 100), &effect);
  HOLDS(is("drop 1 at 150,100 -; ")); // held still
  // A hole is behind's, though the button is down: it was not pressed here.
  IDropTarget_DragOver(t, MK_LBUTTON, at(50, 50), &effect);
  HOLDS(effect == DROPEFFECT_NONE && through());
  HOLDS(is("drop 2 at 150,100 -; "));
  IDropTarget_DragLeave(t);
  HOLDS(is(""));
  IDropTarget_DragEnter(t, &object, MK_LBUTTON, at(150, 100), &effect);
  HOLDS(!through());
  IDropTarget_DragLeave(t);
  HOLDS(is("drop 1 at 150,100 -; drop 2 at 150,100 -; "));
  IDropTarget_DragEnter(t, &object, MK_LBUTTON, at(150, 100), &effect);
  IDropTarget_Drop(t, &object, 0, at(160, 100), &effect);
  HOLDS(effect == DROPEFFECT_COPY);
  HOLDS(is("drop 1 at 150,100 -; drop 3 at 160,100 C:\\caf\xc3\xa9\\a b.png\nD:\\\xe6\x97\xa5\xe6\x9c\xac.txt\n; "));
  // Who would have them moved would delete them.
  POINTL there = at(150, 100);
  effect = DROPEFFECT_MOVE;
  IDropTarget_DragEnter(t, &object, MK_LBUTTON, there, &effect);
  HOLDS(effect == DROPEFFECT_NONE);
  dragged = NULL; // a piece of text
  IDropTarget_DragEnter(t, &object, MK_LBUTTON, at(150, 100), &effect);
  HOLDS(effect == DROPEFFECT_NONE);
  IDropTarget_Drop(t, &object, 0, at(150, 100), &effect);
  HOLDS(effect == DROPEFFECT_NONE);
  HOLDS(is(""));
  // Another program may hold on to it while the window goes.
  dragged = TWO;
  IDropTarget_AddRef(t);
  vui_window_take_files(w, 0);
  HOLDS(!vui_win_of(w)->target && RevokeDragDrop(hwnd) == DRAGDROP_E_NOTREGISTERED);
  IDropTarget_DragEnter(t, &object, MK_LBUTTON, at(150, 100), &effect);
  HOLDS(effect == DROPEFFECT_NONE);
  HOLDS(IDropTarget_Release(t) == 0);
  vui_window_take_files(w, 1);
  t = vui_win_of(w)->target;
  IDropTarget_AddRef(t);
  vui_window_close(w);
  IDropTarget_DragEnter(t, &object, MK_LBUTTON, there, &effect);
  HOLDS(effect == DROPEFFECT_NONE);
  HOLDS(IDropTarget_Release(t) == 0); // Windows let go of it before the window went
  HOLDS(!IsWindow(hwnd));
}

int main(void) {
  HOLDS(vui_begin() == 0);
  w = vui_window_open("", 40, 50, 300, 200, 2, VUI_WINDOW_CLEAR | VUI_WINDOW_ON_TOP);
  if (!w) return printf("no window\n"), 1;
  hwnd = vui_window_surface(w);
  w->visible = 1; // it is never shown
  is("");
  the_window();
  is("");
  the_holes();
  the_files();
  vui_end();
  return wrong;
}
