// What a phone's system calls (native/host.h), for iOS and Android alike: each call goes to the life of the app (native/common/life.c), and
// what that says is done here with what native/common has. The system's own part is its view, `vui_run`, and the `vui_os_…` of common.h.
#include "../host.h"

#include <math.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>

#include "../common/common.h"
#include "../common/life.h"
#include "../phone.h"
#include "../touch.h"
#include "reader.h"
#include "windows.h"

static vui_life life = {.how = VUI_LIFE_NEW};
static vui_window *window; // the first, and until now the only one
static vui_phone_surface handle;
static int over, ended; // it is; and the program was told
static double program_due = -1; // when, as `vui_now`; below 0: nothing of it is

// --- Wakes. Any thread may ask for a turn. Within a call the answer is its `due`; the view isn't called then, as it would be for each event.

static void (*wake_view)(void *context);
static void *wake_context;
// Somebody asked, and no turn has begun since; a call is under way. Whoever asks sets the first and then looks at the second, and the end
// of a call does it the other way round: so one of the two always sees it.
static atomic_int asked, inside;

void vui_wake(void *context) {
  (void)context;
  if (!atomic_exchange(&asked, 1) && !atomic_load(&inside) && wake_view) wake_view(wake_context);
}
void *vui_wake_fn(void) { return (void *)vui_wake; }
void vui_stop(void) { over = 1; }
int32_t vui_leads_back(void) { return 1; }

void vui_program_due(double seconds) { program_due = seconds < 0 ? -1 : vui_now() + seconds; }
// In how many seconds something is due, of the program's or of native/common's; below 0: nothing.
static double due(void) {
  double ours = vui_due(), its = program_due < 0 ? -1 : fmax(program_due - vui_now(), 0), heard = vui_reader_due(window);
  double first = ours < 0 ? its : its < 0 ? ours : fmin(ours, its);
  return first < 0 ? heard : heard < 0 ? first : fmin(first, heard);
}
static void end_program(void) {
  if (ended) return;
  ended = 1;
  vui_program_end();
}

static void turn(void) {
  atomic_store(&asked, 0);
  vui_run_due();
  vui_turn_now();
}

// --- The life's steps.

typedef struct {
  const vui_finger *fingers;
  int32_t count, mods;
  void (*type)(const void *what); // a key, a text or a command, and what it is
  const void *typed;
  void *surface;
  double time, interval;
} given; // what came with the call

static void fingers(const given *g) {
  for (int32_t i = 0; i < g->count; i++) {
    const vui_finger *f = &g->fingers[i];
    if (f->what == VUI_TOUCH_CANCEL && f->id < 0) vui_touch_cancel(window);
    else vui_told_touch_at(window, f->id, f->what, f->x, f->y, f->width, g->mods, f->time);
  }
}
// packages/gpu sends what it has and waits until the card is done with it.
static void rest(void) { if (handle.going) handle.going(handle.of); }
static void let_go(void) {
  rest();
  handle.surface = NULL;
}
static void frame(const given *g) {
  window->frame_asked = 0;
  vui_event e = vui_event_of(window, VUI_FRAME);
  e.x = g->time > 0 ? g->time : vui_now();
  e.y = g->interval > 0 ? g->interval : 1 / 60.0;
  vui_push(e);
}
// Gives whether the program is to have a turn.
static int carry_out(const vui_step *s, const given *g) {
  switch (s->what) {
    case VUI_DO_LET_GO: let_go(); break;
    case VUI_DO_TAKE:
      handle.surface = g->surface;
      handle.number++;
      break;
    case VUI_DO_CANCEL_FINGERS: vui_touch_cancel(window); break;
    case VUI_DO_TELL_BACK: vui_told_back(window, s->a, s->x, s->b); break;
    case VUI_DO_TELL_FOCUS: vui_told_keyboard(window, s->a); break;
    case VUI_DO_TELL_SIZE: vui_told_size(window, life.size[0], life.size[1], life.size[2]); break;
    case VUI_DO_TELL_COVERED: vui_told_covered(window, life.covered, s->x); break;
    case VUI_DO_TELL_PAUSED: vui_told_paused(window, s->a); break;
    case VUI_DO_TELL_LINKS: vui_told_links(window); break;
    case VUI_DO_TELL_MEMORY: vui_told_memory(window); break;
    case VUI_DO_TELL_FINGERS: fingers(g); break;
    case VUI_DO_TELL_TYPED: g->type(g->typed); break;
    case VUI_DO_TELL_FRAME: frame(g); break;
    case VUI_DO_TELL_CLOSE: vui_told_lost(window); break;
    case VUI_DO_TURN: return 1;
    case VUI_DO_HIDE_KEYBOARD: break; // the view does, as it isn't wanted any more
    case VUI_DO_REST: rest(); break;
  }
  return 0;
}

static void tell(const vui_life_event *e, const given *g, int turns) {
  vui_step steps[VUI_STEPS];
  int32_t n = vui_life_told(&life, e, steps);
  for (int32_t i = 0; i < n; i++) {
    if (!carry_out(&steps[i], g)) continue;
    if (turns) turn();
    else vui_wake(NULL);
  }
}
// The field is of another kind than the one the view last asked for: what it types until it asks was meant for that one.
static int unread;
// What the program said since: its functions only note it.
static void hear_program(void) {
  static const given NOTHING;
  if (!window) return;
  tell(&(vui_life_event){.kind = VUI_LIFE_TAKES_BACK, .a = vui_takes_back(window)}, &NOTHING, 0);
  tell(&(vui_life_event){.kind = VUI_LIFE_TYPES, .a = vui_ime_on(window)}, &NOTHING, 0);
  if (vui_asked_keyboard(window)) tell(&(vui_life_event){.kind = VUI_LIFE_ASKS_KEYBOARD}, &NOTHING, 0);
  // Another kind of field is another field to the system, also where the texts of both are the same: the keyboard of a name must
  // not go on, and go on learning, under a password.
  static int32_t kind, flags;
  int32_t now, is = vui_text_kind(window, &now);
  int other = is != kind || now != flags;
  kind = is, flags = now;
  unread |= other;
  if (vui_ime_wrote(window) || other) tell(&(vui_life_event){.kind = VUI_LIFE_WROTE}, &NOTHING, 0);
}

static vui_next call(const vui_life_event *e, const given *g) {
  if (over) return (vui_next){-1, VUI_WANTS_END};
  if (atomic_load(&inside)) {
    // The system calls from within one of ours: the program is in the middle of something, and hears of it in its next turn.
    tell(e, g, 0);
    return (vui_next){0, 0};
  }
  atomic_store(&inside, 1);
  hear_program();
  tell(e, g, 1);
  hear_program();
  atomic_store(&inside, 0);
  if (over) {
    // No call after this one does anything, and the system may take the surface at any moment.
    if (handle.surface) let_go();
    end_program();
    return (vui_next){-1, VUI_WANTS_END};
  }
  int soon = atomic_load(&asked);
  // (Behind another app the view does nothing for a `due`.)
  if (soon && life.how == VUI_HOST_BEHIND && wake_view) wake_view(wake_context);
  int32_t wants = vui_life_wants(&life) | (vui_reader_wants(window) ? VUI_WANTS_HEARD : 0);
  return (vui_next){soon ? 0 : due(), wants};
}

static const given NONE;
static vui_next plain(int32_t kind) { return call(&(vui_life_event){.kind = kind}, &NONE); }
// Whether there is such a window. Else the answer says what is so, and nothing has changed.
static int known(int32_t number) {
  if (number == 0) return 1;
  vui_host_fault("velvet: the system tells of a second window, and an app has one only until now");
  return 0;
}
static vui_next as_it_is(void) { return (vui_next){over ? -1 : due(), over ? VUI_WANTS_END : vui_life_wants(&life)}; }

// --- host.h

void vui_host_variant(const char *name) { vui_told_variant(name ? name : ""); }
void vui_host_allows(const char *names) {
  if (names) vui_told_allows(names);
}
// The system's loop never gives the program its turn back, so an error that ends the app is told here or nowhere.
static void failed(const char *message) {
  char line[600];
  snprintf(line, sizeof line, "velvet: the app failed: %s", message);
  vui_host_fault(line);
  vui_host_failed();
}
vui_next vui_host_begin(void (*wake)(void *context), void *context) {
  vui_fails_by(failed);
  wake_context = context;
  wake_view = wake;
  vui_told_types_on_screen(1);
  vui_told_no_allows();
  vui_program_begin();
  return plain(VUI_LIFE_TURN);
}
void vui_host_end(void) {
  plain(VUI_LIFE_END);
  over = 1;
  end_program();
}
vui_next vui_host_turn(void) { return plain(VUI_LIFE_TURN); }

vui_next vui_host_surface(int32_t n, void *surface, double width, double height, double scale, const double edges[4]) {
  if (!known(n)) return as_it_is();
  return call(&(vui_life_event){.kind = VUI_LIFE_SURFACE, .surface = surface, .size = {width, height, scale},
                                .edges = {edges[0], edges[1], edges[2], edges[3]}},
              &(given){.surface = surface});
}
vui_next vui_host_picture(int32_t n, double time, double interval) {
  if (!known(n)) return as_it_is();
  return call(&(vui_life_event){.kind = VUI_LIFE_PICTURE}, &(given){.time = time, .interval = interval});
}
vui_next vui_host_fingers(int32_t n, const vui_finger *all, int32_t count, int32_t mods) {
  if (!known(n)) return as_it_is();
  return call(&(vui_life_event){.kind = VUI_LIFE_FINGERS}, &(given){.fingers = all, .count = count, .mods = mods});
}

typedef struct {
  int32_t key, action, mods;
  const char *text;
} pressed;
static void press(const void *what) {
  const pressed *p = what;
  // (A key is its own code here: `vui_key_of` and `vui_code_of` below.)
  if (vui_ime_on(window)) {
    // The system's input says by itself what it types there, and what it does.
    vui_told_key_only(window, p->key, p->action, p->mods);
  } else if (p->key >= 0) {
    vui_told_key(window, p->key, p->action, p->mods, p->text);
  } else if (p->action && !(p->mods & VUI_SHORTCUT)) {
    vui_told_text(window, p->text);
  }
}
int32_t vui_key_of(int32_t code) { return code; }
int32_t vui_code_of(int32_t key) { return key; }
static vui_next typed(void (*type)(const void *), const void *what) {
  return call(&(vui_life_event){.kind = VUI_LIFE_TYPED}, &(given){.type = type, .typed = what});
}
vui_next vui_host_key(int32_t n, int32_t key, int32_t action, int32_t mods, int32_t code, const char *text) {
  (void)code;
  if (!known(n)) return as_it_is();
  return typed(press, &(pressed){key, action, mods, text});
}

typedef struct {
  int32_t what;
  const char *text;
  const vui_places *at;
} written;
static void write_text(const void *what) {
  const written *t = what;
  const vui_places *p = t->at;
  if (unread) return;
  vui_span replace = {p->replace_from, p->replace_to};
  // The view has no text of a secret field, and so no places in it: what it types goes where the program's caret is.
  int32_t flags;
  vui_text_kind(window, &flags);
  if (flags & VUI_FIELD_SECRET) replace = (vui_span){-1, -1};
  if (t->what == VUI_TEXT_MARK) {
    vui_told_mark(window, t->text, (vui_span){p->from, p->to}, (vui_span){p->clause_from, p->clause_to}, replace);
  } else if (t->what == VUI_TEXT_INSERT) {
    vui_told_insert(window, t->text, replace);
  } else if (t->what == VUI_TEXT_UNMARK) {
    vui_told_unmark(window);
  } else if (t->what == VUI_TEXT_SELECT && !(flags & VUI_FIELD_SECRET)) {
    vui_told_select(window, (vui_span){p->from, p->to}); // (a view has no places in a secret field)
  }
}
vui_next vui_host_text(int32_t n, int32_t what, const char *text, const vui_places *at) {
  if (!known(n)) return as_it_is();
  return typed(write_text, &(written){what, text ? text : "", at});
}
static void edit(const void *what) {
  // (A command of the field before, as its text: a delete that was meant for a name takes no letter of the password after it.)
  if (!vui_ime_on(window) || unread) return;
  vui_event e = vui_event_of(window, VUI_EDIT);
  e.a = *(const int32_t *)what;
  vui_push(e);
}
vui_next vui_host_edit(int32_t n, int32_t command) { return known(n) ? typed(edit, &command) : as_it_is(); }

typedef struct {
  int64_t before, after;
  int32_t points;
} taken;
static void take(const void *what) {
  const taken *t = what;
  if (!unread) vui_told_delete(window, t->before, t->after, t->points);
}
vui_next vui_host_delete(int32_t n, int64_t before, int64_t after, int32_t points) {
  return known(n) ? typed(take, &(taken){before, after, points}) : as_it_is();
}

typedef struct {
  int64_t id;
  int32_t ask, which;
  double x, y;
  const char *text;
} wish;
static void ask(const void *what) {
  const wish *a = what;
  vui_reader_ask(window, a->id, a->ask, a->which, a->x, a->y, a->text);
}
vui_next vui_host_ask(int32_t n, int64_t id, int32_t what, int32_t which, double x, double y, const char *text) {
  return known(n) ? typed(ask, &(wish){id, what, which, x, y, text}) : as_it_is();
}
// Also before there is a window, and behind another app: the window that opens later is told at once.
static int listens;
vui_next vui_host_heard(int32_t n, int32_t on) {
  if (!known(n)) return as_it_is();
  listens = on != 0;
  vui_reader_listen(window, listens);
  return plain(VUI_LIFE_TURN);
}

const vui_host_field *vui_host_field_now(int32_t n) {
  static vui_host_field f;
  static char *text;
  free(text);
  text = NULL;
  if (n == 0) unread = 0;
  if (n != 0 || !window || !vui_ime_on(window)) return NULL;
  f = (vui_host_field){.text = "", .x = window->caret[0], .y = window->caret[1], .width = window->caret[2], .height = window->caret[3]};
  f.kind = vui_text_kind(window, &f.flags);
  // Of a secret nothing is copied, its length least of all.
  if (f.flags & VUI_FIELD_SECRET) return &f;
  vui_span got, selected = vui_ime_selected(window);
  text = vui_ime_text(window, (vui_span){0, INT64_MAX}, &got);
  if (text) f.text = text;
  f.start = got.from, f.from = selected.from, f.to = selected.to;
  return &f;
}

vui_next vui_host_keyboard(int32_t n, double height, double seconds) {
  return known(n) ? call(&(vui_life_event){.kind = VUI_LIFE_KEYBOARD, .x = height, .y = seconds}, &NONE) : as_it_is();
}
vui_next vui_host_front(int32_t n, int32_t how) {
  return known(n) ? call(&(vui_life_event){.kind = VUI_LIFE_HOW, .a = how}, &NONE) : as_it_is();
}
vui_next vui_host_back(int32_t n, int32_t what, double how_far, int32_t edge) {
  return known(n) ? call(&(vui_life_event){.kind = VUI_LIFE_BACK, .a = what, .b = edge, .x = how_far}, &NONE) : as_it_is();
}
vui_next vui_host_link(int32_t n, const char *url) {
  if (!known(n)) return as_it_is();
  vui_told_link(NULL, url); // kept until the life says that the window may hear of it
  return plain(VUI_LIFE_LINK);
}
vui_next vui_host_memory(void) { return plain(VUI_LIFE_MEMORY); }
vui_next vui_host_wishes(void) {
  vui_told_wishes();
  return plain(VUI_LIFE_TURN);
}

// --- The window, as native/common has it: one that fills the screen, and that the system shows.

static int open_window(vui_window *w) {
  if (window) {
    vui_host_fault("velvet: an app on a phone has one window until now");
    return 0;
  }
  window = w;
  w->title_bar = 2;
  w->x = w->y = 0;
  w->visible = 1;
  if (life.size[0] > 0) {
    // The size comes before all the rest, and is right from the first layout on.
    w->width = life.size[0];
    w->height = life.size[1];
    w->scale = life.size[2];
    vui_told_size_again(w);
  }
  tell(&(vui_life_event){.kind = VUI_LIFE_OPENED}, &NONE, 0);
  if (listens) vui_reader_listen(w, 1);
  return 1;
}
static void close_window(vui_window *w) {
  (void)w;
  tell(&(vui_life_event){.kind = VUI_LIFE_CLOSED}, &NONE, 0);
  window = NULL;
}
static void ask_frame(vui_window *w) {
  (void)w;
  tell(&(vui_life_event){.kind = VUI_LIFE_ASKS}, &NONE, 0);
}
static void *surface_of(vui_window *w) {
  (void)w;
  return &handle;
}
// The system decides all this, or a phone has nothing of the kind.
static void nothing(vui_window *w) { (void)w; }
static void no_show(vui_window *w, int on) { (void)on, w->visible = 1; }
static void no_size(vui_window *w, double a, double b) { (void)w, (void)a, (void)b; }
static void no_full(vui_window *w, int on) { (void)on, vui_told_full(w, w->full); }
static void no_lock(vui_window *w, int on) { (void)w, (void)on; }
static int no_bar(vui_window *w) { return (void)w, 0; }
static void no_clipboard(const char *text) { (void)text; }
static void empty_clipboard(vui_window *w) { vui_told_clipboard(w->on, NULL); }

vui_system vui_phone_windows = {
    .open = open_window, .close = close_window, .show = no_show, .focus = nothing, .title = nothing, .size = no_size,
    .limits = nothing, .place = no_size, .full = no_full, .drag = nothing, .cursor = nothing, .frame = ask_frame,
    .lock = no_lock, .surface = surface_of, .has_bar = no_bar, .parts = nothing, .text = nothing,
    .set_clipboard = no_clipboard, .ask_clipboard = empty_clipboard, .paced = 1};
