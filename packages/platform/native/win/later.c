// Not yet on Windows (epic E13, task 4): gamepads, of which there are none, and the tests' input method.
#include "win.h"

void vui_pads_start(void) {}
void vui_pads_greet(vui_window *w) { (void)w; }
void vui_pads_stop(void) {}
int32_t vui_pad_connected(int32_t pad) { return (void)pad, 0; }
const char *vui_pad_name(int32_t pad) { return (void)pad, ""; }
double vui_pad_value(int32_t pad, int32_t which) { return (void)pad, (void)which, 0; }
int32_t vui_pad_down(int32_t pad, int32_t button) { return (void)pad, (void)button, 0; }
int32_t vui_pad_rumble(int32_t pad, double strong, double weak, double seconds) {
  return (void)pad, (void)strong, (void)weak, (void)seconds, 0;
}
int32_t vui_test_pad(void) { return -1; }
void vui_test_pad_set(int32_t pad, int32_t which, double value) { (void)pad, (void)which, (void)value; }
void vui_test_pad_leave(int32_t pad) { (void)pad; }

void vui_test_ime(vui_window *w, int32_t call, const char *text, int64_t from, int64_t to, int64_t replace_from,
                  int64_t replace_to, int64_t clause_from, int64_t clause_to) {
  (void)w, (void)call, (void)text, (void)from, (void)to;
  (void)replace_from, (void)replace_to, (void)clause_from, (void)clause_to;
}
void vui_test_ime_run(vui_window *w) { (void)w; }
const char *vui_test_ime_state(vui_window *w, int64_t from, int64_t to) {
  return (void)w, (void)from, (void)to, "not yet";
}
const char *vui_test_ime_rect(vui_window *w) { return (void)w, "not yet"; }
