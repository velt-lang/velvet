// heapcount (internal): the allocator of a program that counts, instead of mimalloc.
//
// Velt's programs allocate through these functions of mimalloc's. A library's object is linked only for a
// name nothing else has: as they are all here, mimalloc stays out, and no allocation can be missed. Were one
// not here, the linker would say that the others are there twice.
#include "count.h"

#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

static _Atomic int64_t taken;

int64_t vheap_taken(void) { return atomic_load_explicit(&taken, memory_order_relaxed); }

static void count(void) { atomic_fetch_add_explicit(&taken, 1, memory_order_relaxed); }

void *mi_malloc_aligned(size_t size, size_t alignment) {
  count();
  void *p = NULL;
  size_t least = alignment < sizeof(void *) ? sizeof(void *) : alignment;
  return posix_memalign(&p, least, size ? size : 1) == 0 ? p : NULL;
}

void *mi_malloc(size_t size) {
  count();
  return malloc(size);
}

void *mi_zalloc(size_t size) {
  count();
  return calloc(1, size);
}

void *mi_zalloc_aligned(size_t size, size_t alignment) {
  void *p = mi_malloc_aligned(size, alignment);
  return p ? memset(p, 0, size) : NULL;
}

void *mi_realloc(void *p, size_t size) {
  count();
  return realloc(p, size);
}

void *mi_realloc_aligned(void *p, size_t size, size_t alignment) {
  // `realloc` gives 16; more is asked for where 128 bits or a cache line are.
  if (alignment <= 16) {
    return mi_realloc(p, size);
  }
  void *q = realloc(p, size);
  if (!q || (uintptr_t)q % alignment == 0) {
    count();
    return q;
  }
  void *r = mi_malloc_aligned(size, alignment);
  if (r) {
    memcpy(r, q, size);
    free(q);
  }
  return r;
}

void mi_free(void *p) { free(p); }

void mi_option_set_default(int option, long value) {
  (void)option;
  (void)value;
}

void mi_collect(bool force) { (void)force; }
