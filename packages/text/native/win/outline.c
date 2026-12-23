// text (internal): large glyphs as pixels. DirectWrite draws nothing at all of one of more than some hundred pixels, so
// these are drawn here from the font's outlines: how much of each pixel lies inside.
#include "win.h"

#include <d2d1.h>
#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

// A curve's straight parts stay this near to it, in pixels.
static const float CLOSE = 0.05f;

// DirectWrite tells an outline to a sink. This one lives on the stack for one call, so nobody counts.
typedef struct {
  ID2D1SimplifiedGeometrySink sink;
  vtext_outline *to;
  float x, y;  // of the glyph's origin
  D2D1_POINT_2F first, at;
} pencil;
static pencil *of(ID2D1SimplifiedGeometrySink *s) { return (pencil *)((char *)s - offsetof(pencil, sink)); }

static HRESULT WINAPI query(IUnknown *s, REFIID id, void **out) {
  bool known = IsEqualGUID(id, &IID_IUnknown) || IsEqualGUID(id, &IID_ID2D1SimplifiedGeometrySink);
  *out = known ? s : NULL;
  return known ? S_OK : E_NOINTERFACE;
}
static ULONG WINAPI count(IUnknown *s) { return (void)s, 1; }
static void WINAPI fill(ID2D1SimplifiedGeometrySink *s, D2D1_FILL_MODE mode) { (void)s, (void)mode; }
static void WINAPI flags(ID2D1SimplifiedGeometrySink *s, D2D1_PATH_SEGMENT f) { (void)s, (void)f; }

static void line_to(pencil *p, D2D1_POINT_2F b) {
  vtext_outline *o = p->to;
  if (o->count == o->room) {
    o->room = o->room ? o->room * 2 : 256;
    o->lines = realloc(o->lines, (size_t)o->room * sizeof *o->lines);
  }
  o->lines[o->count++] = (vtext_edge){p->at.x + p->x, p->at.y + p->y, b.x + p->x, b.y + p->y};
  p->at = b;
}
static void WINAPI begin(ID2D1SimplifiedGeometrySink *s, D2D1_POINT_2F start, D2D1_FIGURE_BEGIN how) {
  (void)how;
  of(s)->first = of(s)->at = start;
}
static void WINAPI lines(ID2D1SimplifiedGeometrySink *s, const D2D1_POINT_2F *points, UINT n) {
  for (UINT i = 0; i < n; i++) line_to(of(s), points[i]);
}
static void WINAPI curves(ID2D1SimplifiedGeometrySink *s, const D2D1_BEZIER_SEGMENT *all, UINT n) {
  pencil *p = of(s);
  for (UINT i = 0; i < n; i++) {
    D2D1_POINT_2F a = p->at, b = all[i].point1, c = all[i].point2, d = all[i].point3;
    float bend = fmaxf(hypotf(a.x - 2 * b.x + c.x, a.y - 2 * b.y + c.y), hypotf(b.x - 2 * c.x + d.x, b.y - 2 * c.y + d.y));
    int32_t parts = (int32_t)fminf(ceilf(sqrtf(bend * 0.75f / CLOSE)), 1000);
    for (int32_t k = 1; k < parts; k++) {
      float t = (float)k / (float)parts, u = 1 - t;
      float ka = u * u * u, kb = 3 * u * u * t, kc = 3 * u * t * t, kd = t * t * t;
      line_to(p, (D2D1_POINT_2F){a.x * ka + b.x * kb + c.x * kc + d.x * kd, a.y * ka + b.y * kb + c.y * kc + d.y * kd});
    }
    line_to(p, d);
  }
}
static void WINAPI finish(ID2D1SimplifiedGeometrySink *s, D2D1_FIGURE_END how) {
  (void)how;
  line_to(of(s), of(s)->first);
}
static HRESULT WINAPI done(ID2D1SimplifiedGeometrySink *s) { return (void)s, S_OK; }
static const ID2D1SimplifiedGeometrySinkVtbl calls = {{query, count, count}, fill, flags, begin, lines, curves, finish, done};

vtext_outline vtext_outline_of(const DWRITE_GLYPH_RUN *run, float x, float y, RECT *box) {
  vtext_outline o = {0};
  pencil p = {.sink = {&calls}, .to = &o, .x = x, .y = y};
  HRESULT told = IDWriteFontFace_GetGlyphRunOutline(run->fontFace, run->fontEmSize, run->glyphIndices, run->glyphAdvances,
                                                    run->glyphOffsets, run->glyphCount, run->isSideways, run->bidiLevel & 1,
                                                    &p.sink);
  if (FAILED(told)) o.count = 0;
  float left = INFINITY, top = INFINITY, right = -INFINITY, bottom = -INFINITY;
  for (int32_t i = 0; i < o.count; i++) {
    vtext_edge e = o.lines[i];
    left = fminf(left, fminf(e.x0, e.x1)), right = fmaxf(right, fmaxf(e.x0, e.x1));
    top = fminf(top, fminf(e.y0, e.y1)), bottom = fmaxf(bottom, fmaxf(e.y0, e.y1));
  }
  bool any = left < right && top < bottom && right - left < 1e6f && bottom - top < 1e6f;
  *box = (RECT){0};
  if (any) *box = (RECT){(LONG)floorf(left), (LONG)floorf(top), (LONG)ceilf(right), (LONG)ceilf(bottom)};
  return o;
}

// Adds the part of an edge that is in one row of pixels, `x0` to `x1` and `high` tall (below 0: upwards). Each pixel of
// `row` gets how much more of it is inside than of the one before.
static void add_edge(float *row, float x0, float x1, float high) {
  if (x0 > x1) {
    float swap = x0;
    x0 = x1;
    x1 = swap;
  }
  int32_t from = (int32_t)floorf(x0), to = (int32_t)ceilf(x1);
  if (to <= from + 1) {
    float outside = (x0 + x1) / 2 - (float)from;
    row[from] += high * (1 - outside);
    row[from + 1] += high * outside;
    return;
  }
  // Over several pixels: what lies to the right of the edge, pixel by pixel.
  float slope = high / (x1 - x0), before = 0;
  for (int32_t i = from; i < to; i++) {
    float a = fmaxf(x0, (float)i), b = fminf(x1, (float)i + 1);
    float inside = slope * ((b - a) * ((a + b) / 2 - x0) + (b - x0) * ((float)i + 1 - b));
    row[i] += inside - before;
    before = inside;
  }
  row[to] += high - before;
}

void vtext_outline_draw(const vtext_outline *o, vtext_image image, uint8_t *into) {
  enum { ROWS = 64 };  // so many at a time: a picture of the largest size would take 256 MB else
  size_t wide = (size_t)image.width + 2;
  float *sums = malloc(ROWS * wide * sizeof *sums);
  for (int32_t top = 0; top < image.height; top += ROWS) {
    int32_t rows = min(ROWS, image.height - top);
    memset(sums, 0, ROWS * wide * sizeof *sums);
    for (int32_t i = 0; i < o->count; i++) {
      vtext_edge e = o->lines[i];
      float sign = 1, x0 = e.x0, y0 = e.y0, x1 = e.x1, y1 = e.y1;
      if (y0 > y1) sign = -1, x0 = e.x1, y0 = e.y1, x1 = e.x0, y1 = e.y0;
      x0 -= (float)image.left, x1 -= (float)image.left;
      y0 -= (float)(image.top + top), y1 -= (float)(image.top + top);
      if (y0 == y1 || y1 <= 0 || y0 >= (float)rows) continue;
      float slope = (x1 - x0) / (y1 - y0), most = (float)image.width;
      for (int32_t y = max((int32_t)floorf(y0), 0); y < rows && (float)y < y1; y++) {
        float a = fmaxf(y0, (float)y), b = fminf(y1, (float)y + 1);
        float xa = fminf(fmaxf(x0 + (a - y0) * slope, 0), most), xb = fminf(fmaxf(x0 + (b - y0) * slope, 0), most);
        add_edge(sums + (size_t)y * wide, xa, xb, sign * (b - a));
      }
    }
    for (int32_t y = 0; y < rows; y++) {
      const float *row = sums + (size_t)y * wide;
      uint8_t *out = into + (size_t)(top + y) * (size_t)image.width;
      float sum = 0;
      // (Contours that lie over each other count once.)
      for (int32_t x = 0; x < image.width; x++) {
        sum += row[x];
        out[x] = (uint8_t)lroundf(fminf(fabsf(sum), 1) * 255);
      }
    }
  }
  free(sums);
}
