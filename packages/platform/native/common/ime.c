// Text input: what an input method does to a window's text, whichever system it speaks through. An input method counts
// in a text where what is being composed stands in the selection's place; the program counts in its own text, without
// it. `mapped` goes from the first to the second. All places are UTF-16 units. (native/mac/text.m does the same.)
#include <stdlib.h>
#include <string.h>

#include "common.h"

typedef struct {
  uint16_t *at;
  int64_t n;
} units;
struct vui_ime {
  int on, wrote; // `wrote`: the program said something else than what is here
  // The program's text around the caret, from `start` in the whole of it; `knows` 0: it told nothing of it.
  int knows;
  units context;
  int64_t start;
  vui_span selection;
  units marked; // what is being composed; `n` 0: nothing is
  vui_span marked_selection;
};
static const vui_span NONE = {-1, -1};
static int64_t least(int64_t a, int64_t b) { return a < b ? a : b; }
static int64_t most(int64_t a, int64_t b) { return a > b ? a : b; }

static vui_ime *of(vui_window *w) {
  if (!w->ime) w->ime = calloc(1, sizeof *w->ime);
  return w->ime;
}
void vui_ime_closed(vui_window *w) {
  if (w->ime) {
    free(w->ime->context.at);
    free(w->ime->marked.at);
  }
  free(w->ime);
  w->ime = NULL;
}

// --- UTF-8 and UTF-16.

// How many bytes follow the first one of a character; -1: none begins with it.
static int following(uint8_t first) {
  return first < 0x80 ? 0 : first < 0xC2 || first > 0xF4 ? -1 : first < 0xE0 ? 1 : first < 0xF0 ? 2 : 3;
}
// Whether `second` may follow `first`: else it is a longer way to write a character, half of a pair, or beyond the last one.
static int follows(uint8_t first, uint8_t second) {
  uint8_t low = first == 0xE0 ? 0xA0 : first == 0xF0 ? 0x90 : 0x80, high = first == 0xED ? 0x9F : first == 0xF4 ? 0x8F : 0xBF;
  return second >= low && second <= high;
}
// What is no UTF-8 becomes U+FFFD, one for as much as a character could have begun with, as Unicode advises.
static units units_of(const char *text) {
  const uint8_t *s = (const uint8_t *)text;
  units u = {malloc(2 * strlen(text) + 2), 0}; // never more units than bytes
  while (*s) {
    uint8_t first = *s++;
    int more = following(first);
    uint32_t c = more > 0 ? first & (0x3Fu >> more) : first;
    if (more > 0 && !follows(first, *s)) more = -1;
    for (; more > 0 && (*s & 0xC0) == 0x80; more--) c = c << 6 | (*s++ & 0x3F);
    if (more) c = 0xFFFD;
    if (c > 0xFFFF) u.at[u.n++] = (uint16_t)(0xD800 + ((c - 0x10000) >> 10));
    u.at[u.n++] = (uint16_t)(c > 0xFFFF ? 0xDC00 + (c & 0x3FF) : c);
  }
  return u;
}
// From malloc. Half of a pair becomes U+FFFD.
static char *text_of(const uint16_t *u, int64_t n) {
  char *text = malloc((size_t)n * 3 + 1), *t = text;
  for (int64_t i = 0; i < n; i++) {
    uint32_t c = u[i];
    if (c >= 0xD800 && c < 0xDC00 && i + 1 < n && u[i + 1] >= 0xDC00 && u[i + 1] < 0xE000)
      c = 0x10000 + ((c - 0xD800) << 10) + (u[++i] - 0xDC00u);
    else if (c >= 0xD800 && c < 0xE000) c = 0xFFFD;
    int more = c < 0x80 ? 0 : c < 0x800 ? 1 : c < 0x10000 ? 2 : 3;
    *t++ = (char)(more ? (0xFF00u >> (more + 1) & 0xFF) | c >> (6 * more) : c);
    while (more--) *t++ = (char)(0x80 | (c >> (6 * more) & 0x3F));
  }
  *t = 0;
  return text;
}
char *vui_valid(const char *text) {
  units u = units_of(text);
  char *valid = text_of(u.at, u.n);
  free(u.at);
  return valid;
}
int64_t vui_units_in(const char *text, int64_t bytes) {
  int64_t n = 0;
  for (int64_t i = 0; i < bytes && text[i]; i++) {
    uint8_t c = (uint8_t)text[i];
    n += c >= 0xF0 ? 2 : (c & 0xC0) != 0x80;
  }
  return n;
}
// `u` with `s` in the place of `from` to `to`.
static units with(units u, int64_t from, int64_t to, units s) {
  units r = {malloc((size_t)(u.n - (to - from) + s.n) * 2 + 2), u.n - (to - from) + s.n};
  if (from) memcpy(r.at, u.at, (size_t)from * 2);
  if (s.n) memcpy(r.at + from, s.at, (size_t)s.n * 2);
  if (u.n > to) memcpy(r.at + from + s.n, u.at + to, (size_t)(u.n - to) * 2);
  return r;
}

// --- What the program is told. While a key's events are held they wait here.

static vui_event *held;
static int holding, holds, held_room;
static void emit(vui_event e) {
  if (holding && holds == held_room) held = realloc(held, sizeof *held * (size_t)(held_room = 2 * held_room + 16));
  if (holding) held[holds++] = e;
  else vui_push(e);
  vui_wake(NULL);
}
static void commit(vui_window *w, units s, vui_span r) {
  vui_event e = vui_event_of(w, VUI_COMMIT);
  e.text = text_of(s.at, s.n);
  e.c = (int32_t)r.from;
  e.d = (int32_t)r.to;
  emit(e);
}
static void compose(vui_window *w, vui_span clause, vui_span r) {
  const vui_ime *m = w->ime;
  vui_event e = vui_event_of(w, VUI_COMPOSE);
  e.text = text_of(m->marked.at, m->marked.n);
  e.a = (int32_t)m->marked_selection.from;
  e.b = (int32_t)m->marked_selection.to;
  e.c = (int32_t)r.from;
  e.d = (int32_t)r.to;
  e.x = (double)clause.from;
  e.y = (double)clause.to;
  emit(e);
}

// --- Places.

static vui_span clip(vui_span r, int64_t low, int64_t high) {
  int64_t from = most(least(r.from, high), low);
  return (vui_span){from, most(least(r.to, high), from)};
}
// `r` as far as it lies in the text the input method was told of; none when it lies nowhere in it.
static vui_span known(const vui_ime *m, vui_span r) {
  int64_t end = m->start + m->context.n + (m->marked.n ? m->marked.n - (m->selection.to - m->selection.from) : 0);
  if (r.from < 0 || r.from > end || (r.from < m->start && r.to <= m->start)) return NONE;
  return clip(r, m->start, end);
}
static int64_t mapped_place(const vui_ime *m, int64_t at, int64_t inside) {
  int64_t first = m->selection.from, after = first + m->marked.n;
  if (!m->marked.n || at <= first) return at;
  return at < after ? inside : at - after + m->selection.to;
}
// `r`, a known range of the input method's text, in the program's: none when the program told nothing of its text.
static vui_span mapped(const vui_ime *m, vui_span r) {
  if (!m->knows || r.from < 0) return NONE;
  int64_t from = mapped_place(m, r.from, m->selection.from);
  return (vui_span){from, most(mapped_place(m, r.to, m->selection.to), from)};
}
// A range inside what is being composed changes that part of it only: `s` then becomes the whole, and the answer is
// where the given `s` starts in it.
static int64_t splice(const vui_ime *m, units *s, vui_span *r) {
  int64_t first = m->selection.from;
  if (!m->marked.n || r->from < first || r->to > first + m->marked.n) return 0;
  units whole = with(m->marked, r->from - first, r->to - first, *s);
  free(s->at);
  *s = whole;
  int64_t at = r->from - first;
  *r = NONE;
  return at;
}
// The program's text once `s` took the place of `r` in it (none: of the selection), with the caret after `s`. The
// program does the same when it reads the event; until then the input method is answered from here.
static void insert(vui_ime *m, units s, vui_span r) {
  if (!m->knows) return;
  vui_span at = r.from < 0 ? m->selection : r;
  units now = with(m->context, at.from - m->start, at.to - m->start, s);
  free(m->context.at);
  m->context = now;
  m->selection = (vui_span){at.from + s.n, at.from + s.n};
}
static void mark(vui_ime *m, units s, vui_span selected) {
  free(m->marked.at);
  m->marked = s;
  m->marked_selection = s.n ? selected : (vui_span){0, 0};
}

// --- What an input method says.

int vui_ime_on(vui_window *w) { return w->ime && w->ime->on; }
int vui_ime_wrote(vui_window *w) {
  int wrote = w->ime && w->ime->wrote;
  if (wrote) w->ime->wrote = 0;
  return wrote;
}
int vui_ime_composes(vui_window *w) { return w->ime && w->ime->marked.n > 0; }
vui_span vui_ime_selection(vui_window *w) { return of(w)->selection; }

void vui_told_insert(vui_window *w, const char *text, vui_span r) {
  vui_ime *m = of(w);
  if (!m->on) return;
  units s = units_of(text);
  r = known(m, r);
  splice(m, &s, &r);
  vui_span replace = mapped(m, r);
  if (m->marked.n) {
    mark(m, (units){0}, NONE);
    compose(w, NONE, NONE);
  }
  insert(m, s, replace);
  if (s.n || replace.to > replace.from) commit(w, s, replace);
  free(s.at);
}
void vui_told_mark(vui_window *w, const char *text, vui_span selected, vui_span clause, vui_span r) {
  vui_ime *m = of(w);
  if (!m->on) return;
  units s = units_of(text);
  selected = selected.from < 0 ? (vui_span){s.n, s.n} : clip(selected, 0, s.n);
  r = known(m, r);
  int64_t at = splice(m, &s, &r);
  selected.from += at;
  selected.to += at;
  if (clause.from >= 0) clause = (vui_span){clause.from + at, clause.to + at};
  vui_span replace = mapped(m, r);
  if (!m->marked.n && !s.n && replace.to <= replace.from) {
    free(s.at);
    return;
  }
  if (replace.from >= 0) insert(m, (units){0}, replace);
  mark(m, s, selected);
  compose(w, clause, replace);
}
void vui_told_unmark(vui_window *w) {
  if (!vui_ime_composes(w)) return;
  char *text = text_of(w->ime->marked.at, w->ime->marked.n);
  vui_told_insert(w, text, NONE);
  free(text);
}

// A place of the program's text that is known and cuts no letter in two: one in the middle goes to the letter's start.
static int64_t whole(const vui_ime *m, int64_t at) {
  int64_t i = most(least(at, m->start + m->context.n), m->start) - m->start;
  const uint16_t *u = m->context.at;
  if (i > 0 && i < m->context.n && u[i - 1] >= 0xD800 && u[i - 1] < 0xDC00 && u[i] >= 0xDC00 && u[i] < 0xE000) i--;
  return m->start + i;
}
void vui_told_select(vui_window *w, vui_span r) {
  vui_ime *m = of(w);
  if (!m->on || !m->knows || r.from < 0 || r.to < 0) return;
  vui_told_unmark(w);
  vui_span s = {whole(m, r.from), whole(m, r.to)};
  // (Here at once, so that the system is answered with it before the program has read the event.)
  m->selection = (vui_span){least(s.from, s.to), most(s.from, s.to)};
  vui_event e = vui_event_of(w, VUI_SELECT);
  e.c = (int32_t)s.from;
  e.d = (int32_t)s.to;
  emit(e);
}

// The place `n` steps before (`n` < 0) or after `at` in what is known of the text, and never between the two halves of a letter.
static int64_t stepped(const vui_ime *m, int64_t at, int64_t n, int points) {
  const uint16_t *u = m->context.at;
  int64_t i = at - m->start, end = m->context.n, back = n < 0;
  #define PAIR(i) ((i) > 0 && (i) < end && u[(i) - 1] >= 0xD800 && u[(i) - 1] < 0xDC00 && u[i] >= 0xDC00 && u[i] < 0xE000)
  for (; n < 0 && i > 0; n++) i -= points && PAIR(i - 1) ? 2 : 1;
  for (; n > 0 && i < end; n--) i += points && PAIR(i + 1) ? 2 : 1;
  if (PAIR(i)) i += back ? -1 : 1;
  #undef PAIR
  return m->start + i;
}
void vui_told_delete(vui_window *w, int64_t before, int64_t after, int points) {
  vui_ime *m = of(w);
  if (!m->on) return;
  vui_told_unmark(w);
  if (!m->knows) {
    vui_event e = vui_event_of(w, VUI_EDIT);
    for (int i = 0; i < 64 && i < after; i++) e.a = VUI_EDIT_DELETE_FORWARD, emit(e);
    for (int i = 0; i < 64 && i < before; i++) e.a = VUI_EDIT_DELETE_BACK, emit(e);
    return;
  }
  vui_span s = m->selection;
  int64_t to = stepped(m, s.to, most(after, 0), points), from = stepped(m, s.from, -most(before, 0), points);
  // The later one first, so that the other's places hold.
  if (to > s.to) vui_told_insert(w, "", (vui_span){s.to, to});
  if (from < s.from) vui_told_insert(w, "", (vui_span){from, s.from});
}

char *vui_ime_around(vui_window *w, int64_t room, vui_span *selected) {
  const vui_ime *m = of(w);
  if (!m->knows) return NULL;
  // No more than three bytes a unit, with room for the other halves of two pairs. What is cut off is as far from the caret
  // as may be.
  int64_t n = least(m->context.n, most(room / 3 - 2, 0)), caret = m->selection.to - m->start;
  int64_t from = most(least(caret - n / 2, m->context.n - n), 0);
  if (m->selection.to - m->selection.from > n / 2) return NULL;
  const uint16_t *u = m->context.at;
  if (from > 0 && u[from] >= 0xDC00 && u[from] < 0xE000) from--, n++;
  if (n && from + n < m->context.n && u[from + n - 1] >= 0xD800 && u[from + n - 1] < 0xDC00) n++;
  int64_t places[2] = {m->selection.from, m->selection.to};
  for (int i = 0; i < 2; i++) {
    char *before = text_of(u + from, places[i] - m->start - from);
    places[i] = (int64_t)strlen(before);
    free(before);
  }
  *selected = (vui_span){places[0], places[1]};
  return text_of(u + from, n);
}
char *vui_ime_text(vui_window *w, vui_span r, vui_span *got) {
  const vui_ime *m = of(w);
  units all = with(m->context, m->marked.n ? m->selection.from - m->start : 0,
                   m->marked.n ? m->selection.to - m->start : 0, m->marked);
  *got = r.from < 0 ? NONE : clip(r, m->start, m->start + all.n);
  char *text = got->to > got->from ? text_of(all.at + got->from - m->start, got->to - got->from) : NULL;
  free(all.at);
  return text;
}
vui_span vui_ime_marked(vui_window *w) {
  const vui_ime *m = of(w);
  return m->marked.n ? (vui_span){m->selection.from, m->selection.from + m->marked.n} : NONE;
}
vui_span vui_ime_selected(vui_window *w) {
  const vui_ime *m = of(w);
  if (!m->marked.n) return m->selection;
  return (vui_span){m->selection.from + m->marked_selection.from, m->selection.from + m->marked_selection.to};
}

int vui_key_through(vui_window *w, int32_t code, int32_t action, int32_t mods, int (*ask)(vui_window *w)) {
  int composing = vui_ime_composes(w);
  holding = 1;
  holds = 0;
  int given_back = ask(w);
  holding = 0;
  // A key that nothing was said about was the input method's own; shortcuts alone it may leave without a word.
  int silent = !given_back && !holds;
  int ours = silent ? (mods & VUI_SHORTCUT) != 0 : composing ? given_back : !vui_ime_composes(w);
  if (ours && !composing) vui_told_key(w, code, action, mods, NULL);
  for (int i = 0; i < holds; i++) vui_push(held[i]);
  if (ours && composing) vui_told_key(w, code, action, mods, NULL);
  vui_wake(NULL);
  return ours;
}

void vui_window_set_text_input(vui_window *w, int32_t on, double x, double y, double width, double height,
                               const char *text, int64_t start, int64_t from, int64_t to) {
  vui_ime *m = of(w);
  if (!on) {
    mark(m, (units){0}, NONE);
    vui_forget_text(w);
  }
  int was = m->on;
  m->on = on != 0;
  w->caret[0] = x;
  w->caret[1] = y;
  w->caret[2] = width;
  w->caret[3] = height;
  vui_ime old = *m;
  m->knows = on && start >= 0;
  m->context = m->knows ? units_of(text) : (units){0};
  m->start = m->knows ? start : 0;
  m->selection = m->knows ? clip((vui_span){from, to}, start, start + m->context.n) : (vui_span){0, 0};
  m->wrote |= was != m->on || old.knows != m->knows || old.start != m->start || old.context.n != m->context.n ||
              memcmp(&old.selection, &m->selection, sizeof old.selection) ||
              (m->context.n && memcmp(old.context.at, m->context.at, (size_t)m->context.n * 2));
  free(old.context.at);
  w->on->text(w);
}
