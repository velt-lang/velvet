// system.h on DirectWrite: glyphs as pixels. A glyph in colour is a few plain ones on top of each other, each in a colour of
// the font's.
#include "win.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

// An em of more pixels is drawn from its outline. (Of an em of 1000 DirectWrite draws nothing, without a word.)
static const float LARGE = 256;

// What draws a run of one glyph, and the pixels it has: NULL when it draws nothing.
static IDWriteGlyphRunAnalysis *analysis_of(const DWRITE_GLYPH_RUN *run, float x, float y, RECT *box) {
  IDWriteGlyphRunAnalysis *a = NULL;
  *box = (RECT){0};
  if (run->fontEmSize > LARGE) return NULL;
  // No hinting: a glyph looks the same at each quarter of a pixel, and is as wide as the layout says.
  if (FAILED(IDWriteFactory2_CreateGlyphRunAnalysis((IDWriteFactory2 *)vtext_factory(), run, NULL,
                                                    DWRITE_RENDERING_MODE_NATURAL_SYMMETRIC, DWRITE_MEASURING_MODE_NATURAL,
                                                    DWRITE_GRID_FIT_MODE_DISABLED, DWRITE_TEXT_ANTIALIAS_MODE_GRAYSCALE, x,
                                                    y, &a)))
    return NULL;
  // (With grey antialiasing this kind of texture has a byte of coverage a pixel.)
  if (FAILED(IDWriteGlyphRunAnalysis_GetAlphaTextureBounds(a, DWRITE_TEXTURE_ALIASED_1x1, box)) ||
      box->right <= box->left || box->bottom <= box->top) {
    IDWriteGlyphRunAnalysis_Release(a);
    return NULL;
  }
  return a;
}

// The pixels that a run of one glyph has, none when it draws nothing.
static RECT box_of(const DWRITE_GLYPH_RUN *run, float x, float y) {
  RECT box;
  IDWriteGlyphRunAnalysis *a = analysis_of(run, x, y, &box);
  if (a) IDWriteGlyphRunAnalysis_Release(a);
  else free(vtext_outline_of(run, x, y, &box).lines);
  return box;
}

// A glyph ready to be drawn: `layers`, when it is one in colour.
typedef struct {
  UINT16 index;
  FLOAT advance;
  DWRITE_GLYPH_RUN run;
  IDWriteColorGlyphRunEnumerator *layers;
} drawn;
static void ready(drawn *d, int32_t face, double size, int32_t glyph, double scale) {
  IDWriteFontFace5 *font = vtext_font_at(face);
  *d = (drawn){.index = (UINT16)glyph};
  d->run = (DWRITE_GLYPH_RUN){.fontFace = (IDWriteFontFace *)font, .fontEmSize = (FLOAT)(size * scale), .glyphCount = 1,
                              .glyphIndices = &d->index, .glyphAdvances = &d->advance};
  if (IDWriteFontFace5_IsColorFont(font) &&
      FAILED(IDWriteFactory2_TranslateColorGlyphRun((IDWriteFactory2 *)vtext_factory(), 0, 0, &d->run, NULL,
                                                    DWRITE_MEASURING_MODE_NATURAL, NULL, 0, &d->layers)))
    d->layers = NULL; // a plain one of a font in colour
}
static const DWRITE_COLOR_GLYPH_RUN *next_layer(drawn *d) {
  BOOL more = FALSE;
  const DWRITE_COLOR_GLYPH_RUN *layer = NULL;
  if (FAILED(IDWriteColorGlyphRunEnumerator_MoveNext(d->layers, &more)) || !more) return NULL;
  return SUCCEEDED(IDWriteColorGlyphRunEnumerator_GetCurrentRun(d->layers, &layer)) ? layer : NULL;
}

vtext_image vtext_glyph_box(int32_t face, double size, int32_t glyph, double scale, int32_t quarter) {
  RECT box = {0};
  drawn d;
  ready(&d, face, size, glyph, scale);
  int32_t color = d.layers != NULL;
  if (color) {
    for (const DWRITE_COLOR_GLYPH_RUN *l; (l = next_layer(&d));) {
      RECT part = box_of(&l->glyphRun, l->baselineOriginX, l->baselineOriginY), before = box;
      UnionRect(&box, &before, &part);
    }
    IDWriteColorGlyphRunEnumerator_Release(d.layers);
  } else {
    box = box_of(&d.run, (float)quarter * 0.25f, 0);
  }
  // A clear pixel on each side.
  int64_t width = (int64_t)box.right - box.left + 2, height = (int64_t)box.bottom - box.top + 2;
  if (IsRectEmpty(&box) || width > VTEXT_MOST || height > VTEXT_MOST) return (vtext_image){0};
  return (vtext_image){.width = (int32_t)width, .height = (int32_t)height, .left = box.left - 1, .top = box.top - 1,
                       .color = color};
}

// The coverage of all of `image`, a byte a pixel, to be freed. NULL: it can't be done.
static uint8_t *coverage(const DWRITE_GLYPH_RUN *run, float x, float y, vtext_image image) {
  RECT box, all = {image.left, image.top, image.left + image.width, image.top + image.height};
  size_t bytes = (size_t)image.width * (size_t)image.height;
  uint8_t *c = calloc(bytes, 1);
  IDWriteGlyphRunAnalysis *a = analysis_of(run, x, y, &box);
  if (!a) {
    vtext_outline o = vtext_outline_of(run, x, y, &box);
    if (c) vtext_outline_draw(&o, image, c);
    free(o.lines);
    return c;
  }
  if (c && FAILED(IDWriteGlyphRunAnalysis_CreateAlphaTexture(a, DWRITE_TEXTURE_ALIASED_1x1, &all, c, (UINT32)bytes))) {
    free(c);
    c = NULL;
  }
  IDWriteGlyphRunAnalysis_Release(a);
  return c;
}

// Lays a layer, which covers `part`, over what is there: sRGB's own numbers, premultiplied.
static void lay(uint8_t *into, int64_t row, vtext_image image, vtext_image part, const uint8_t *cover, DWRITE_COLOR_F c) {
  const float parts[4] = {c.r * c.a, c.g * c.a, c.b * c.a, c.a};
  for (int32_t y = 0; y < part.height; y++) {
    uint8_t *to = into + (part.top - image.top + y) * row + (int64_t)(part.left - image.left) * 4;
    for (int32_t x = 0; x < part.width; x++, to += 4) {
      float a = (float)cover[(size_t)y * (size_t)part.width + (size_t)x] / 255;
      if (a == 0) continue;
      for (int k = 0; k < 4; k++) to[k] = (uint8_t)lroundf(parts[k] * a * 255 + (float)to[k] * (1 - c.a * a));
    }
  }
}

int32_t vtext_draw(int32_t face, double size, int32_t glyph, double scale, int32_t quarter, vtext_image image,
                   uint8_t *into, int64_t row) {
  drawn d;
  ready(&d, face, size, glyph, scale);
  if (!d.layers) {
    uint8_t *c = coverage(&d.run, (float)quarter * 0.25f, 0, image);
    for (int32_t y = 0; c && y < image.height; y++)
      memcpy(into + y * row, c + (size_t)y * (size_t)image.width, (size_t)image.width);
    free(c);
    return c != NULL;
  }
  for (const DWRITE_COLOR_GLYPH_RUN *l; (l = next_layer(&d));) {
    // Most layers cover a small part of the picture.
    RECT box = box_of(&l->glyphRun, l->baselineOriginX, l->baselineOriginY);
    if (IsRectEmpty(&box)) continue;
    vtext_image part = {.width = box.right - box.left, .height = box.bottom - box.top, .left = box.left, .top = box.top};
    uint8_t *c = coverage(&l->glyphRun, l->baselineOriginX, l->baselineOriginY, part);
    // 0xFFFF: in the text's own colour, which nobody knows here.
    if (c) lay(into, row, image, part, c, l->paletteIndex == 0xFFFF ? (DWRITE_COLOR_F){.a = 1} : l->runColor);
    free(c);
  }
  IDWriteColorGlyphRunEnumerator_Release(d.layers);
  return 1;
}
