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
    if (last->window == e.window && last->kind == e.kind && e.kind == VUI_MOUSE_DELTA) {
      e.x += last->x;
      e.y += last->y;
      e.z += last->z;
      e.w += last->w;
      *last = e;
      return;
    }
  }
  if (e.kind == VUI_PAD_AXIS) {
    // The same for each of a pad's axes: they change by turns, and in no order that matters.
    for (int i = count - 1; i >= 0; i--) {
      vui_event *old = &queue[(head + i) % QUEUE];
      if (old->kind != VUI_PAD_AXIS || old->window != e.window) {
        break;
      }
      if (old->a == e.a && old->b == e.b) {
        *old = e;
        return;
      }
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

int32_t vui_outdated(vui_event *e) {
  if (e->kind == VUI_COMPOSE) {
    free(e->text);
    return 1;
  }
  if (e->kind == VUI_COMMIT) {
    e->c = e->d = -1;
  }
  return 0;
}

// Takes off what a window's end (`closed`), or its text input's, makes void.
static void sweep(vui_window *w, int closed) {
  int kept = 0;
  for (int i = 0; i < count; i++) {
    vui_event e = queue[(head + i) % QUEUE];
    if (e.window == w) {
      if (closed) {
        free(e.text);
        continue;
      }
      if (vui_outdated(&e)) {
        continue;
      }
    }
    queue[(head + kept++) % QUEUE] = e;
  }
  count = kept;
}
void vui_forget(vui_window *w) { sweep(w, 1); }
void vui_forget_text(vui_window *w) { sweep(w, 0); }

int64_t vui_dropped(void) {
  int64_t n = dropped;
  dropped = 0;
  return n;
}
