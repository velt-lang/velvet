// The app behind host.c where it is a library (velt.h), as on Android: it begins with `vui_host_begin`, and its tasks get their turn in each of
// ours. Where the app is an ordinary program, whose `main` hands over its turn in `vui_run`, another file takes this one's place.
#include "../common/common.h"
#include "../host.h"
#include "velt.h"
#include "windows.h"

enum { LAST_TURNS = 64 };
static int started;
// A fault ends the app, and here it does: with the first thread the system's own, a program that only left it, or stood still on
// it, would leave a process without an app, which the system finds and ends much later and less kindly.
static void fault(const char *message) {
  vui_host_fault(message);
  vui_host_failed();
}

static void turn(void *context) {
  (void)context;
  int32_t runs = velvet_hear();
  int64_t ms = velt_run_ready();
  if (ms < -1) {
    // Only a mistake in this file or in host.c comes to that. The app would stand still without a word.
    vui_host_fault("velvet: the app was given a turn that it can't have");
    vui_stop();
    return;
  }
  vui_program_due(ms < 0 ? -1 : (double)ms / 1000);
  if (runs && velvet_settle()) {
    // The app is over, and its program not yet: what waited for the app's end runs now, to where it waits again or ends. An error
    // that the app's own code threw is thrown on there, and Velt tells it to `fault`, before `velt_end` is called: else an app that
    // fails as it starts would be gone without a word. (So many turns at most: a program that never rests ends all the same.)
    for (int i = 0; i < LAST_TURNS && velt_run_ready() == 0; i++) {}
    vui_stop();
  }
}

void vui_program_begin(void) {
  velt_on_fault(fault);
  if (velt_start(vui_wake, NULL)) {
    vui_host_fault("velvet: the app doesn't start");
    vui_stop();
    return;
  }
  started = 1;
  vui_turn_begin(turn, NULL);
  vui_wake(NULL);
}
void vui_program_end(void) {
  if (!started) return;
  started = 0;
  vui_turn_begin(NULL, NULL);
  if (velt_end()) vui_host_fault("velvet: the app ended with an error");
}
