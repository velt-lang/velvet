// The view's own copy of the text that the user types into (copy.h).
#include "copy.h"

#include <stdlib.h>
#include <string.h>

typedef struct {
  uint16_t *at;
  int64_t n;
} units;

// UTF-8 as UTF-16. What is no UTF-8 becomes U+FFFD, one for each byte that fits nowhere.
static units units_of(const char *text) {
  const uint8_t *s = (const uint8_t *)text;
  units u = {malloc(2 * strlen(text) + 2), 0}; // never more units than bytes
  while (*s) {
    uint32_t c = *s;
    int more = c < 0x80 ? 0 : c >= 0xC2 && c < 0xE0 ? 1 : c >= 0xE0 && c < 0xF0 ? 2 : c >= 0xF0 && c < 0xF5 ? 3 : -1;
    int have = 0;
    while (have < more && (s[have + 1] & 0xC0) == 0x80) have++;
    uint32_t full = more > 0 ? c & (0x3Fu >> more) : c;
    for (int i = 1; i <= have; i++) full = full << 6 | (s[i] & 0x3Fu);
    static const uint32_t least[] = {0, 0x80, 0x800, 0x10000};
    if (more < 0 || have < more || full < least[more] || full > 0x10FFFF || (full >= 0xD800 && full < 0xE000)) full = 0xFFFD, more = 0;
    s += more + 1;
    if (full >= 0x10000) {
      full -= 0x10000;
      u.at[u.n++] = (uint16_t)(0xD800 + (full >> 10));
      full = 0xDC00 + (full & 0x3FF);
    }
    u.at[u.n++] = (uint16_t)full;
  }
  return u;
}

static int64_t within(int64_t at, int64_t low, int64_t high) { return at < low ? low : at > high ? high : at; }
static int high_half(uint16_t u) { return (u & 0xFC00) == 0xD800; }
static int low_half(uint16_t u) { return (u & 0xFC00) == 0xDC00; }

int64_t copy_end(const copy *c) { return c->start + c->count; }

int64_t copy_place(const copy *c, int64_t at) {
  int64_t i = within(at, c->start, copy_end(c)) - c->start;
  if (i > 0 && i < c->count && low_half(c->units[i]) && high_half(c->units[i - 1])) i--;
  return c->start + i;
}

static span known(const copy *c, span at) {
  span s = {copy_place(c, at.from), copy_place(c, at.to)};
  if (s.to < s.from) s.to = s.from;
  return s;
}

// Takes `u`. `hold`: 0 only says what is another.
static int told(copy *c, units u, int64_t start, int64_t from, int64_t to, int hold) {
  int same = c->units && u.n == c->count && start == c->start && !memcmp(u.at, c->units, 2 * (size_t)u.n);
  copy next = {.units = u.at, .count = u.n, .start = start, .composed = same ? c->composed : (span){-1, -1}};
  next.selected = known(&next, (span){from, to});
  int what = !same ? COPY_TEXT : next.selected.from != c->selected.from || next.selected.to != c->selected.to ? COPY_CARET : COPY_SAME;
  if (hold) {
    free(c->units);
    *c = next;
  } else {
    free(u.at);
  }
  return what;
}
int copy_against(const copy *c, const char *text, int64_t start, int64_t from, int64_t to) {
  copy only = *c;
  return told(&only, units_of(text), start, from, to, 0);
}
int copy_told(copy *c, const char *text, int64_t start, int64_t from, int64_t to) { return told(c, units_of(text), start, from, to, 1); }

void copy_free(copy *c) {
  free(c->units);
  *c = (copy){.selected = {0, 0}, .composed = {-1, -1}};
}

// Puts `text` in the place of `at`, and gives where it stands now.
static span put(copy *c, const char *text, span at) {
  units u = units_of(text);
  int64_t from = at.from - c->start, to = at.to - c->start, rest = c->count - to;
  uint16_t *next = malloc(2 * (size_t)(from + u.n + rest) + 2);
  if (from) memcpy(next, c->units, 2 * (size_t)from);
  memcpy(next + from, u.at, 2 * (size_t)u.n);
  if (rest) memcpy(next + from + u.n, c->units + to, 2 * (size_t)rest);
  free(c->units);
  free(u.at);
  c->units = next;
  c->count = from + u.n + rest;
  return (span){at.from, at.from + u.n};
}

span copy_type(copy *c, const char *text, span at) {
  span gone = known(c, at), now = put(c, text, gone);
  c->composed = (span){-1, -1};
  c->selected = (span){now.to, now.to};
  return gone;
}

span copy_compose(copy *c, const char *text, span at, span selected) {
  span gone = known(c, c->composed.from >= 0 ? c->composed : at.from >= 0 ? at : c->selected);
  span now = put(c, text, gone);
  c->composed = now.to > now.from ? now : (span){-1, -1};
  int64_t from = within(now.from + selected.from, now.from, now.to), to = within(now.from + selected.to, from, now.to);
  c->selected = selected.from < 0 ? (span){now.to, now.to} : known(c, (span){from, to});
  return gone;
}

void copy_settle(copy *c) { c->composed = (span){-1, -1}; }
void copy_select(copy *c, span at) { c->selected = known(c, at); }

char *copy_text(const copy *c, span at) {
  span s = known(c, at);
  char *out = malloc(3 * (size_t)(s.to - s.from) + 1), *o = out;
  for (int64_t i = s.from - c->start; i < s.to - c->start; i++) {
    uint32_t u = c->units[i];
    if (high_half(c->units[i]) && i + 1 < s.to - c->start && low_half(c->units[i + 1])) {
      u = 0x10000 + ((u & 0x3FF) << 10) + (c->units[++i] & 0x3FFu);
    } else if (high_half(c->units[i]) || low_half(c->units[i])) {
      u = 0xFFFD;
    }
    if (u < 0x80) {
      *o++ = (char)u;
      continue;
    }
    int more = u < 0x800 ? 1 : u < 0x10000 ? 2 : 3;
    *o++ = (char)((0xFF00u >> (more + 1) & 0xFF) | u >> (6 * more));
    while (more--) *o++ = (char)(0x80 | (u >> (6 * more) & 0x3F));
  }
  *o = 0;
  return out;
}
