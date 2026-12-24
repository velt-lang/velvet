// Tests: a tree for `heard_take` written by hand (native/common/heard.h), for the C programs that test it and the adapters.
#ifndef HEARD_BYTES_H
#define HEARD_BYTES_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../native/common/heard_tree.h"

// Not every program uses all of them.
#pragma GCC diagnostic ignored "-Wunused-function"

typedef struct {
  _Alignas(8) char all[1 << 16];
  size_t length;
} bytes;
static void put(bytes *b, const void *what, size_t length) {
  memcpy(b->all + b->length, what, length);
  b->length += length;
}
static void fill(bytes *b) {
  while (b->length % 8) b->all[b->length++] = 0;
}
static void put_text(bytes *b, const char *text) {
  uint32_t length = (uint32_t)strlen(text);
  put(b, &length, 4);
  put(b, text, length + 1);
  fill(b);
}
// From here on `b` is an update that has nothing yet; `finish` says at its end how many nodes it has.
static void begin(bytes *b) {
  memset(b, 0, sizeof *b);
  b->length = sizeof(heard_update);
}
static void finish(bytes *b, uint32_t nodes, int64_t root, int64_t focus) {
  heard_update u = {.version = HEARD_VERSION, .nodes = nodes, .root = root, .focus = focus};
  memcpy(b->all, &u, sizeof u);
}
// One node by hand, with a text or with others in it.
static void one(bytes *b, int64_t id, uint32_t role, uint32_t states, const char *text, const int64_t *in, uint32_t many) {
  size_t start = b->length;
  heard_node n = {.id = id, .role = role, .states = states};
  uint32_t count[2] = {many, 0};
  put(b, &n, sizeof n);
  if (many) n.parts |= HEARD_CHILDREN, put(b, count, 8), put(b, in, 8 * many);
  if (text) n.parts |= HEARD_TEXT, put_text(b, text);
  n.size = (uint32_t)(b->length - start);
  memcpy(b->all + start, &n, sizeof n);
}
// A paragraph by hand, each letter 10 wide, its lines 20 high.
static void paragraph(bytes *b, int64_t id, float y, const char *text, const int32_t *letters, uint32_t many, const int32_t *words,
                      uint32_t word_count, const int32_t *lines, uint32_t line_count) {
  size_t start = b->length;
  heard_node n = {.id = id, .role = HEARD_ROLE_paragraph, .x = 5, .y = y, .width = 100, .height = 20.0f * line_count};
  n.parts = HEARD_TEXT | HEARD_LETTERS | HEARD_WORDS | HEARD_LINES | HEARD_TOPS | HEARD_PLACES;
  put(b, &n, sizeof n);
  put_text(b, text);
  put(b, (uint32_t[]){many, 0}, 8), put(b, letters, 4 * many), fill(b);
  put(b, (uint32_t[]){word_count, 0}, 8), put(b, words, 4 * word_count), fill(b);
  put(b, (uint32_t[]){line_count, 0}, 8), put(b, lines, 4 * line_count), fill(b);
  put(b, (uint32_t[]){2 * line_count, 0}, 8);
  for (uint32_t i = 0; i < line_count; i++) put(b, (float[]){20.0f * i, 20}, 8);
  put(b, (uint32_t[]){2 * many, 0}, 8);
  uint32_t line = 0, first = 0;
  for (uint32_t i = 0; i < many; i++) {
    if (line + 1 < line_count && letters[i] >= lines[line + 1]) line++, first = i;
    put(b, (float[]){10.0f * (i - first), 10}, 8);
  }
  n.size = (uint32_t)(b->length - start);
  memcpy(b->all + start, &n, sizeof n);
}

#endif
