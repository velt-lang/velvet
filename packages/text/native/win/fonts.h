// What shape.c needs of fonts.c.
#ifndef VTEXT_WIN_FONTS_H
#define VTEXT_WIN_FONTS_H

#include <stdint.h>

// The glyphs of `count` characters in a face, 0 for one it lacks, and how wide each is, in points.
void vtext_face_glyphs(int32_t face, double size, const uint32_t *characters, int32_t count, uint16_t *glyphs,
                       float *advances);

#endif
