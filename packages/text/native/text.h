// The text layer's C API: a string becomes glyphs with places, and a glyph becomes pixels. Each OS
// implements it with its own text system (native/mac: CoreText). One thread uses it.
#ifndef VTEXT_H
#define VTEXT_H

#include <stdint.h>

typedef struct vtext_layout vtext_layout;

typedef struct vtext_info {
  double width;     // the widest line's
  double height;    // of all lines
  double baseline;  // of the first line, from the top
  int32_t glyphs;
  int32_t lines;
} vtext_info;

// `x`, `y`: the glyph's origin on its baseline, from the layout's top left corner, in points.
// `cluster`: the UTF-16 index of the character it shows.
typedef struct vtext_glyph {
  int32_t font;
  int32_t glyph;
  int32_t cluster;
  float x;
  float y;
} vtext_glyph;

// A glyph's pixels: `left`, `top` from its origin (pixels, y down) to the image's corner. `color`:
// 1 when the pixels are RGBA (emoji), 0 when they are one byte of coverage each.
typedef struct vtext_image {
  int32_t width;
  int32_t height;
  int32_t left;
  int32_t top;
  int32_t color;
} vtext_image;

// A font's number, the same for the same arguments. `family`: "" is the system's UI font,
// "monospace" its fixed-width one. `weight`: 100 to 900. Never fails: an unknown family is the
// system's font.
int32_t vtext_font(const char *family, double size, int32_t weight, int32_t italic);

// `text` in lines at most `width` points wide (0 or less: one line).
vtext_layout *vtext_layout_new(const char *text, int64_t bytes, int32_t font, double width);
vtext_info vtext_layout_info(vtext_layout *l);
void vtext_layout_glyphs(vtext_layout *l, vtext_glyph *into);
void vtext_layout_free(vtext_layout *l);

// Draws a glyph `scale` pixels a point, `quarter` quarters of a pixel to the right of its origin;
// `vtext_raster_copy` then gives its pixels, rows without padding.
vtext_image vtext_raster(int32_t font, int32_t glyph, double scale, int32_t quarter);
void vtext_raster_copy(uint8_t *into, int64_t bytes);

#endif
