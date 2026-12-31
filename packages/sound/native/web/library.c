// The browser's mixer has no C library: the few functions of it that our C and dr_libs call.
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// (memory.copy and memory.fill of WebAssembly: a compiler that made a call of these again would never end.)
void *memcpy(void *to, const void *from, size_t count) {
  __asm__("local.get %0\nlocal.get %1\nlocal.get %2\nmemory.copy 0, 0" ::"r"(to), "r"(from), "r"(count));
  return to;
}
void *memmove(void *to, const void *from, size_t count) { return memcpy(to, from, count); }
void *memset(void *to, int value, size_t count) {
  __asm__("local.get %0\nlocal.get %1\nlocal.get %2\nmemory.fill 0" ::"r"(to), "r"(value), "r"(count));
  return to;
}
int memcmp(const void *a, const void *b, size_t count) {
  const uint8_t *x = a, *y = b;
  for (size_t i = 0; i < count; i++) {
    if (x[i] != y[i]) {
      return x[i] - y[i];
    }
  }
  return 0;
}

// Right to the last bit but one of a double up to some thousand turns: more than any angle here.
double sin(double x) {
  const double PI = 3.14159265358979323846;
  const double turns = __builtin_nearbyint(x / PI);
  x = (x - turns * 3.141592653589793116) - turns * 1.2246467991473532e-16;
  const double z = x * x;
  double sum = 0;
  // Taylor's row from its end: 1 - z/(2*3) (1 - z/(4*5) (…)).
  for (int k = 20; k > 0; k -= 2) {
    sum = z / (k * (k + 1)) * (1 - sum);
  }
  return ((int64_t)turns & 1 ? -x : x) * (1 - sum);
}
float sinf(float x) { return (float)sin(x); }
float cosf(float x) { return (float)sin((double)x + 1.57079632679489661923); }

// Blocks that follow each other in memory, each behind 16 bytes of its own. Those given back are in a list by their place, and
// grow together. The memory of a page's program never gets smaller, so what is free is used first.
typedef struct block {
  struct block *next;
  size_t size; // with these 16 bytes, a multiple of 16
  size_t pad[2];
} block;
_Static_assert(sizeof(block) == 16, "what follows it is aligned for all kinds of numbers");
extern uint8_t __heap_base;
static uintptr_t top;
static block *empty;

void *malloc(size_t count) {
  if (count > 0x7fff0000u) {
    return NULL;
  }
  const size_t size = (count + sizeof(block) + 15) & ~(size_t)15;
  for (block **at = &empty; *at; at = &(*at)->next) {
    block *b = *at;
    if (b->size >= size) {
      if (b->size - size >= 64) {
        block *rest = (block *)((uint8_t *)b + size);
        *rest = (block){b->next, b->size - size, {0, 0}};
        b->size = size;
        *at = rest;
      } else {
        *at = b->next;
      }
      return b + 1;
    }
  }
  const uintptr_t at = top ? top : ((uintptr_t)&__heap_base + 15) & ~(uintptr_t)15;
  const uint64_t end = (uint64_t)at + size, has = (uint64_t)__builtin_wasm_memory_size(0) << 16;
  if (end > 0xffff0000u || (end > has && __builtin_wasm_memory_grow(0, (size_t)((end - has + 65535) >> 16)) == (size_t)-1)) {
    return NULL;
  }
  top = (uintptr_t)end;
  block *b = (block *)at;
  b->size = size;
  return b + 1;
}
static int meets(const block *a, const block *b) { return b && (const uint8_t *)a + a->size == (const uint8_t *)b; }
void free(void *at) {
  if (!at) {
    return;
  }
  block *b = (block *)at - 1, *before = NULL, *after = empty;
  while (after && after < b) {
    before = after;
    after = after->next;
  }
  b->next = after;
  if (meets(b, after)) {
    b->size += after->size;
    b->next = after->next;
  }
  if (before && meets(before, b)) {
    before->size += b->size;
    before->next = b->next;
  } else if (before) {
    before->next = b;
  } else {
    empty = b;
  }
}
void *calloc(size_t count, size_t each) {
  if (each && count > (size_t)-1 / each) {
    return NULL;
  }
  void *at = malloc(count * each);
  return at ? memset(at, 0, count * each) : NULL;
}
void *realloc(void *at, size_t count) {
  void *now = malloc(count);
  if (now && at) {
    const size_t had = ((block *)at - 1)->size - sizeof(block);
    memcpy(now, at, had < count ? had : count);
    free(at);
  }
  return now;
}
_Noreturn void abort(void) { __builtin_trap(); }
