// The clipboard: who asked for it, and that each asking is answered once and in time.
#include <stdlib.h>
#include <string.h>

#include "common.h"

static const double WAIT = 1.5; // vui.h promises 2 seconds

static void answer(vui_window *w, const char *text) {
  if (text && strlen(text) > VUI_PASTE_MOST) text = NULL;
  for (; w->clip_asked; w->clip_asked--) {
    vui_event e = vui_event_of(w, VUI_CLIPBOARD);
    e.a = text != NULL;
    if (text) {
      // Valid UTF-8 whatever another program sent, and each line's end \n.
      e.text = vui_valid(text);
      char *to = e.text;
      for (const char *from = e.text; *from; from++) {
        if (*from == '\r' && from[1] == '\n') continue;
        *to++ = *from == '\r' ? '\n' : *from;
      }
      *to = 0;
    }
    vui_push(e);
  }
  vui_wake(NULL);
}
static void over(const vui_system *on) {
  for (vui_window *w = vui_windows; w; w = w->next) if (w->on == on && w->clip_asked) return;
  if (on->clipboard_over) on->clipboard_over();
}
static void late(vui_window *w, int32_t round) {
  if (w->clip_round != round) return;
  answer(w, NULL);
  over(w->on);
}
void vui_clipboard_closed(vui_window *w) {
  if (!w->clip_asked) return;
  w->clip_asked = 0;
  over(w->on);
}

void vui_told_clipboard(const vui_system *on, const char *text) {
  for (vui_window *w = vui_windows; w; w = w->next) if (w->on == on && w->clip_asked) answer(w, text);
}
void vui_window_ask_clipboard(vui_window *w) {
  if (!w->clip_asked++) vui_after(WAIT, w, late, ++w->clip_round);
  w->on->ask_clipboard(w);
}
void vui_clipboard_set(const char *text) {
  const vui_system *on = vui_system_now();
  if (on) on->set_clipboard(text);
}
