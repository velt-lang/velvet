// brought.h: which of a family's fonts is meant is decided here, for all systems alike; they only open it.
#include "brought.h"

#include <stdlib.h>
#include <string.h>

#include "system.h"

typedef struct {
  char *family;
  const uint8_t *bytes; // also of the others of the same file
  int64_t size;
  int32_t index, weight, least, most;
  bool italic;
} member;
static member *members;
static int32_t count;

static char small(char c) { return c >= 'A' && c <= 'Z' ? (char)(c + 32) : c; }
static bool same_name(const char *a, const char *b) {
  while (*a && small(*a) == small(*b)) a++, b++;
  return small(*a) == small(*b);
}

// How far the member is from a wish, as CSS orders them: the slope first; then, of weights from 400 to 500, those up to 500, the lighter ones and the
// heavier ones; of lighter ones the lighter first, of heavier ones the heavier.
static int32_t distance(const member *m, int32_t weight, bool italic) {
  enum { SECOND = 1000, THIRD = 2000, SLOPE = 4000 };
  const int32_t off = weight < m->least ? m->least - weight : weight > m->most ? m->most - weight : 0;
  const int32_t slope = m->italic == italic ? 0 : SLOPE;
  if (!off) return slope;
  if (weight > 500) return slope + (off > 0 ? off : SECOND - off);
  if (off < 0) return slope + (weight < 400 ? 0 : SECOND) - off;
  return slope + off + (weight < 400 ? SECOND : m->least <= 500 ? 0 : THIRD);
}

static int32_t open_at(const member *m, int32_t weight, int32_t italic) {
  return vtext_open_bytes(&(vtext_font){.bytes = m->bytes, .size = m->size, .index = m->index, .light = m->most < 550, .upright = !m->italic}, weight, italic);
}

int32_t vtext_brought(const char *family, int32_t weight, int32_t italic) {
  const member *best = NULL;
  int32_t least = INT32_MAX;
  for (int32_t i = 0; i < count; i++) {
    if (!same_name(members[i].family, family)) continue;
    const int32_t off = distance(&members[i], weight, italic != 0);
    if (off < least) best = &members[i], least = off;
  }
  return best ? open_at(best, weight, italic) : -1;
}

int32_t vtext_bring(const uint8_t *bytes, int64_t size, int32_t index, const char *family, int32_t weight, int32_t least, int32_t most, bool italic) {
  const uint8_t *kept = NULL;
  for (int32_t i = 0; i < count; i++) {
    const member *m = &members[i];
    const bool its = m->size == size && !memcmp(m->bytes, bytes, (size_t)size);
    if (its) kept = m->bytes;
    if (!same_name(m->family, family)) continue;
    if (its && m->index == index) return 1;
    if (m->weight == weight && m->italic == italic) return -1;
  }
  uint8_t *own = NULL;
  if (!kept) {
    own = malloc((size_t)size);
    if (!own) return 0;
    kept = memcpy(own, bytes, (size_t)size);
  }
  member m = {.bytes = kept, .size = size, .index = index, .weight = weight, .least = least, .most = most, .italic = italic};
  if (open_at(&m, weight, italic) < 0) {
    free(own);
    return 0;
  }
  const size_t n = strlen(family) + 1;
  m.family = memcpy(malloc(n), family, n);
  members = realloc(members, (size_t)(count + 1) * sizeof *members);
  members[count++] = m;
  return 1;
}
