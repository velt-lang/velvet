// The life of an app on a phone. Each event changes what is so; then `settle` tells the program what it doesn't know yet. So the
// order in which a system says things, which differs between them and between their versions, makes no difference to the program.
#include "life.h"

#include <string.h>

#include "../vui.h"

enum { NOBODYS, PROGRAMS, KEYBOARDS, REFUSED }; // whose a "back" is that is on its way

typedef struct {
  vui_step *steps;
  int32_t n;
} out;
static void add(out *o, int32_t what, int32_t a, int32_t b, double x) { o->steps[o->n++] = (vui_step){what, a, b, x}; }

void vui_life_begin(vui_life *l) {
  memset(l, 0, sizeof *l);
  l->how = VUI_LIFE_NEW;
}
int32_t vui_life_draws(const vui_life *l) { return l->open && l->surface && l->how >= VUI_HOST_SEEN && !l->ended; }
int32_t vui_life_wants(vui_life *l) {
  int32_t front = l->open && l->how == VUI_HOST_FRONT && !l->ended, wrote = l->open && l->wrote, tapped = l->tapped;
  l->wrote = l->tapped = 0;
  return (wrote ? VUI_WANTS_TEXT : 0) | (l->asks && vui_life_draws(l) ? VUI_WANTS_PICTURE : 0) | (front && l->types && !l->away ? VUI_WANTS_KEYBOARD : 0) |
         (front && l->takes_back ? VUI_WANTS_BACK : 0) | (front && l->types && tapped ? VUI_WANTS_KEYBOARD_ANEW : 0);
}

// What the user does with the app is broken off.
static void interrupt(vui_life *l, out *o) {
  add(o, VUI_DO_CANCEL_FINGERS, 0, 0, 0);
  if (l->back == PROGRAMS) add(o, VUI_DO_TELL_BACK, VUI_TOUCH_CANCEL, 0, 0);
  if (l->back != NOBODYS) l->back = REFUSED; // what still comes of it is nobody's
  l->focused = 0;
  add(o, VUI_DO_TELL_FOCUS, 0, 0, 0);
}

static double within(double x, double most) { return x > 0 ? (x < most ? x : most) : 0; }
// How much is covered now, and whether the program knows it. An edge can't be wider than the window is.
static int covers(vui_life *l) {
  double now[5];
  for (int i = 0; i < 4; i++) now[i] = within(l->edges[i], l->size[i % 2 ? 0 : 1]);
  now[4] = within(l->keyboard, l->size[1]);
  if (!memcmp(now, l->covered, sizeof now)) return 0;
  memcpy(l->covered, now, sizeof now);
  return 1;
}

// Tells the program what it doesn't know. `seconds`: the keyboard's.
static void settle(vui_life *l, out *o, double seconds) {
  if (!l->open) return;
  if (l->how == VUI_HOST_BEHIND) {
    // Until it is back it hears of nothing else: a phone turned over while the app is stopped is no work for it.
    if (l->paused) return;
    if (l->focused) interrupt(l, o);
    else add(o, VUI_DO_CANCEL_FINGERS, 0, 0, 0);
    l->paused = 1;
    add(o, VUI_DO_TELL_PAUSED, 1, 0, 0);
    return;
  }
  if (l->focused && l->how != VUI_HOST_FRONT) interrupt(l, o);
  if (l->size[0] > 0 && (!l->sized || memcmp(l->size, l->told_size, sizeof l->size))) {
    // The picture there is has another size.
    l->sized = 1;
    memcpy(l->told_size, l->size, sizeof l->size);
    l->asks = 1;
    add(o, VUI_DO_TELL_SIZE, 0, 0, 0);
  }
  if (covers(l)) add(o, VUI_DO_TELL_COVERED, 0, 0, seconds);
  if (l->paused) {
    l->paused = 0;
    add(o, VUI_DO_TELL_PAUSED, 0, 0, 0);
  }
  if (!l->focused && l->how == VUI_HOST_FRONT) {
    l->focused = 1;
    add(o, VUI_DO_TELL_FOCUS, 1, 0, 0);
  }
  if (l->links && l->how >= VUI_HOST_SEEN) {
    l->links = 0;
    add(o, VUI_DO_TELL_LINKS, 0, 0, 0);
  }
}

static void surface(vui_life *l, const vui_life_event *e, out *o) {
  if (e->surface != l->surface) {
    if (l->surface) add(o, VUI_DO_LET_GO, 0, 0, 0);
    l->surface = e->surface;
    if (!l->surface) return; // the size stays what it was: the next one mostly has it again
    add(o, VUI_DO_TAKE, 0, 0, 0);
    l->asks = 1; // nothing is on it yet
  }
  if (!l->surface) return;
  memcpy(l->size, e->size, sizeof l->size);
  memcpy(l->edges, e->edges, sizeof l->edges);
}

static void keyboard(vui_life *l, double height) {
  // It went though it was to be there: the user's doing. (Not where "back" sent it: that is known, and a tap since may want it again.)
  if (l->keyboard > 0 && !(height > 0) && l->how == VUI_HOST_FRONT && !l->going) l->away = l->types;
  l->going = 0;
  l->keyboard = height > 0 ? height : 0;
}

static void back(vui_life *l, const vui_life_event *e, out *o) {
  if (!l->open) return;
  int ends = e->a == VUI_TOUCH_END || e->a == VUI_TOUCH_CANCEL;
  int alone = e->a == VUI_TOUCH_END && l->back == NOBODYS;
  if (e->a == VUI_TOUCH_BEGIN && l->back == PROGRAMS) add(o, VUI_DO_TELL_BACK, VUI_TOUCH_CANCEL, 0, 0);
  if (e->a == VUI_TOUCH_BEGIN || alone) {
    // Whose it is is settled as it begins. A keyboard that is going already has had its own.
    l->back = l->how != VUI_HOST_FRONT ? REFUSED : l->keyboard > 0 && !l->away ? KEYBOARDS : l->takes_back ? PROGRAMS : REFUSED;
  }
  if (l->back == PROGRAMS) add(o, VUI_DO_TELL_BACK, e->a, e->b, e->x);
  if (l->back == KEYBOARDS && e->a == VUI_TOUCH_END) {
    l->away = l->going = 1;
    add(o, VUI_DO_HIDE_KEYBOARD, 0, 0, 0);
  }
  if (ends) l->back = NOBODYS;
}

static void end(vui_life *l, out *o) {
  l->how = VUI_HOST_BEHIND;
  settle(l, o, 0);
  if (l->open) {
    add(o, VUI_DO_TELL_CLOSE, 0, 0, 0);
    add(o, VUI_DO_TURN, 0, 0, 0);
  }
  add(o, VUI_DO_REST, 0, 0, 0);
  if (l->surface) add(o, VUI_DO_LET_GO, 0, 0, 0);
  l->surface = NULL;
  l->ended = 1;
}

// The program's word. It hears nothing back but what there is when its window opens.
static void program(vui_life *l, const vui_life_event *e, out *o) {
  switch (e->kind) {
    case VUI_LIFE_OPENED:
      l->open = l->asks = 1;
      settle(l, o, 0);
      break;
    case VUI_LIFE_CLOSED:
      l->open = l->asks = l->takes_back = l->types = l->wrote = l->tapped = l->away = l->going = 0;
      l->paused = l->focused = l->sized = 0;
      l->back = l->back == NOBODYS ? NOBODYS : REFUSED;
      memset(l->covered, 0, sizeof l->covered);
      break;
    case VUI_LIFE_ASKS:
      l->asks = 1;
      break;
    case VUI_LIFE_TAKES_BACK:
      l->takes_back = !!e->a;
      break;
    case VUI_LIFE_TYPES:
      if (!e->a || !l->types) l->away = 0;
      l->types = !!e->a;
      break;
    case VUI_LIFE_ASKS_KEYBOARD:
      l->away = 0;
      l->tapped = 1;
      break;
    case VUI_LIFE_WROTE:
      l->wrote = 1;
      break;
  }
}

int32_t vui_life_told(vui_life *l, const vui_life_event *e, vui_step steps[VUI_STEPS]) {
  out o = {steps, 0};
  if (l->ended) return 0;
  if (e->kind >= VUI_LIFE_OPENED) {
    program(l, e, &o);
    return o.n;
  }
  if (e->kind == VUI_LIFE_END) {
    end(l, &o);
    return o.n;
  }
  int32_t was = l->how, drew = vui_life_draws(l), before;
  const void *had = l->surface;
  double seconds = 0;
  if (e->kind == VUI_LIFE_SURFACE) surface(l, e, &o);
  if (e->kind == VUI_LIFE_HOW) l->how = e->a;
  if (e->kind == VUI_LIFE_LINK) l->links++;
  if (e->kind == VUI_LIFE_KEYBOARD) {
    keyboard(l, e->x);
    seconds = e->y > 0 ? e->y : 0;
  }
  before = o.n;
  int sizes = l->sized && !memcmp(l->size, l->told_size, sizeof l->size);
  settle(l, &o, seconds);
  if (e->kind == VUI_LIFE_BACK) back(l, e, &o);
  if (e->kind == VUI_LIFE_MEMORY && l->open) add(&o, VUI_DO_TELL_MEMORY, 0, 0, 0);
  if (e->kind == VUI_LIFE_FINGERS && l->open && l->how >= VUI_HOST_SEEN) add(&o, VUI_DO_TELL_FINGERS, 0, 0, 0);
  if (e->kind == VUI_LIFE_TYPED && l->open && l->how == VUI_HOST_FRONT) add(&o, VUI_DO_TELL_TYPED, 0, 0, 0);
  // It may have been away for long, and what the display shows of it then is the system's affair.
  if (!drew && vui_life_draws(l)) l->asks = 1;
  // The system shows what is there as soon as it is told: so a new surface, or another size, has its picture by then.
  int now = e->kind == VUI_LIFE_PICTURE || (e->kind == VUI_LIFE_SURFACE && (l->surface != had || !sizes));
  if (now && vui_life_draws(l)) {
    l->asks = 0;
    add(&o, VUI_DO_TELL_FRAME, 0, 0, 0);
  }
  if (o.n > before || e->kind == VUI_LIFE_TURN) add(&o, VUI_DO_TURN, 0, 0, 0);
  if (was != VUI_HOST_BEHIND && l->how == VUI_HOST_BEHIND) add(&o, VUI_DO_REST, 0, 0, 0);
  return o.n;
}
