// Gamepads, not yet (epic E14, task 4: evdev): there are none.
#include "linux.h"

void vui_pads_start(void) {}
void vui_pads_greet(vui_window *w) { (void)w; }
void vui_pads_tell(void) {}
void vui_pads_silent(void) {}
void vui_pads_stop(void) {}
int32_t vui_pad_connected(int32_t pad) { (void)pad; return 0; }
const char *vui_pad_name(int32_t pad) { (void)pad; return ""; }
double vui_pad_value(int32_t pad, int32_t which) { (void)pad; (void)which; return 0; }
int32_t vui_pad_down(int32_t pad, int32_t button) { (void)pad; (void)button; return 0; }
int32_t vui_pad_rumble(int32_t pad, double strong, double weak, double seconds) {
  (void)pad; (void)strong; (void)weak; (void)seconds;
  return 0;
}
int32_t vui_test_pad(void) { return -1; }
void vui_test_pad_set(int32_t pad, int32_t which, double value) { (void)pad; (void)which; (void)value; }
void vui_test_pad_leave(int32_t pad) { (void)pad; }
