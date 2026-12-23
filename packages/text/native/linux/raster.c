// system.h's pixels on FreeType: outlines as coverage; glyphs in colour as layers of outlines (COLR) or as pictures that the
// font has in some sizes (CBDT, sbix), which are scaled here. Those that are drawings (COLR version 1) are colour.c's.
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "raster.h"

// --- Outlines.

// Loads the glyph's outline as it is drawn: not hinted, its made-up weight and slant in it, `quarter` to the right.
static FT_Outline *outline_of(const vt_face *f, int32_t glyph, double pixels, int32_t quarter) {
  FT_Face d = f->draws;
  if (!(d->face_flags & FT_FACE_FLAG_SCALABLE) || !(pixels < 60000)) return NULL; // FreeType counts no larger ones
  if (FT_Set_Char_Size(d, 0, (FT_F26Dot6)lround(fmax(pixels * 64, 1)), 72, 72)) return NULL;
  if (FT_Load_Glyph(d, (FT_UInt)glyph, FT_LOAD_NO_HINTING | FT_LOAD_NO_BITMAP)) return NULL;
  if (d->glyph->format != FT_GLYPH_FORMAT_OUTLINE || !d->glyph->outline.n_points) return NULL;
  FT_Outline *o = &d->glyph->outline;
  if (f->bold) {
    FT_Pos much = (FT_Pos)lround(pixels * 64 / 24);
    // Level strokes get half as much, above and below alike: with none, Japanese looks as if it had serifs.
    FT_Outline_EmboldenXY(o, much, much / 2);
    FT_Outline_Translate(o, 0, -much / 4);
  }
  if (f->slanted) {
    static const FT_Matrix lean = {0x10000, 0x3666, 0, 0x10000}; // 12 degrees
    FT_Outline_Transform(o, &lean);
  }
  FT_Outline_Translate(o, quarter * 16, 0);
  return o;
}

// The pixels an outline touches, and one more on each side.
static vtext_image box_of(FT_Outline *o) {
  FT_BBox b;
  if (FT_Outline_Get_BBox(o, &b) || b.xMin >= b.xMax || b.yMin >= b.yMax) return (vtext_image){0};
  long left = (b.xMin >> 6) - 1, right = ((b.xMax + 63) >> 6) + 1, low = (b.yMin >> 6) - 1, high = ((b.yMax + 63) >> 6) + 1;
  if (right - left > VTEXT_MOST || high - low > VTEXT_MOST) return (vtext_image){0};
  return (vtext_image){.width = (int32_t)(right - left), .height = (int32_t)(high - low), .left = (int32_t)left,
                       .top = -(int32_t)high};
}

static bool cover(FT_Outline *o, vtext_image i, uint8_t *into, int64_t row) {
  FT_Outline_Translate(o, -(FT_Pos)i.left * 64, (FT_Pos)(i.top + i.height) * 64);
  FT_Bitmap to = {.rows = (unsigned)i.height, .width = (unsigned)i.width, .pitch = (int)row, .buffer = into,
                  .num_grays = 256, .pixel_mode = FT_PIXEL_MODE_GRAY};
  return !FT_Outline_Get_Bitmap(vt_freetype(), o, &to);
}

// --- Layers.

typedef struct layer {
  int32_t glyph;
  FT_Color color;
} layer;

// The glyph's next layer; `*it` starts as all 0.
static bool next_layer(const vt_face *f, int32_t glyph, FT_LayerIterator *it, layer *into) {
  FT_UInt of, index;
  if (!FT_HAS_COLOR(f->draws) || !FT_Get_Color_Glyph_Layer(f->draws, (FT_UInt)glyph, &of, &index, it)) return false;
  FT_Color *colors = NULL;
  FT_Palette_Data palette;
  into->glyph = (int32_t)of;
  into->color = (FT_Color){.alpha = 255}; // the text's colour
  if (index == 0xFFFF || FT_Palette_Data_Get(f->draws, &palette) || FT_Palette_Select(f->draws, 0, &colors) || !colors) return true;
  if (index < palette.num_palette_entries) into->color = colors[index];
  return true;
}

static vtext_image layers_box(const vt_face *f, int32_t glyph, double pixels) {
  FT_LayerIterator it = {0};
  layer l;
  vtext_image all = {0};
  while (next_layer(f, glyph, &it, &l)) {
    FT_Outline *o = outline_of(f, l.glyph, pixels, 0);
    vtext_image i = o ? box_of(o) : all;
    if (!o || !i.width) continue;
    if (!all.width) {
      all = i;
      continue;
    }
    int32_t right = all.left + all.width, low = all.top + all.height;
    if (i.left + i.width > right) right = i.left + i.width;
    if (i.top + i.height > low) low = i.top + i.height;
    if (i.left < all.left) all.left = i.left;
    if (i.top < all.top) all.top = i.top;
    all.width = right - all.left;
    all.height = low - all.top;
  }
  if (all.width > VTEXT_MOST || all.height > VTEXT_MOST) return (vtext_image){0};
  all.color = all.width > 0;
  return all;
}

static bool draw_layers(const vt_face *f, int32_t glyph, double pixels, vtext_image i, uint8_t *into, int64_t row) {
  uint8_t *part = malloc((size_t)i.width * (size_t)i.height);
  FT_LayerIterator it = {0};
  layer l;
  while (part && next_layer(f, glyph, &it, &l)) {
    FT_Outline *o = outline_of(f, l.glyph, pixels, 0);
    memset(part, 0, (size_t)i.width * (size_t)i.height);
    if (!o || !cover(o, i, part, i.width)) continue;
    for (int32_t y = 0; y < i.height; y++) {
      uint8_t *to = into + y * row;
      for (int32_t x = 0; x < i.width; x++, to += 4) {
        int alpha = (part[y * i.width + x] * l.color.alpha + 127) / 255;
        const int over[4] = {l.color.red, l.color.green, l.color.blue, 255};
        for (int k = 0; k < 4; k++) to[k] = (uint8_t)((over[k] * alpha + to[k] * (255 - alpha) + 127) / 255);
      }
    }
  }
  free(part);
  return part;
}

// --- Pictures.

// Loads the picture that is best for so many pixels an em: the next larger. Gives how much it must be scaled, or 0.
static double picture_of(const vt_face *f, int32_t glyph, double pixels) {
  FT_Face d = f->draws;
  if (!FT_HAS_COLOR(d) || !FT_HAS_FIXED_SIZES(d)) return 0;
  int best = 0;
  for (int i = 1; i < d->num_fixed_sizes; i++) {
    double its = (double)d->available_sizes[i].y_ppem / 64, now = (double)d->available_sizes[best].y_ppem / 64;
    if (now < pixels ? its > now : its >= pixels && its < now) best = i;
  }
  // The box is asked for just before the picture.
  static FT_Face face;
  static int32_t last = -1, size;
  if (face != d || last != glyph || size != best || d->glyph->format != FT_GLYPH_FORMAT_BITMAP) {
    last = -1;
    if (FT_Select_Size(d, best) || FT_Load_Glyph(d, (FT_UInt)glyph, FT_LOAD_COLOR)) return 0;
    face = d;
    last = glyph;
    size = best;
  }
  const FT_Bitmap *b = &d->glyph->bitmap;
  if (d->glyph->format != FT_GLYPH_FORMAT_BITMAP || b->pixel_mode != FT_PIXEL_MODE_BGRA || !b->width || !b->rows) return 0;
  return pixels * 64 / (double)d->available_sizes[best].y_ppem;
}

static vtext_image picture_box(const vt_face *f, double by) {
  const FT_GlyphSlot g = f->draws->glyph;
  // Scaling carries its edge as far as a pixel of the larger of the two is wide.
  double soft = fmax(by, 1) + 1;
  double left = floor(g->bitmap_left * by - soft), right = ceil((g->bitmap_left + (double)g->bitmap.width) * by + soft);
  double top = floor(-g->bitmap_top * by - soft), low = ceil((-g->bitmap_top + (double)g->bitmap.rows) * by + soft);
  if (!(right - left <= VTEXT_MOST && low - top <= VTEXT_MOST)) return (vtext_image){0};
  return (vtext_image){.width = (int32_t)(right - left), .height = (int32_t)(low - top), .left = (int32_t)left,
                       .top = (int32_t)top, .color = 1};
}

// How much each of `from` pixels counts for the pixel `at` of a row that is `by` times as long and begins `start` before it:
// as a tent, as wide as a pixel of the larger of the two.
static double weight(int32_t at, double start, double by, int32_t source) {
  double reach = by < 1 ? 1 / by : 1, middle = (at + 0.5 + start) / by, d = fabs(source + 0.5 - middle);
  return d < reach ? (1 - d / reach) / reach : 0;
}

static bool draw_picture(const vt_face *f, double by, vtext_image i, uint8_t *into, int64_t row) {
  const FT_GlyphSlot g = f->draws->glyph;
  const FT_Bitmap *b = &g->bitmap;
  double reach = by < 1 ? 1 / by : 1, dx = i.left - g->bitmap_left * by, dy = i.top + g->bitmap_top * by;
  int32_t high = (int32_t)b->rows, wide = (int32_t)b->width;
  // Row by row first, then column by column. Beside the picture is nothing.
  float *half = calloc((size_t)i.width * (size_t)high * 4, sizeof *half);
  if (!half) return false;
  for (int32_t x = 0; x < i.width; x++) {
    double middle = (x + 0.5 + dx) / by;
    int32_t first = (int32_t)fmax(floor(middle - reach - 0.5), 0), last = (int32_t)fmin(ceil(middle + reach - 0.5), wide - 1);
    for (int32_t k = first; k <= last; k++) {
      float w = (float)weight(x, dx, by, k);
      if (w == 0) continue;
      for (int32_t y = 0; y < high; y++) {
        const uint8_t *from = b->buffer + (ptrdiff_t)y * b->pitch + k * 4;
        float *to = half + ((size_t)y * (size_t)i.width + (size_t)x) * 4;
        to[0] += w * from[2];
        to[1] += w * from[1];
        to[2] += w * from[0];
        to[3] += w * from[3];
      }
    }
  }
  for (int32_t y = 0; y < i.height; y++) {
    double middle = (y + 0.5 + dy) / by;
    int32_t first = (int32_t)fmax(floor(middle - reach - 0.5), 0), last = (int32_t)fmin(ceil(middle + reach - 0.5), high - 1);
    for (int32_t x = 0; x < i.width; x++) {
      float sum[4] = {0};
      for (int32_t k = first; k <= last; k++) {
        float w = (float)weight(y, dy, by, k);
        const float *from = half + ((size_t)k * (size_t)i.width + (size_t)x) * 4;
        for (int c = 0; c < 4; c++) sum[c] += w * from[c];
      }
      uint8_t *to = into + y * row + x * 4;
      int alpha = (int)fminf(sum[3] + 0.5f, 255);
      for (int c = 0; c < 4; c++) to[c] = (uint8_t)fminf(sum[c] + 0.5f, (float)alpha);
    }
  }
  free(half);
  return true;
}

// ---

vtext_image vtext_glyph_box(int32_t face, double size, int32_t glyph, double scale, int32_t quarter) {
  const vt_face *f = vt_face_at(face);
  double pixels = size * scale;
  if (!f || !isfinite(pixels)) return (vtext_image){0};
  double by = picture_of(f, glyph, pixels);
  if (by > 0) return picture_box(f, by);
  vtext_image painted = vt_painted_box(f, glyph, pixels);
  if (painted.width) return painted;
  vtext_image colored = layers_box(f, glyph, pixels);
  if (colored.width) return colored;
  FT_Outline *o = outline_of(f, glyph, pixels, quarter);
  return o ? box_of(o) : (vtext_image){0};
}

int32_t vtext_draw(int32_t face, double size, int32_t glyph, double scale, int32_t quarter, vtext_image image,
                   uint8_t *into, int64_t row) {
  const vt_face *f = vt_face_at(face);
  if (!f) return 0;
  double pixels = size * scale;
  if (image.color) {
    double by = picture_of(f, glyph, pixels);
    if (by > 0) return draw_picture(f, by, image, into, row);
    if (vt_painted_box(f, glyph, pixels).width) return vt_paint(f, glyph, pixels, image, into, row);
    return draw_layers(f, glyph, pixels, image, into, row);
  }
  FT_Outline *o = outline_of(f, glyph, pixels, quarter);
  return o && cover(o, image, into, row);
}
