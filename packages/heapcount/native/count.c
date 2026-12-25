// heapcount (internal): the allocator of a program that counts, instead of mimalloc.
//
// Velt's programs allocate through these functions of mimalloc's. A library's object is linked only for a
// name nothing else has: as they are all here, mimalloc stays out, and no allocation can be missed. Were one
// not here, the linker would say that the others are there twice.
#include "count.h"
#include "heap.h"

#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>

static _Atomic int64_t taken, there, bytes;

int64_t vheap_taken(void) { return atomic_load_explicit(&taken, memory_order_relaxed); }

int64_t vheap_there(void) { return atomic_load_explicit(&there, memory_order_relaxed); }

int64_t vheap_bytes(void) { return atomic_load_explicit(&bytes, memory_order_relaxed); }

/// So many blocks and bytes more are there, or fewer.
static void stand(int64_t blocks, int64_t more) {
  atomic_fetch_add_explicit(&there, blocks, memory_order_relaxed);
  atomic_fetch_add_explicit(&bytes, more, memory_order_relaxed);
}

static void count(void) { atomic_fetch_add_explicit(&taken, 1, memory_order_relaxed); }

void *mi_malloc_aligned(size_t size, size_t alignment) {
  count();
  void *p = vheap_take(size, alignment);
  if (p) stand(1, (int64_t)size);
  return p;
}

void *mi_malloc(size_t size) { return mi_malloc_aligned(size, 16); }

void *mi_zalloc_aligned(size_t size, size_t alignment) {
  void *p = mi_malloc_aligned(size, alignment);
  return p ? memset(p, 0, size) : NULL;
}

void *mi_zalloc(size_t size) { return mi_zalloc_aligned(size, 16); }

void *mi_realloc_aligned(void *p, size_t size, size_t alignment) {
  if (!p) return mi_malloc_aligned(size, alignment);
  count();
  size_t had = vheap_size(p);
  void *q = vheap_resize(p, size, alignment);
  if (q) stand(0, (int64_t)size - (int64_t)had);
  return q;
}

void *mi_realloc(void *p, size_t size) { return mi_realloc_aligned(p, size, 16); }

void mi_free(void *p) {
  if (!p) return;
  stand(-1, -(int64_t)vheap_size(p));
  vheap_free(p);
}

void mi_option_set_default(int option, long value) {
  (void)option;
  (void)value;
}

void mi_collect(bool force) { (void)force; }
