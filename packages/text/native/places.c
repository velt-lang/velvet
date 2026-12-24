// Where a line may end, whatever the OS: at a newline, between words, and at a hyphen inside one.
#include "breaker.h"

int32_t vb_grapheme_end(const breaker *b, int32_t i) {
  do i++;
  while (i < b->length && !begins(b, i));
  return least_of(i, b->length);
}

int32_t vb_grapheme_before(const breaker *b, int32_t i, int32_t least) {
  do i--;
  while (i > least && !begins(b, i));
  return most_of(i, least);
}

int32_t vb_newline_after(breaker *b, int32_t start, int32_t *stop) {
  const uint16_t *u = b->u;
  int32_t i = start;
  while (i < b->length && !vtext_ends_line(u[i])) i++;
  *stop = i;
  b->line = b->known = start;
  b->after = i + 1 < b->length && u[i] == '\r' && u[i + 1] == '\n' ? i + 2 : i < b->length ? i + 1 : i;
  if (b->marks[start] & WHOLE) {
    b->from = start;
    b->to = b->after;
  }
  return b->after;
}

// Looks for places to break from `known` on, always in the same stretches of the text, however wide the lines are.
static void learn(breaker *b, int32_t after) {
  if (b->marks[b->known] & LEARNED) {
    while (b->known < after && b->marks[b->known] & LEARNED) b->known++;
    return;
  }
  int32_t from = most_of(b->line, b->known - MARGIN), to = b->known;
  while (from > b->line && !begins(b, from)) from--;
  to = after - to > CHUNK + MARGIN ? to + CHUNK + MARGIN : after;
  while (to < after && !begins(b, to)) to++;
  int32_t past = to < after ? to - MARGIN : after;
  uint8_t *found = calloc((size_t)(to - from) + 1, 1);
  vtext_marks(b->u + from, to - from, b->source->language, VTEXT_BREAK, found);
  for (int32_t i = b->known; i < past; i++) b->marks[i] |= (found[i - from] & VTEXT_BREAK) | LEARNED;
  free(found);
  b->known = past;
}

bool vb_ends_at(breaker *b, int32_t at, int32_t after) {
  if (parts_words(b->u[at]) || !begins(b, at)) return false;
  if (parts_words(b->u[at - 1])) return true;
  while (at >= b->known && b->known < after) learn(b, after);
  return b->marks[at] & VTEXT_BREAK;
}

int32_t vb_hung(const breaker *b, int32_t end, int32_t stop, int32_t after) {
  while (end < stop && parts_words(b->u[end]) && begins(b, end + 1)) end++;
  return end < stop ? end : after;
}

void vb_word_at(const breaker *b, int32_t at, int32_t start, int32_t stop, int32_t *first, int32_t *past) {
  *first = *past = at;
  while (*first > start && at - *first < WORD && in_word(b->u[*first - 1])) --*first;
  while (*past < stop && *past - at < WORD && in_word(b->u[*past])) ++*past;
}

int32_t vb_hyphen_before(breaker *b, int32_t at, int32_t first, int32_t past) {
  if (at <= first || at >= past) return -1;
  if (b->first != first || b->past != past) {
    memset(b->hyphens, 0, sizeof b->hyphens);
    vtext_marks(b->u + first, past - first, b->source->language, VTEXT_HYPHEN, b->hyphens);
    b->first = first;
    b->past = past;
  }
  for (int32_t k = at - 1; k > first; k--) {
    if (b->hyphens[k - first] & VTEXT_HYPHEN) return k;
  }
  return -1;
}
