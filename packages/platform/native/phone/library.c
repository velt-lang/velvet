// The app behind host.c where it is a library (velt.h), as on Android: it begins with `vui_host_begin`, and its tasks get their turn in each of
// ours. Where the app is an ordinary program, whose `main` hands over its turn in `vui_run`, another file takes this one's place.
#include "../common/common.h"
#include "../host.h"
#include "velt.h"
#include "windows.h"

static void fault(const char *message) { vui_host_fault(message); }

static void turn(void *context) {
  (void)context;
  int32_t runs = velvet_hear();
  int64_t ms = velt_run_ready();
  vui_program_due(ms < 0 ? -1 : (double)ms / 1000);
  if (runs && velvet_settle()) vui_stop();
}

void vui_program_begin(void) {
  velt_on_fault(fault);
  if (velt_start(vui_wake, NULL)) {
    vui_host_fault("velvet: the app doesn't start");
    vui_stop();
    return;
  }
  vui_turn_begin(turn, NULL);
  vui_wake(NULL);
}
void vui_program_end(void) { velt_end(); }
