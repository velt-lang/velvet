// heapcount (internal): where the counted memory comes from. Not from the names count.c takes the place of.
#ifndef VHEAP_OS_H
#define VHEAP_OS_H
#include <stddef.h>

/// `alignment`: a power of two. NULL: none left.
void *vheap_os_take(size_t size, size_t alignment);
/// Keeps what fits. `p` may be NULL; the block may have been taken with another alignment.
void *vheap_os_resize(void *p, size_t size, size_t alignment);
void vheap_os_free(void *p);

#endif
