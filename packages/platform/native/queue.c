// The queue of input events, every platform's: filled by the OS's callbacks and read by the Velt
// side on the same thread, so it needs no lock.
#include "vui.h"

#include <string.h>

#define QUEUE 4096
static vui_event queue[QUEUE];
static int head, count;
static int64_t dropped;

void vui_push(vui_event e) {
  if (count > 0) {
    // Only the newest position or size matters while nothing else happened since.
    vui_event *last = &queue[(head + count - 1) % QUEUE];
    if (last->window == e.window && last->kind == e.kind &&
        (e.kind == VUI_MOUSE_MOVE || e.kind == VUI_RESIZE || e.kind == VUI_FRAME)) {
      *last = e;
      return;
    }
  }
  if (count == QUEUE) {
    dropped++;
    if (e.kind != VUI_CLOSE) {
      return;
    }
    // A window must stay closable: the newest event gives way to the close.
    queue[(head + count - 1) % QUEUE] = e;
    return;
  }
  queue[(head + count) % QUEUE] = e;
  count++;
}

vui_event vui_next_event(void) {
  vui_event e;
  memset(&e, 0, sizeof e);
  if (count > 0) {
    e = queue[head];
    head = (head + 1) % QUEUE;
    count--;
  }
  return e;
}

int64_t vui_dropped(void) {
  int64_t n = dropped;
  dropped = 0;
  return n;
}
