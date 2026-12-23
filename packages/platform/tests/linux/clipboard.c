// platform (internal): native/common/clipboard.c where another program or the system is at fault: bytes that are no
// UTF-8, and nobody who answers. No program of ours can make either, so this is in C. linux.test.velt builds and runs
// it with all of native/common and native/linux.
#include <stdio.h>
#include <string.h>

#include "../../native/common/common.h"

static int wrong;
#define HOLDS(what) ((what) ? (void)0 : (void)(wrong = 1, printf("line %d: not %s\n", __LINE__, #what)))

static vui_window *w;
static char told[2048];
// What came, up to now: "clipboard <…>" or "clipboard none".
static const char *all(void) {
  told[0] = 0;
  for (vui_event e; (e = vui_next_event()).kind;) {
    char *to = told + strlen(told);
    size_t room = sizeof told - strlen(told);
    if (e.kind == VUI_CLIPBOARD && e.a) snprintf(to, room, "clipboard %s; ", e.text);
    else if (e.kind == VUI_CLIPBOARD) snprintf(to, room, "clipboard none; ");
  }
  return told;
}
static int is(const char *what) {
  if (!strcmp(all(), what)) return 1;
  printf("  told %s\n", told);
  return 0;
}

static double began;
static void quiet(vui_window *x) { (void)x; }
static vui_system silent; // a system whose clipboard nobody answers for
static void turn(void *context) {
  (void)context;
  if (!strstr(all(), "clipboard")) return;
  // Nobody answered, and it came all the same; a late answer is nobody's.
  HOLDS(!strcmp(told, "clipboard none; clipboard none; "));
  HOLDS(vui_now() - began > 1 && vui_now() - began < 2);
  vui_told_clipboard(&silent, "late");
  HOLDS(is(""));
  vui_stop();
}

static void too_late(vui_window *none, int32_t n) {
  (void)none; (void)n;
  HOLDS(!"answered within 5 seconds");
  vui_stop();
}

int main(void) {
  vui_begin();
  vui_test_ghosts(1);
  w = vui_window_open("", 0, 0, 100, 100, 0, 0);
  vui_clipboard_set("a\r\nb\r\rc \xff.");
  vui_window_ask_clipboard(w);
  HOLDS(is("clipboard a\nb\n\nc \xef\xbf\xbd.; "));
  silent = vui_ghosts;
  silent.ask_clipboard = quiet;
  w->on = &silent;
  began = vui_now();
  vui_window_ask_clipboard(w);
  vui_window_ask_clipboard(w);
  HOLDS(is(""));
  vui_after(5, NULL, too_late, 0);
  vui_run(turn, NULL);
  vui_window_close(w);
  vui_end();
  return wrong;
}
