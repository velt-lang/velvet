// system.h on DirectWrite: faces, and glyphs as pixels. A point is DirectWrite's own unit, 1/96 inch.
#define COBJMACROS
#define INITGUID
#include <windows.h>
#include <dwrite_2.h>

#include <stdlib.h>
#include <string.h>

#include "../system.h"
#include "fonts.h"

static SRWLOCK one = SRWLOCK_INIT;
void vtext_lock(void) { AcquireSRWLockExclusive(&one); }
void vtext_unlock(void) { ReleaseSRWLockExclusive(&one); }

// Faces by number; kept for the process's life, as DirectWrite's factory is.
typedef struct {
  char *family;
  int32_t weight, italic;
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

// NULL when there is no such family.
static IDWriteFontFamily *family_of(const char *name) {
  WCHAR wide[256];
  IDWriteFontFamily *f = NULL;
  if (!_stricmp(name, "monospace")) return family_named(L"Consolas");
  if (!_stricmp(name, "serif")) return family_named(L"Times New Roman");
  if (!_stricmp(name, "sans-serif")) return family_named(L"Segoe UI");
  if (!_stricmp(name, "emoji")) return family_named(L"Segoe UI Emoji");
  if (name[0]) return MultiByteToWideChar(CP_UTF8, 0, name, -1, wide, 256) ? family_named(wide) : NULL;
  f = family_named(L"Segoe UI");
  // A Windows whose own font was taken away: any font is better than none.
  if (!f) IDWriteFontCollection_GetFontFamily(installed, 0, &f);
  return f;
}

static IDWriteFontFace *face_of(const char *name, int32_t weight, int32_t italic) {
  IDWriteFontFamily *family = family_of(name);
  IDWriteFont *font = NULL;
  IDWriteFontFace *out = NULL;
  if (!family) return NULL;
  IDWriteFontFamily_GetFirstMatchingFont(family, (DWRITE_FONT_WEIGHT)weight, DWRITE_FONT_STRETCH_NORMAL,
                                         italic ? DWRITE_FONT_STYLE_ITALIC : DWRITE_FONT_STYLE_NORMAL, &font);
  if (font) {
    IDWriteFont_CreateFontFace(font, &out);
    IDWriteFont_Release(font);
  }
  IDWriteFontFamily_Release(family);
  return out;
}

int32_t vtext_find(const char *family, int32_t weight, int32_t italic) {
  for (int32_t i = 0; i < font_count; i++) {
    const face *f = &fonts[i];
    if (f->weight == weight && f->italic == italic && !strcmp(f->family, family)) return i;
  }
  start();
  IDWriteFontFace *found = face_of(family, weight, italic);
  if (!found && !family[0]) abort();
  if (!found) return -1;
  if (font_count == font_room) {
    font_room = font_room ? font_room * 2 : 16;
    fonts = realloc(fonts, (size_t)font_room * sizeof *fonts);
  }
  face *f = &fonts[font_count];
  *f = (face){.family = _strdup(family), .weight = weight, .italic = italic, .face = found};
  IDWriteFontFace_GetMetrics(f->face, &f->metrics);
  return font_count++;
}

// Not yet (epic E13, task 3): a font collection of the files' own, asked before the system's.
int32_t vtext_add(const char *path) {
  (void)path;
  return 0;
}

// Any number may come: the system's font stands for one that was never given out.
static const face *font_at(int32_t number) {
  if (number < 0 || number >= font_count) number = vtext_find("", 400, 0);
  return &fonts[number];
}

void vtext_face_glyphs(int32_t number, double size, const uint32_t *characters, int32_t count, uint16_t *glyphs,
                       float *advances) {
  const face *f = font_at(number);
  double unit = size / f->metrics.designUnitsPerEm;
  DWRITE_GLYPH_METRICS *m = calloc((size_t)count + 1, sizeof *m);
  memset(glyphs, 0, (size_t)count * sizeof *glyphs);
  IDWriteFontFace_GetGlyphIndices(f->face, characters, (UINT32)count, glyphs);
  IDWriteFontFace_GetDesignGlyphMetrics(f->face, glyphs, (UINT32)count, m, FALSE);
  for (int32_t i = 0; i < count; i++) advances[i] = (float)(m[i].advanceWidth * unit);
  free(m);
}

vtext_metrics vtext_face_metrics(int32_t number, double size) {
  const face *f = font_at(number);
  const DWRITE_FONT_METRICS *m = &f->metrics;
  double unit = size / m->designUnitsPerEm;
  uint32_t blank = ' ';
  uint16_t glyph;
  float space;
  vtext_face_glyphs(number, size, &blank, 1, &glyph, &space);
  return (vtext_metrics){.ascent = m->ascent * unit,
                         .descent = m->descent * unit,
                         .leading = m->lineGap > 0 ? m->lineGap * unit : 0,
                         .underline = -m->underlinePosition * unit,
                         .thickness = m->underlineThickness * unit,
                         .x_height = (m->xHeight ? m->xHeight : m->ascent / 2) * unit,
                         .space = space};
}

// What draws a glyph, and the pixels it has: NULL when it draws nothing. `box` is a pixel larger on each side.
static IDWriteGlyphRunAnalysis *analysis_of(int32_t number, double size, int32_t glyph, double scale, int32_t quarter,
                                            RECT *box) {
  UINT16 index = (UINT16)glyph;
  FLOAT advance = 0;
  DWRITE_GLYPH_RUN run = {.fontFace = font_at(number)->face, .fontEmSize = (FLOAT)(size * scale), .glyphCount = 1,
                          .glyphIndices = &index, .glyphAdvances = &advance};
  IDWriteGlyphRunAnalysis *a = NULL;
  // No hinting: a glyph looks the same at each quarter of a pixel, and is as wide as the layout says.
  if (FAILED(IDWriteFactory2_CreateGlyphRunAnalysis(factory, &run, NULL, DWRITE_RENDERING_MODE_NATURAL_SYMMETRIC,
                                                    DWRITE_MEASURING_MODE_NATURAL, DWRITE_GRID_FIT_MODE_DISABLED,
                                                    DWRITE_TEXT_ANTIALIAS_MODE_GRAYSCALE, (FLOAT)quarter * 0.25f, 0,
                                                    &a))) {
    return NULL;
  }
  // (With grey antialiasing this kind of texture has a byte of coverage a pixel.)
  if (FAILED(IDWriteGlyphRunAnalysis_GetAlphaTextureBounds(a, DWRITE_TEXTURE_ALIASED_1x1, box)) ||
      box->right <= box->left || box->bottom <= box->top) {
    IDWriteGlyphRunAnalysis_Release(a);
    return NULL;
  }
  InflateRect(box, 1, 1);
  return a;
}

vtext_image vtext_glyph_box(int32_t number, double size, int32_t glyph, double scale, int32_t quarter) {
  RECT box = {0};
  IDWriteGlyphRunAnalysis *a = analysis_of(number, size, glyph, scale, quarter, &box);
  if (!a) return (vtext_image){0};
  IDWriteGlyphRunAnalysis_Release(a);
  int64_t width = (int64_t)box.right - box.left, height = (int64_t)box.bottom - box.top;
  if (width > VTEXT_MOST || height > VTEXT_MOST) return (vtext_image){0};
  return (vtext_image){.width = (int32_t)width, .height = (int32_t)height, .left = box.left, .top = box.top};
}

int32_t vtext_draw(int32_t number, double size, int32_t glyph, double scale, int32_t quarter, vtext_image image,
                   uint8_t *into, int64_t row) {
  RECT box = {0};
  IDWriteGlyphRunAnalysis *a = analysis_of(number, size, glyph, scale, quarter, &box);
  if (!a) return 0;
  // DirectWrite writes rows without padding: they are as wide as `row` says.
  bool plain = row == image.width;
  size_t bytes = (size_t)image.width * (size_t)image.height;
  HRESULT drawn = plain ? IDWriteGlyphRunAnalysis_CreateAlphaTexture(a, DWRITE_TEXTURE_ALIASED_1x1, &box, into,
                                                                     (UINT32)bytes)
                        : E_NOTIMPL;
  IDWriteGlyphRunAnalysis_Release(a);
  return SUCCEEDED(drawn);
}
