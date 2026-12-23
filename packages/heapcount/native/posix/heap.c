// heapcount (internal): os.h on macOS and Linux.
#include "../os.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void *vheap_os_take(size_t size, size_t alignment) {
  // `malloc` gives 16; more is asked for where 128 bits or a cache line are.
  if (alignment <= 16) return malloc(size);
  void *p = NULL;
  return posix_memalign(&p, alignment, size ? size : 1) == 0 ? p : NULL;
}

void *vheap_os_resize(void *p, size_t size, size_t alignment) {
  void *q = realloc(p, size);
  if (!q || alignment <= 16 || (uintptr_t)q % alignment == 0) return q;
  void *r = vheap_os_take(size, alignment);
  if (r) {
    memcpy(r, q, size);
    free(q);
  }
  return r;
}

void vheap_os_free(void *p) { free(p); }
