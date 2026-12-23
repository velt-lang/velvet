// platform (internal): native/linux/x11_text.c when the input method goes and another comes, on an X server of the test's
// own. Xlib's own stands for both. linux.test.velt builds and runs it with the rest of native/common and native/linux.
#define _GNU_SOURCE
#include "../../native/linux/x11_text.c"

#include "server.h"

int main(void) {
  start_xvfb();
  setenv("XMODIFIERS", "@im=none", 1);
  vui_begin();
  vui_window *w = vui_window_open("one", 0, 0, 200, 100, 0, 0), *other = vui_window_open("two", 0, 0, 200, 100, 0, 0);
  if (!w || !other) return puts("no window"), 1;
  vui_told_keyboard(w, 1);
  vui_window_set_text_input(w, 1, 30, 10, 1, 12, "", 0, 0, 0);
  vui_window_set_text_input(other, 1, 50, 20, 1, 12, "", 0, 0, 0);
  HOLDS(of(w)->context && of(w)->on && of(other)->context);
  method_gone(method, NULL, NULL);
  HOLDS(!of(w)->context && !of(w)->on && of(w)->window);
  method_came(display, NULL, NULL);
  // The window with the keyboard has it at once, the other one when it gets the keyboard.
  HOLDS(of(w)->context && of(w)->on);
  HOLDS(!(style & (XIMPreeditCallbacks | XIMPreeditNothing)) || (of(w)->at.x == 30 && of(w)->at.y == 22));
  HOLDS(!of(other)->context);
  vui_x11_text_focus(other, 1);
  HOLDS(of(other)->context && of(other)->on);

  // A key that no input method made and that is none.
  char text[16] = "";
  XKeyEvent none = {.type = KeyPress, .send_event = True, .display = display, .window = of(w)->window};
  HOLDS(vui_x11_text_typed(w, &none, text, sizeof text) == 2 && !text[0]);
  vui_window_close(other);
  vui_window_close(w);
  vui_end();
  return wrong;
}
