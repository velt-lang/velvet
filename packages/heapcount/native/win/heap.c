// heapcount (internal): os.h on Windows, where free() takes no block that was aligned. So each block says in front
// of itself where it begins and how large it is.
#include "../os.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
  void *whole;
  size_t size;
} head; // 16 bytes

void *vheap_os_take(size_t size, size_t alignment) {
  size_t to = alignment < 16 ? 16 : alignment, more = sizeof(head) + to;
  char *whole = size > SIZE_MAX - more ? NULL : malloc(size + more);
  if (!whole) return NULL;
  head *p = (head *)(((uintptr_t)whole + more) & ~(uintptr_t)(to - 1));
  p[-1] = (head){whole, size};
  return p;
}

void *vheap_os_resize(void *p, size_t size, size_t alignment) {
  void *q = vheap_os_take(size, alignment);
  if (!q || !p) return q;
  size_t had = ((head *)p)[-1].size;
  memcpy(q, p, had < size ? had : size);
  vheap_os_free(p);
  return q;
}

void vheap_os_free(void *p) {
  if (p) free(((head *)p)[-1].whole);
}
