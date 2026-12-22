// Graphemes, between the files of this folder.
#ifndef VTEXT_BREAKS_H
#define VTEXT_BREAKS_H

#include <stdbool.h>
#include <stdint.h>

// For each index of the text and its end: a grapheme starts there. To be freed.
bool *vtext_graphemes(const uint16_t *u, int32_t length);

#endif
