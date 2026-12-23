// A text counted in characters, as AT-SPI does, and what of it changed (field.h).
#include "field.h"

#include <stdlib.h>
#include <string.h>

static int begins(char c) { return ((unsigned char)c & 0xC0) != 0x80; }
static int units_of(char c) { return (unsigned char)c >= 0xF0 ? 2 : 1; } // of the character that begins with it

// The byte at which character `at` begins.
static size_t byte_of(const char *text, long at) {
  size_t i = 0;
  if (at <= 0) return 0;
  for (; text[i]; i++) if (begins(text[i]) && at-- == 0) return i;
  return i;
}
long field_count(const char *text) {
  long many = 0;
  for (; *text; text++) many += begins(*text);
  return many;
}
long field_from_units(const char *text, long units) {
  long at = 0;
  for (; *text; text++) {
    if (!begins(*text)) continue;
    units -= units_of(*text);
    if (units < 0) break;
    at++;
  }
  return at;
}
long field_to_units(const char *text, long at) {
  long units = 0;
  size_t end = byte_of(text, at);
  for (size_t i = 0; i < end; i++) if (begins(text[i])) units += units_of(text[i]);
  return units;
}
static int decode(const char *at) {
  const unsigned char *b = (const unsigned char *)at;
  int more = b[0] >= 0xF0 ? 3 : b[0] >= 0xE0 ? 2 : b[0] >= 0xC0 ? 1 : 0;
  int c = more ? b[0] & (0x3F >> more) : b[0];
  for (int i = 1; i <= more && b[i]; i++) c = c << 6 | (b[i] & 0x3F);
  return c;
}
int field_character(const char *text, long at) { return at < 0 ? 0 : decode(text + byte_of(text, at)); }
char *field_part(const char *text, long from, long to) {
  size_t a = byte_of(text, from), b = byte_of(text, to), bytes = b > a ? b - a : 0;
  char *part = malloc(bytes + 1);
  if (!part) abort();
  memcpy(part, text + a, bytes);
  part[bytes] = 0;
  return part;
}

static int *characters(const char *text, long *many) {
  int *all = malloc((strlen(text) + 1) * sizeof *all);
  if (!all) abort();
  *many = 0;
  for (; *text; text++) if (begins(*text)) all[(*many)++] = decode(text);
  return all;
}
field_change field_changed(const char *was, const char *is, long caret) {
  long a, b, same = 0, end = 0;
  int *old = characters(was, &a), *now = characters(is, &b);
  while (same < a && same < b && old[same] == now[same]) same++;
  while (end < a - same && end < b - same && old[a - 1 - end] == now[b - 1 - end]) end++;
  field_change c = {.at = same, .removed = a - same - end, .added = b - same - end};
  // One more "l" in "hello" may be any of the three: it is the one before the caret, where it was typed. Taken away it
  // was where the caret is.
  long there = caret - c.added, moved = c.removed ? c.removed : c.added;
  const int *in = c.removed ? old : now;
  if (caret >= 0 && !(c.removed && c.added) && there >= 0 && there < same &&
      !memcmp(in + there, in + there + moved, (size_t)(same - there) * sizeof *in)) {
    c.at = there;
  }
  free(old);
  free(now);
  return c;
}
char *field_replaced(const char *text, long from, long to, const char *with) {
  size_t a = byte_of(text, from), b = byte_of(text, to), more = strlen(with), rest;
  if (b < a) b = a;
  rest = strlen(text + b) + 1;
  char *all = malloc(a + more + rest);
  if (!all) abort();
  memcpy(all, text, a);
  memcpy(all + a, with, more);
  memcpy(all + a + more, text + b, rest);
  return all;
}
