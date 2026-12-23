// Between raster.c and colour.c.
#ifndef VTEXT_LINUX_RASTER_H
#define VTEXT_LINUX_RASTER_H

#include "fonts.h"

// The picture of a glyph that is a drawing in colour; all 0 when it is none.
vtext_image vt_painted_box(const vt_face *f, int32_t glyph, double pixels);
bool vt_paint(const vt_face *f, int32_t glyph, double pixels, vtext_image image, uint8_t *into, int64_t row);

#endif
