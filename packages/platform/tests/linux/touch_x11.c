// platform (internal): native/linux/x11_touch.c, told what an X server tells: Xvfb has no touch screen.
// linux.test.velt builds and runs it.
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "../../native/linux/x11_touch.c"

static char told[512];
static void note(const char *how, ...) {
  va_list a;
  va_start(a, how);
  vsnprintf(told + strlen(told), sizeof told - strlen(told), how, a);
  va_end(a);
}
static vui_window *const ONE = (vui_window *)told, *const TWO = (vui_window *)(told + 1);

// The bar: above 30.
int vui_bar_touch(vui_window *w, int32_t finger, int32_t what, double x, double y) {
  if (what == VUI_TOUCH_BEGIN && y >= 30) return 0;
  note("bar %d: %d is %d at %g,%g; ", w == TWO ? 2 : 1, finger, what, x, y);
  return 1;
}
void vui_told_touch(vui_window *w, int64_t id, int32_t what, double x, double y, double width, int32_t mods) {
  (void)width;
  note("in %d: %d is %d at %g,%g mods %d; ", w == TWO ? 2 : 1, (int)id, what, x, y, mods);
}
static int asked(Display *d, Window w, XIEventMask *m, int n) {
  (void)d;
  note("window %d:", (int)w);
  for (int i = 0; n == 1 && i < m->mask_len * 8; i++) if (XIMaskIsSet(m->mask, i)) note(" %d", i);
  note("; ");
  return 0;
}

static int wrong;
static void is(int line, const char *what) {
  if (strcmp(told, what)) wrong = 1, printf("line %d: told  %s\n          not  %s\n", line, told, what);
  told[0] = 0;
}
#define TOLD(what) is(__LINE__, what)
static void tell(vui_window *w, int id, int type, double x, double y) {
  XIDeviceEvent e = {.evtype = type, .detail = id, .event_x = x, .event_y = y, .root_x = x + 1000, .root_y = y + 500};
  vui_x11_touch(w, &e, 1);
}

int main(void) {
  // A server without touches keeps its mouse.
  vui_x11_touch_start(1, NULL);
  vui_x11_touch_opened(NULL, 7);
  TOLD("");
  vui_x11_touch_start(2, asked);
  vui_x11_touch_opened(NULL, 7);
  TOLD("window 7: 18 19 20; ");
  int x = 0, y = 0;
  if (vui_x11_touch_at(ONE, &x, &y)) note("a finger; ");
  // One in the content, one on the bar: each stays where it began. In points.
  tell(ONE, 40, XI_TouchBegin, 100, 80);
  tell(TWO, 41, XI_TouchBegin, 20, 10);
  tell(ONE, 40, XI_TouchUpdate, 100, 10);
  tell(TWO, 41, XI_TouchUpdate, 20, 90);
  if (!vui_x11_touch_at(TWO, &x, &y) || x != 1020 || y != 590) note("at %d,%d; ", x, y);
  tell(ONE, 40, XI_TouchEnd, 100, 10);
  tell(TWO, 41, XI_TouchEnd, 20, 90);
  TOLD("in 1: 40 is 1 at 50,40 mods 1; bar 2: 1 is 1 at 10,5; in 1: 40 is 2 at 50,5 mods 1; bar 2: 1 is 2 at 10,45; "
       "in 1: 40 is 3 at 50,5 mods 1; bar 2: 1 is 3 at 10,45; ");
  if (vui_x11_touch_at(ONE, &x, &y) || vui_x11_touch_at(TWO, &x, &y)) note("a finger; ");
  TOLD("");
  // Nobody's: it is up already, or its window closed.
  tell(ONE, 40, XI_TouchUpdate, 1, 90);
  TOLD("");
  tell(ONE, 42, XI_TouchBegin, 100, 80);
  told[0] = 0;
  vui_x11_touch_closed(ONE);
  tell(TWO, 42, XI_TouchUpdate, 100, 90);
  tell(TWO, 42, XI_TouchEnd, 100, 90);
  TOLD("");
  return wrong;
}
