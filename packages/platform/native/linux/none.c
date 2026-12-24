// What this system doesn't tell.
#include "linux.h"

// Neither window system counts the clipboard's changes.
int64_t vui_test_clipboard_changes(void) { return 0; }

// What a screen reader hears of a window: no adapter yet (docs/epics/E10-accessibility.md, tasks 6a to 6c).
void vui_window_heard(vui_window *w, const void *bytes, int64_t length) { (void)w, (void)bytes, (void)length; }
void vui_window_announce(vui_window *w, const char *text, int32_t urgent) { (void)w, (void)text, (void)urgent; }
void vui_test_reader(vui_window *w, int32_t on) { (void)w, (void)on; }
const char *vui_test_hears(vui_window *w) { return (void)w, NULL; }
const char *vui_test_hears_boxes(vui_window *w) { return (void)w, NULL; }
const char *vui_test_announced(vui_window *w) { return (void)w, NULL; }
const char *vui_test_notices(vui_window *w) { return (void)w, NULL; }
int32_t vui_test_ask(vui_window *w, int64_t id, int32_t ask, int32_t which, double x, double y, const char *text) {
  return (void)w, (void)id, (void)ask, (void)which, (void)x, (void)y, (void)text, 0;
}
