// Wayland and X11, not yet: neither is there.
#include "linux.h"

static int no(void) { return 0; }
const vui_system vui_wayland = {.start = no}, vui_x11 = {.start = no};
