// text.h on DirectWrite: fonts, and glyphs as pixels. A point is DirectWrite's own unit, 1/96 inch.
#define COBJMACROS
#define INITGUID
#include <windows.h>
#include <dwrite_2.h>

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "../text.h"
#include "fonts.h"

// Fonts by number; kept for the process's life, as DirectWrite's factory is.
typedef struct {
  char *family;
  int32_t weight, italic;
  double size;
  IDWriteFontFace *face;
  DWRITE_FONT_METRICS metrics;
} face;

static face *fonts;
static int32_t font_count, font_room;
static IDWriteFactory2 *factory;
static IDWriteFontCollection *installed;

static void start(void) {
  if (factory) return;
  // (Every Windows since 8.1 has it. Without it there is no text at all, and nothing to go on with.)
  if (FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, &IID_IDWriteFactory2, (IUnknown **)&factory)) ||
      FAILED(IDWriteFactory2_GetSystemFontCollection(factory, &installed, FALSE))) {
    abort();
  }
}

static IDWriteFontFamily *family_named(const WCHAR *name) {
  UINT32 index = 0;
  BOOL there = FALSE;
  IDWriteFontFamily *f = NULL;
  if (FAILED(IDWriteFontCollection_FindFamilyName(installed, name, &index, &there)) || !there) return NULL;
  return SUCCEEDED(IDWriteFontCollection_GetFontFamily(installed, index, &f)) ? f : NULL;
}

static IDWriteFontFamily *family_of(const char *name) {
  WCHAR wide[256];
  IDWriteFontFamily *f = NULL;
  if (!strcmp(name, "monospace")) f = family_named(L"Consolas");
  else if (name[0] && MultiByteToWideChar(CP_UTF8, 0, name, -1, wide, 256)) f = family_named(wide);
  if (!f) f = family_named(L"Segoe UI");
  // A Windows whose own font was taken away: any font is better than none.
  if (!f) IDWriteFontCollection_GetFontFamily(installed, 0, &f);
  return f;
}

static IDWriteFontFace *face_of(const char *name, int32_t weight, int32_t italic) {
  IDWriteFontFamily *family = family_of(name);
  IDWriteFont *font = NULL;
  IDWriteFontFace *out = NULL;
  int32_t w = weight < 100 ? 100 : weight > 900 ? 900 : weight;
  if (!family) abort();
  IDWriteFontFamily_GetFirstMatchingFont(family, (DWRITE_FONT_WEIGHT)w, DWRITE_FONT_STRETCH_NORMAL,
                                         italic ? DWRITE_FONT_STYLE_ITALIC : DWRITE_FONT_STYLE_NORMAL, &font);
  if (font) {
    IDWriteFont_CreateFontFace(font, &out);
    IDWriteFont_Release(font);
  }
  IDWriteFontFamily_Release(family);
  if (!out) abort();
  return out;
}

int32_t vtext_font(const char *family, double size, int32_t weight, int32_t italic) {
  for (int32_t i = 0; i < font_count; i++) {
    const face *f = &fonts[i];
    if (f->size == size && f->weight == weight && f->italic == italic && !strcmp(f->family, family)) return i;
  }
  start();
  if (font_count == font_room) {
    font_room = font_room ? font_room * 2 : 16;
    fonts = realloc(fonts, (size_t)font_room * sizeof *fonts);
  }
  face *f = &fonts[font_count];
  *f = (face){.family = strdup(family), .weight = weight, .italic = italic, .size = size};
  f->face = face_of(family, weight, italic);
  IDWriteFontFace_GetMetrics(f->face, &f->metrics);
  return font_count++;
}

// Any number may come: the system's font stands for one that was never given out.
static const face *font_at(int32_t font) {
  if (font < 0 || font >= font_count) font = vtext_font("", 14, 400, 0);
  return &fonts[font];
}

void vtext_font_glyphs(int32_t font, const uint32_t *characters, int32_t count, uint16_t *glyphs, float *advances) {
  const face *f = font_at(font);
  double unit = f->size / f->metrics.designUnitsPerEm;
  DWRITE_GLYPH_METRICS *m = calloc((size_t)count + 1, sizeof *m);
  memset(glyphs, 0, (size_t)count * sizeof *glyphs);
  IDWriteFontFace_GetGlyphIndices(f->face, characters, (UINT32)count, glyphs);
  IDWriteFontFace_GetDesignGlyphMetrics(f->face, glyphs, (UINT32)count, m, FALSE);
  for (int32_t i = 0; i < count; i++) advances[i] = (float)(m[i].advanceWidth * unit);
  free(m);
}

vtext_metrics vtext_font_metrics(int32_t font) {
  const face *f = font_at(font);
  const DWRITE_FONT_METRICS *m = &f->metrics;
  double unit = f->size / m->designUnitsPerEm, thick = fmax(1, m->underlineThickness * unit);
  uint32_t blank = ' ';
  uint16_t glyph;
  float space;
  vtext_font_glyphs(font, &blank, 1, &glyph, &space);
  return (vtext_metrics){.ascent = m->ascent * unit,
                         .descent = m->descent * unit,
                         .leading = m->lineGap * unit,
                         .underline = -m->underlinePosition * unit,
                         .strike = m->xHeight * unit / 2 + thick / 2,
                         .thickness = thick,
                         .space = space};
}

static uint8_t *pixels;
static size_t pixels_room, pixels_size;

vtext_image vtext_raster(int32_t font, int32_t glyph, double scale, int32_t quarter, int32_t most) {
  if (!isfinite(scale) || scale <= 0) {
    pixels_size = 0;
    return (vtext_image){0};
  }
  const face *f = font_at(font);
  UINT16 index = (UINT16)glyph;
  FLOAT advance = 0;
  DWRITE_GLYPH_RUN run = {.fontFace = f->face, .fontEmSize = (FLOAT)(f->size * scale), .glyphCount = 1,
                          .glyphIndices = &index, .glyphAdvances = &advance};
  IDWriteGlyphRunAnalysis *a = NULL;
  RECT box = {0};
  vtext_image out = {0};
  pixels_size = 0;
  // No hinting: a glyph looks the same at each quarter of a pixel, and is as wide as the layout says.
  if (FAILED(IDWriteFactory2_CreateGlyphRunAnalysis(factory, &run, NULL, DWRITE_RENDERING_MODE_NATURAL_SYMMETRIC,
                                                    DWRITE_MEASURING_MODE_NATURAL, DWRITE_GRID_FIT_MODE_DISABLED,
                                                    DWRITE_TEXT_ANTIALIAS_MODE_GRAYSCALE, (FLOAT)quarter * 0.25f, 0,
                                                    &a))) {
    return out;
  }
  // (With grey antialiasing this kind of texture has a byte of coverage a pixel.)
  if (SUCCEEDED(IDWriteGlyphRunAnalysis_GetAlphaTextureBounds(a, DWRITE_TEXTURE_ALIASED_1x1, &box)) &&
      box.right > box.left && box.bottom > box.top && (int64_t)box.right - box.left <= most &&
      (int64_t)box.bottom - box.top <= most) {
    size_t size = (size_t)(box.right - box.left) * (size_t)(box.bottom - box.top);
    if (size > pixels_room) {
      free(pixels);
      pixels = malloc(size);
      pixels_room = pixels ? size : 0;
    }
    if (pixels && SUCCEEDED(IDWriteGlyphRunAnalysis_CreateAlphaTexture(a, DWRITE_TEXTURE_ALIASED_1x1, &box, pixels, (UINT32)size))) {
      pixels_size = size;
      out = (vtext_image){.width = box.right - box.left, .height = box.bottom - box.top, .left = box.left, .top = box.top};
    }
  }
  IDWriteGlyphRunAnalysis_Release(a);
  return out;
}

void vtext_raster_copy(uint8_t *into, int64_t bytes) {
  if (pixels_size) memcpy(into, pixels, (size_t)bytes < pixels_size ? (size_t)bytes : pixels_size);
}
