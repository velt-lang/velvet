// heapcount (internal): the counter. `src/lib.velt` declares it.
#ifndef VHEAP_COUNT_H
#define VHEAP_COUNT_H
#include <stdint.h>

/// How often this program took memory, or had a block made larger or smaller, on any thread.
int64_t vheap_taken(void);

#endif
