// heapcount (internal): heap.h, the same on each system. Each block says in front of itself where it begins and how large it
// is: Windows' free() takes no block that was aligned, and what other systems say of a block's size is what they made of it,
// some bytes more now and then, so no number to compare.
#include "heap.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
  void *whole;
  size_t size;
} head; // 16 bytes

void *vheap_take(size_t size, size_t alignment) {
  size_t to = alignment < 16 ? 16 : alignment, more = sizeof(head) + to;
  char *whole = size > SIZE_MAX - more ? NULL : malloc(size + more);
  if (!whole) return NULL;
  head *p = (head *)(((uintptr_t)whole + more) & ~(uintptr_t)(to - 1));
  p[-1] = (head){whole, size};
  return p;
}

void *vheap_resize(void *p, size_t size, size_t alignment) {
  void *q = vheap_take(size, alignment);
  if (!q) return NULL;
  size_t had = vheap_size(p);
  memcpy(q, p, had < size ? had : size);
  vheap_free(p);
  return q;
}

void vheap_free(void *p) {
  if (p) free(((head *)p)[-1].whole);
}

size_t vheap_size(void *p) { return ((head *)p)[-1].size; }
