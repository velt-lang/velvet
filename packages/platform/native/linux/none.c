// What isn't there yet (epic E14): Wayland and X11, and gamepads by evdev.
#include "linux.h"

static int no(void) { return 0; }
const linux_system vui_wayland = {.start = no}, vui_x11 = {.start = no};

void vui_os_pads_start(void) {}
void vui_os_pads_stop(void) {}
int32_t vui_os_pad_rumble(int32_t pad, double strong, double weak, double seconds) {
  (void)pad; (void)strong; (void)weak; (void)seconds;
  return 0;
}
