// platform (internal): windows of native/win that a program minimises and brings back. They are shown, but on a desktop of
// this program's own, which is never the one on the screen. win.test.velt builds and runs it.
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "../../native/win/win.h"

static int wrong;
#define HOLDS(what) ((what) ? (void)0 : (void)(wrong = 1, printf("line %d: not %s\n", __LINE__, #what)))

static HWND of(vui_window *w) { return vui_win_of(w)->hwnd; }
// Its own part of it: IsWindowVisible is false for all windows of a desktop that nobody sees.
static int shown(vui_window *w) { return (GetWindowLongW(of(w), GWL_STYLE) & WS_VISIBLE) != 0; }
static RECT place(vui_window *w) {
  RECT r;
  GetWindowRect(of(w), &r);
  return r;
}
static int same(RECT a, RECT b) { return EqualRect(&a, &b); }
// What the windows' messages told since the last call: how many sizes and places.
static int changes(void) {
  int n = 0;
  for (vui_event e; (e = vui_next_event()).kind;) n += e.kind == VUI_RESIZE || e.kind == VUI_MOVE || e.kind == VUI_CLOSE;
  return n;
}

static void comes_and_goes(int flags) {
  vui_window *w = vui_window_open("away", 40, 50, 300, 200, 0, flags);
  vui_window_minimise(w); // hidden: nothing
  HOLDS(!IsIconic(of(w)) && !shown(w));
  vui_window_set_visible(w, 1);
  HOLDS(vui_window_visible(w));
  changes();
  RECT before = place(w);

  vui_window_minimise(w);
  HOLDS(IsIconic(of(w)) && shown(w) && !vui_window_visible(w));
  vui_window_minimise(w);
  HOLDS(!changes()); // where Windows keeps it is no place of its own
  vui_window_set_visible(w, 1);
  HOLDS(!IsIconic(of(w)) && vui_window_visible(w) && same(place(w), before) && !changes());

  vui_window_minimise(w);
  vui_window_focus(w);
  HOLDS(!IsIconic(of(w)) && vui_window_visible(w));

  // The user brings it back, by the task bar.
  vui_window_minimise(w);
  SendMessageW(of(w), WM_SYSCOMMAND, SC_RESTORE, 0);
  HOLDS(!IsIconic(of(w)) && vui_window_visible(w) && same(place(w), before));

  // Hidden while it is away, then shown: it is there again.
  vui_window_minimise(w);
  vui_window_set_visible(w, 0);
  HOLDS(!shown(w) && !vui_window_visible(w));
  vui_window_set_visible(w, 1);
  HOLDS(shown(w) && !IsIconic(of(w)) && vui_window_visible(w) && same(place(w), before));
  vui_window_close(w);
}

static void as_large_as_it_was(void) {
  vui_window *w = vui_window_open("large", 40, 50, 300, 200, 0, 0);
  vui_window_set_visible(w, 1);
  RECT small = place(w);
  ShowWindow(of(w), SW_MAXIMIZE);
  HOLDS(IsZoomed(of(w)));
  RECT large = place(w);
  changes();
  vui_window_minimise(w);
  HOLDS(IsIconic(of(w)));
  vui_window_set_visible(w, 1);
  HOLDS(IsZoomed(of(w)) && same(place(w), large) && !changes());
  ShowWindow(of(w), SW_RESTORE);
  HOLDS(same(place(w), small));

  vui_window_set_full_screen(w, 1);
  RECT all = place(w);
  HOLDS(w->full && !same(all, small));
  changes();
  vui_window_minimise(w);
  HOLDS(IsIconic(of(w)) && w->full);
  vui_window_set_visible(w, 1);
  HOLDS(w->full && same(place(w), all) && !changes());
  // Out of full screen while it is away: seen to once it is back.
  vui_window_minimise(w);
  vui_window_set_full_screen(w, 0);
  HOLDS(IsIconic(of(w)));
  vui_window_set_visible(w, 1);
  HOLDS(!w->full && vui_window_visible(w) && same(place(w), small));
  vui_window_close(w);
}

int main(void) {
  HDESK own = CreateDesktopW(L"velvet away", NULL, NULL, 0, GENERIC_ALL, NULL);
  if (!own || !SetThreadDesktop(own)) return printf("no desktop: %lu\n", GetLastError()), 1;
  HOLDS(vui_begin() == 0);
  comes_and_goes(0);
  comes_and_goes(VUI_WINDOW_CLEAR);
  as_large_as_it_was();
  vui_end();
  return wrong;
}
