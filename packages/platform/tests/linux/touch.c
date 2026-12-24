// platform (internal): native/linux/wayland_touch.c and bar.c, told what a compositor tells: no headless one has a touch
// screen. linux.test.velt builds and runs it.
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "../../native/linux/bar.c"
#include "../../native/linux/wayland_touch.c"

static char told[512];
static void note(const char *how, ...) {
  va_list a;
  va_start(a, how);
  vsnprintf(told + strlen(told), sizeof told - strlen(told), how, a);
  va_end(a);
}
static void dragged(vui_window *w) { (void)w; note("drag; "); }
static void maximised(vui_window *w, int on) { (void)w; note("maximise %d; ", on); }
static const linux_system system_of_it = {.windows = {.drag = dragged, .maximise = maximised}};
static double parts[1];
static vui_window window = {.on = &system_of_it.windows, .parts = parts};
static struct wl_surface *const HERE = (struct wl_surface *)&window;
static double clock_now = 5;

// The bar: above 30 its close button up to 40, then its caption.
int32_t vui_part_at(vui_window *w, double x, double y) { (void)w; return y >= 30 ? VUI_BUTTON_NONE : x < 40 ? VUI_BUTTON_CLOSE : VUI_CAPTION; }
vui_window *vui_wayland_window(struct wl_surface *s) { return s == HERE ? &window : NULL; }
int32_t vui_wayland_mods(void) { return 1; }
void vui_wayland_pressed(uint32_t serial) { note("serial %u; ", serial); }
double vui_now(void) { return clock_now; }
void vui_told_close(vui_window *w) { (void)w; note("close; "); }
vui_event vui_event_of(vui_window *w, int32_t kind) { return (vui_event){.kind = kind, .window = w}; }
static vui_window second = {.on = &system_of_it.windows, .parts = parts};
void vui_push(vui_event e) {
  if (e.kind == VUI_TITLE_PART) note("%sover %d %d; ", e.window == &second ? "second " : "", e.a, e.b);
}
void vui_wake(void *context) { (void)context; }
void vui_told_touch(vui_window *w, int64_t id, int32_t what, double x, double y, double width, int32_t mods) {
  static const char *const names[] = {"?", "begin", "move", "end", "cancel"};
  if (w == &window) note("%d %s %g,%g wide %g mods %d; ", (int)id, names[what], x, y, width, mods);
}

static int wrong;
static void is(int line, const char *what) {
  if (strcmp(told, what)) wrong = 1, printf("line %d: told  %s\n          not  %s\n", line, told, what);
  told[0] = 0;
}
#define TOLD(what) is(__LINE__, what)
#define F(n) wl_fixed_from_double(n)
static void on(int32_t id, double x, double y) { lands(NULL, NULL, 40 + (uint32_t)id, 0, HERE, id, F(x), F(y)); }
static void to(int32_t id, double x, double y) { moves(NULL, NULL, 0, id, F(x), F(y)); }
static void cancel_one(int32_t id) { int i = find(id); tell(i, VUI_TOUCH_CANCEL); fingers[i].w = NULL; }
static void off(int32_t id) { lifts(NULL, NULL, 0, 0, id); }

int main(void) {
  // In the content: as it is, each end where the finger was last.
  on(1, 50, 60);
  shape(NULL, NULL, 1, F(12), F(8));
  to(1, 51.5, 60);
  on(2, 70, 80);
  off(1);
  cancel(NULL, NULL);
  off(2);
  TOLD("serial 41; 1 begin 50,60 wide 0 mods 1; 1 move 51.5,60 wide 12 mods 1; serial 42; 2 begin 70,80 wide 0 mods 1; "
       "1 end 51.5,60 wide 12 mods 1; 2 cancel 70,80 wide 0 mods 1; ");
  // Somewhere else than in a window of ours.
  lands(NULL, NULL, 9, 0, NULL, 3, F(1), F(1));
  to(3, 2, 2);
  off(3);
  TOLD("");
  // The caption moves the window, once the finger moves; the program hears nothing of it.
  on(1, 100, 10);
  to(1, 101, 10);
  TOLD("serial 41; ");
  to(1, 110, 10);
  to(1, 120, 10);
  cancel(NULL, NULL);
  TOLD("drag; ");
  // Twice in a short time it makes the window large; not when it takes longer.
  clock_now = 20;
  on(1, 100, 10);
  off(1);
  clock_now += 0.2;
  on(1, 100, 10);
  off(1);
  TOLD("serial 41; serial 41; maximise 1; ");
  clock_now += 5;
  on(1, 100, 10);
  off(1);
  clock_now += 1;
  on(1, 100, 10);
  off(1);
  TOLD("serial 41; serial 41; ");
  // A button does what it is for, if the finger is still on it; and looks pressed.
  on(1, 10, 10);
  off(1);
  TOLD("serial 41; over 3 1; over 3 0; close; over 0 0; ");
  on(1, 10, 10);
  to(1, 60, 60);
  off(1);
  TOLD("serial 41; over 3 1; over 0 0; ");
  // Taken away, it did nothing. A finger in the content meanwhile is the program's.
  on(1, 10, 10);
  on(2, 50, 60);
  cancel(NULL, NULL);
  TOLD("serial 41; over 3 1; serial 42; 2 begin 50,60 wide 0 mods 1; over 0 0; 2 cancel 50,60 wide 0 mods 1; ");
  // Of two on the bar only the one that came first does something, wherever the other goes.
  on(1, 10, 10);
  on(2, 20, 10);
  to(2, 60, 60);
  to(2, 20, 10);
  off(2);
  on(2, 100, 10);
  to(2, 150, 10);
  cancel_one(2);
  TOLD("serial 41; over 3 1; serial 42; serial 42; ");
  off(1);
  TOLD("over 3 0; close; over 0 0; ");
  clock_now += 5;
  on(1, 100, 10);
  on(2, 10, 10);
  off(2);
  to(1, 110, 10);
  TOLD("serial 41; serial 42; drag; ");
  // It moves the window: a button it comes over is none of its business.
  to(1, 10, 10);
  off(1);
  TOLD("");
  // Nor does a finger while the mouse holds it.
  vui_bar_button(&window, 0, 1, 10, 10, 1);
  on(1, 20, 10);
  to(1, 60, 60);
  off(1);
  TOLD("over 3 1; serial 41; ");
  vui_bar_button(&window, 0, 0, 10, 10, 1);
  TOLD("over 3 0; close; ");
  vui_bar_left(&window);
  TOLD("over 0 0; ");
  // Nor the mouse while a finger does; beside the bar it is the program's.
  on(1, 10, 10);
  if (!vui_bar_pointer(&window, 100, 10) || vui_bar_pointer(&window, 60, 60)) note("pointer; ");
  if (!vui_bar_button(&window, 0, 1, 100, 10, 1)) note("button; ");
  vui_bar_button(&window, 0, 0, 10, 10, 1);
  vui_bar_left(&window);
  TOLD("serial 41; over 3 1; ");
  off(1);
  TOLD("over 3 0; close; over 0 0; ");
  // The mouse is over another window's button when a finger comes: that looks as if nobody were there.
  vui_bar_pointer(&second, 10, 10);
  on(1, 10, 10);
  vui_bar_pointer(&second, 20, 10);
  TOLD("second over 3 0; serial 41; second over 0 0; over 3 1; ");
  // The window closes under a finger that holds its bar: the next one can hold it.
  vui_wayland_touch_closed(&window);
  vui_bar_closed(&window);
  on(2, 10, 10);
  off(2);
  TOLD("serial 42; over 3 1; over 3 0; close; over 0 0; ");
  // The window closes under it.
  on(1, 50, 60);
  vui_wayland_touch_closed(&window);
  to(1, 51, 60);
  off(1);
  TOLD("serial 41; 1 begin 50,60 wide 0 mods 1; ");
  return wrong;
}
