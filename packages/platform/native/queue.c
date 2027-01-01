// The queue of input events, every platform's: filled by the OS's callbacks and read by the Velt
// side on the same thread, so it needs no lock. The number of swaps is the exception: any thread counts it, so it is atomic.
#include "phone.h"

#include <stdlib.h>
#include <string.h>

// More than so many are dropped, but not what `matters`: for that it grows.
#define QUEUE 4096
static vui_event first[QUEUE];
static vui_event *queue = first;
static int size = QUEUE, head, count;
static int64_t dropped;
static char *given; // the text of the event taken last

// Whether `e` ends something, or says how things are now: without it the program would go on wrongly.
static int matters(const vui_event *e) {
  switch (e->kind) {
    case VUI_KEY:
    case VUI_MOUSE_BUTTON:
      return !e->b;
    case VUI_PAD_BUTTON:
      return !e->c;
    case VUI_SCROLL:
    case VUI_PINCH:
      return e->b == VUI_PHASE_END || e->b == VUI_PHASE_STOP;
    case VUI_TOUCH:
      return e->b == VUI_TOUCH_END || e->b == VUI_TOUCH_CANCEL;
    case VUI_BACK:
      return e->a == VUI_TOUCH_END || e->a == VUI_TOUCH_CANCEL;
    case VUI_TEXT:
    case VUI_COMMIT:
    case VUI_COMPOSE:
    case VUI_EDIT:
    case VUI_MOUSE_MOVE:
    case VUI_MOUSE_DELTA:
      return 0;
    default:
      return 1;
  }
}

// Twice the room. 0: there is no memory.
static int grow(void) {
  vui_event *more = malloc(sizeof *more * (size_t)size * 2);
  if (!more) {
    return 0;
  }
  for (int i = 0; i < count; i++) {
    more[i] = queue[(head + i) % size];
  }
  if (queue != first) {
    free(queue);
  }
  queue = more;
  size *= 2;
  head = 0;
  return 1;
}

void vui_push(vui_event e) {
  // (The first after it is vui_told_paused's.)
  if (e.kind == VUI_FRAME && vui_is_paused(e.window)) return;
  if (count > 0) {
    // Only the newest position or size matters while nothing else happened since. (The window's own isn't swallowed by one
    // that it has for a while.)
    vui_event *last = &queue[(head + count - 1) % size];
    if (last->window == e.window && last->kind == e.kind &&
        (e.kind == VUI_MOUSE_MOVE || e.kind == VUI_FRAME || e.kind == VUI_COVERED || e.kind == VUI_MEMORY ||
         (e.kind == VUI_BACK && e.a == VUI_TOUCH_MOVE && last->a == VUI_TOUCH_MOVE) ||
         ((e.kind == VUI_RESIZE || e.kind == VUI_MOVE) && e.a == last->a))) {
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
  if (e.kind == VUI_TOUCH && e.b == VUI_TOUCH_MOVE) {
    // Each finger's newest place, among those that nobody read and only moved.
    for (int i = count - 1; i >= 0; i--) {
      vui_event *old = &queue[(head + i) % size];
      if (old->kind != VUI_TOUCH || old->b != VUI_TOUCH_MOVE || old->window != e.window) {
        break;
      }
      if (old->a == e.a) {
        *old = e;
        return;
      }
    }
  }
  if (e.kind == VUI_PAD_AXIS) {
    // The same for each of a pad's axes: they change by turns, and in no order that matters.
    for (int i = count - 1; i >= 0; i--) {
      vui_event *old = &queue[(head + i) % size];
      if (old->kind != VUI_PAD_AXIS || old->window != e.window) {
        break;
      }
      if (old->a == e.a && old->b == e.b) {
        *old = e;
        return;
      }
    }
  }
  if ((count >= QUEUE && !matters(&e)) || (count == size && !grow())) {
    dropped++;
    free(e.text);
    return;
  }
  queue[(head + count) % size] = e;
  count++;
}

vui_event vui_next_event(void) {
  vui_event e;
  memset(&e, 0, sizeof e);
  free(given);
  given = NULL;
  if (count > 0) {
    e = queue[head];
    head = (head + 1) % size;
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
    vui_event e = queue[(head + i) % size];
    if (e.window == w) {
      if (closed) {
        free(e.text);
        continue;
      }
      if (vui_outdated(&e)) {
        continue;
      }
    }
    queue[(head + kept++) % size] = e;
  }
  count = kept;
}
void vui_forget(vui_window *w) {
  sweep(w, 1);
  vui_phone_forget(w);
}
void vui_forget_text(vui_window *w) { sweep(w, 0); }

int64_t vui_dropped(void) {
  int64_t n = dropped;
  dropped = 0;
  return n;
}

static int64_t swaps;

void vui_swapped(void) {
  // First the number: the turn that comes of the wake must see it.
  __atomic_fetch_add(&swaps, 1, __ATOMIC_SEQ_CST);
  vui_wake(NULL);
}
int64_t vui_swaps(void) { return __atomic_load_n(&swaps, __ATOMIC_SEQ_CST); }

void vui_test_event(vui_window *w, int32_t kind, int32_t a, int32_t b) {
  vui_push((vui_event){.kind = kind, .a = a, .b = b, .window = w});
  vui_wake(NULL);
}
