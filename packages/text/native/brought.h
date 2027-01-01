// The fonts whose bytes the program brought, by the families it named for them. Of common code, for one thread at a time.
#ifndef VTEXT_BROUGHT_H
#define VTEXT_BROUGHT_H

#include <stdbool.h>
#include <stdint.h>

// `vtext_add_font_bytes` of text.h.
int32_t vtext_bring(const uint8_t *bytes, int64_t size, int32_t index, const char *family, int32_t weight, int32_t least, int32_t most, bool italic);

// The face of such a family's member; -1: there is none of that name.
int32_t vtext_brought(const char *family, int32_t weight, int32_t italic);

#endif
