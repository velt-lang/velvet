// What Unicode says of characters and texts: from ICU, whose names carry its version, or by simple rules without it.
#ifndef VTEXT_LINUX_UNICODE_H
#define VTEXT_LINUX_UNICODE_H

#include <stdbool.h>
#include <stdint.h>

// The character at `i`, both halves of a pair, and where the next one is.
uint32_t vt_character(const uint16_t *u, int32_t length, int32_t i, int32_t *next);
// The embedding level of each unit of a paragraph (UAX 9), as in one line.
void vt_levels(const uint16_t *u, int32_t length, bool rtl, uint8_t *into);
// It is meant to be seen as an emoji where nothing says otherwise.
bool vt_is_emoji(uint32_t c);
// The letters on both sides of `i` are written joined.
bool vt_joins(const uint16_t *u, int32_t length, int32_t i);

#endif
