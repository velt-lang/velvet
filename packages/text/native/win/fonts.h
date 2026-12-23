// What layout.c needs of fonts.c.
#ifndef VTEXT_WIN_FONTS_H
#define VTEXT_WIN_FONTS_H

#include <stdint.h>

// The glyphs of `count` characters of `font`, 0 for one it lacks, and how wide each is, in points.
void vtext_font_glyphs(int32_t font, const uint32_t *characters, int32_t count, uint16_t *glyphs, float *advances);

#endif
