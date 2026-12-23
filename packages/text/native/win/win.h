// What this folder's files share: DirectWrite, and Windows' own ICU for what Unicode says of characters.
#ifndef VTEXT_WIN_H
#define VTEXT_WIN_H

#define COBJMACROS
#include <windows.h>
#include <dwrite_3.h>

#include "../common.h"

// --- fonts.c. Any number may come as a face: the system's font stands for one that was never given out.

IDWriteFactory6 *vtext_factory(void);
IDWriteFontFace5 *vtext_font_at(int32_t face);
// Makes the fonts of a file known to `vtext_find`, before the system's of the same name; 0 when it is no font. (system.h
// is to have it.)
int32_t vtext_add(const char *path);
// The glyphs of `count` characters, 0 for one that the face lacks.
void vtext_glyphs_of(int32_t face, const uint32_t *characters, int32_t count, uint16_t *glyphs);
// A face for the start of the text `from` in `source`, `length` long, that looks like `like`; `*length` becomes how far it
// goes and `*scale` how much larger it is to be. -1: no font has it.
int32_t vtext_fallback(IDWriteTextAnalysisSource *source, int32_t from, int32_t *length, int32_t like, float *scale);

// --- outline.c

typedef struct {
  float x0, y0, x1, y1;
} vtext_edge;
// Straight lines in pixels, y down; `lines` is to be freed.
typedef struct {
  vtext_edge *lines;
  int32_t count, room;
} vtext_outline;
// The outline of `run` at `x`, `y`, and the pixels it touches: none when it is empty.
vtext_outline vtext_outline_of(const DWRITE_GLYPH_RUN *run, float x, float y, RECT *box);
// Its coverage in all of `image`, a byte a pixel.
void vtext_outline_draw(const vtext_outline *outline, vtext_image image, uint8_t *into);

// --- marks.c

// The character at `i`, whose units are two when it is above U+FFFF.
uint32_t vtext_character(const uint16_t *u, int32_t length, int32_t i);
// The embedding levels (UAX 9) of a paragraph's units.
void vtext_levels(const uint16_t *u, int32_t length, bool rtl, uint8_t *into);
// White space at a line's end, which has the paragraph's direction (UAX 9, L1).
bool vtext_trails(uint16_t c);
// The letters before and after `i` join there, as Arabic's do.
bool vtext_joins(const uint16_t *u, int32_t length, int32_t i);
bool vtext_is_emoji(uint32_t c);

#endif
