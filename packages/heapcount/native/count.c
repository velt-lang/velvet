// heapcount (internal): the allocator of a program that counts, instead of mimalloc.
//
// Velt's programs allocate through these functions of mimalloc's. A library's object is linked only for a
// name nothing else has: as they are all here, mimalloc stays out, and no allocation can be missed. Were one
// not here, the linker would say that the others are there twice.
#include "count.h"
#include "os.h"

#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>

static _Atomic int64_t taken, there;

int64_t vheap_taken(void) { return atomic_load_explicit(&taken, memory_order_relaxed); }

int64_t vheap_there(void) { return atomic_load_explicit(&there, memory_order_relaxed); }

static void count(void) { atomic_fetch_add_explicit(&taken, 1, memory_order_relaxed); }

void *mi_malloc_aligned(size_t size, size_t alignment) {
  count();
  void *p = vheap_os_take(size, alignment);
  if (p) atomic_fetch_add_explicit(&there, 1, memory_order_relaxed);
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
  return vheap_os_resize(p, size, alignment);
}

void *mi_realloc(void *p, size_t size) { return mi_realloc_aligned(p, size, 16); }

void mi_free(void *p) {
  if (p) atomic_fetch_sub_explicit(&there, 1, memory_order_relaxed);
  vheap_os_free(p);
}

void mi_option_set_default(int option, long value) {
  (void)option;
  (void)value;
}

void mi_collect(bool force) { (void)force; }
