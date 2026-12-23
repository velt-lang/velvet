// platform (internal): what paste.c and paste_x11.c share: asks for the clipboard, and waits for what comes.
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "../../native/linux/linux.h"

static int wrong;
#define HOLDS(what) ((what) ? (void)0 : (void)(wrong = 1, printf("line %d: not %s\n", __LINE__, #what)))

static long came;       // how many bytes; -1: there was none; -2: nothing came yet
static char start[64];  // how it begins
static void look(void *context) {
  (void)context;
  for (vui_event e; (e = vui_next_event()).kind;) {
    if (e.kind != VUI_CLIPBOARD) continue;
    HOLDS(came == -2);
    came = e.a ? (long)strlen(e.text) : -1;
    snprintf(start, sizeof start, "%s", e.a ? e.text : "");
  }
  if (came != -2) vui_stop();
}
static void too_late(vui_window *w, int32_t n) {
  (void)w; (void)n;
  HOLDS(!"answered within 20 seconds");
  vui_stop();
}
// Asks, and gives how long the answer took.
static double paste(vui_window *w) {
  came = -2;
  double began = vui_now();
  vui_window_ask_clipboard(w);
  vui_after(20, w, too_late, 0);
  vui_run(look, NULL);
  vui_never(w);
  return vui_now() - began;
}
