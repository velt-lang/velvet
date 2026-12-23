// platform (internal): native/linux/wayland_pinch.c, told what a compositor tells: no headless one has a trackpad.
// linux.test.velt builds and runs it.
#include <math.h>
#include <stdio.h>

#include "../../native/linux/wayland_pinch.c"

static vui_window window = {.pointer_x = 30, .pointer_y = 40};
static struct wl_surface *const HERE = (struct wl_surface *)&window;
static int open = 1, wrong, told;
static vui_event last;
vui_window *vui_wayland_window(struct wl_surface *s) { return open && s == HERE ? &window : NULL; }
int32_t vui_wayland_mods(void) { return 2; }
double vui_now(void) { return 7; }
void vui_told_pinch(vui_window *w, vui_event e) {
  told += w == &window;
  last = e;
}
#define HOLDS(what) ((what) ? (void)0 : (void)(wrong = 1, printf("line %d: not %s\n", __LINE__, #what)))
static void to(double scale) { moved(NULL, NULL, 0, 5, 5, wl_fixed_from_double(scale), 9); }

int main(void) {
  began(NULL, NULL, 1, 0, HERE, 2);
  HOLDS(told == 1 && last.b == VUI_PHASE_BEGIN && last.x == 0 && last.c == 2 && last.z == 7);
  HOLDS(last.at_x == 30 && last.at_y == 40);
  // Each since the last one, while the compositor counts from the beginning.
  to(1.5);
  HOLDS(told == 2 && last.b == VUI_PHASE_MOVE && fabs(last.x - 0.5) < 0.001);
  to(1.5);
  HOLDS(told == 2); // turned only
  to(0.75);
  HOLDS(told == 3 && fabs(last.x + 0.5) < 0.001);
  to(0);
  HOLDS(told == 3);
  ended(NULL, NULL, 2, 0, 0);
  HOLDS(told == 4 && last.b == VUI_PHASE_END && last.x == 0);
  to(3);
  HOLDS(told == 4);
  // Cancelled: back to what it was.
  began(NULL, NULL, 3, 0, HERE, 2);
  to(2);
  ended(NULL, NULL, 4, 0, 1);
  HOLDS(told == 7 && last.b == VUI_PHASE_END && last.x == -0.5);
  // The window closes meanwhile.
  began(NULL, NULL, 5, 0, HERE, 2);
  open = 0;
  to(2);
  ended(NULL, NULL, 6, 0, 0);
  HOLDS(told == 8);
  return wrong;
}
