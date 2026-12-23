// What isn't there yet (epic E14): the desktop's settings, and input methods.
#include "linux.h"

// The desktop's settings (the portal's) aren't asked yet.
int32_t vui_os_less_motion(void) { return 0; }

// Input methods, not yet (epic E14, task 4): every key types what it types by itself.
void vui_window_set_text_input(vui_window *w, int32_t on, double x, double y, double width, double height,
                               const char *text, int64_t start, int64_t from, int64_t to) {
  (void)w; (void)on; (void)x; (void)y; (void)width; (void)height;
  (void)text; (void)start; (void)from; (void)to;
}
