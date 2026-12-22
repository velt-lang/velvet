// The queue of input events, every platform's: filled by the OS's callbacks and read by the Velt
// side on the same thread, so it needs no lock.
#include "vui.h"

#include <stdlib.h>
#include <string.h>

#define QUEUE 4096
static vui_event queue[QUEUE];
static int head, count;
static int64_t dropped;
static char *given; // the text of the event taken last

void vui_push(vui_event e) {
  if (count > 0) {
    // Only the newest position or size matters while nothing else happened since.
    vui_event *last = &queue[(head + count - 1) % QUEUE];
    if (last->window == e.window && last->kind == e.kind &&
        (e.kind == VUI_MOUSE_MOVE || e.kind == VUI_RESIZE || e.kind == VUI_FRAME ||
         e.kind == VUI_MOVE)) {
      *last = e;
      return;
    }
  }
  if (count == QUEUE) {
    dropped++;
    if (e.kind != VUI_CLOSE) {
      free(e.text);
      return;
    }
    // A window must stay closable: the newest event gives way to the close.
    free(queue[(head + count - 1) % QUEUE].text);
    queue[(head + count - 1) % QUEUE] = e;
    return;
  }
  queue[(head + count) % QUEUE] = e;
  count++;
}

vui_event vui_next_event(void) {
  vui_event e;
  memset(&e, 0, sizeof e);
  free(given);
  given = NULL;
  if (count > 0) {
    e = queue[head];
    head = (head + 1) % QUEUE;
    count--;
    given = e.text;
  }
  return e;
}

void vui_forget(vui_window *w) {
  int kept = 0;
  for (int i = 0; i < count; i++) {
    vui_event e = queue[(head + i) % QUEUE];
    if (e.window == w) {
      free(e.text);
    } else {
      queue[(head + kept++) % QUEUE] = e;
    }
  }
  count = kept;
}

int64_t vui_dropped(void) {
  int64_t n = dropped;
  dropped = 0;
  return n;
}
