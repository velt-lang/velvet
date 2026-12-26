// heapcount (internal): where the counted memory comes from. Not from the names count.c takes the place of.
#ifndef VHEAP_HEAP_H
#define VHEAP_HEAP_H
#include <stddef.h>

/// `alignment`: a power of two. NULL: none left.
void *vheap_take(size_t size, size_t alignment);
/// Keeps what fits. The block may have been taken with another alignment. NULL: none left, and `p` stays as it was.
void *vheap_resize(void *p, size_t size, size_t alignment);
void vheap_free(void *p);
/// So many bytes were asked for.
size_t vheap_size(void *p);

#endif
