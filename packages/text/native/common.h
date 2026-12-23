// What the text layer's files share, whatever the OS.
#ifndef VTEXT_COMMON_H
#define VTEXT_COMMON_H

#include "system.h"

// The UTF-16 units of well-formed UTF-8, `*length` of them, for the caller to free. A U+FEFF at the start
// stays: the systems' own functions take it for a mark of the encoding and drop it, and every index after
// it would be one too low.
uint16_t *vtext_utf16(const char *text, int64_t bytes, int32_t *length);

// White space that hangs over the end of a wrapped line; src/space.velt `isSpace` is the same.
bool vtext_is_space(uint16_t c);

// Ends a line; a paragraph too, with its direction, but for \v, \f and U+2028.
bool vtext_ends_line(uint16_t c);
bool vtext_ends_paragraph(uint16_t c);

// Controls and marks that show nothing: a grapheme each, whatever follows (UAX 29, GB4 and GB5).
bool vtext_is_control(uint16_t c);

// `vtext_marks` of a whole text, of `which` VTEXT_GRAPHEME, VTEXT_SEGMENT and VTEXT_WORD, with the rules for graphemes that
// not every system keeps. To be freed.
uint8_t *vtext_marked(const uint16_t *u, int32_t length, int32_t which);

// A size that fonts can have, for any number.
double vtext_sane(double size);

#endif
