// Glyphs in colour that their font describes as a drawing (COLR version 1): shapes, gradients, transforms and groups.
// HarfBuzz reads the drawing and says step by step what to do; this does it, on layers of premultiplied sRGB, as the
// format's description has it. HarfBuzz knows it from 7.0 on; before, such a glyph is a plain one.
#include <dlfcn.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "raster.h"

#define FUNCTIONS(X) \
  X(hb_ot_color_glyph_has_paint) X(hb_font_paint_glyph) X(hb_paint_funcs_create) X(hb_paint_funcs_set_push_transform_func) \
  X(hb_paint_funcs_set_pop_transform_func) X(hb_paint_funcs_set_push_clip_glyph_func) \
  X(hb_paint_funcs_set_push_clip_rectangle_func) X(hb_paint_funcs_set_pop_clip_func) X(hb_paint_funcs_set_color_func) \
  X(hb_paint_funcs_set_linear_gradient_func) X(hb_paint_funcs_set_radial_gradient_func) \
  X(hb_paint_funcs_set_sweep_gradient_func) X(hb_paint_funcs_set_push_group_func) X(hb_paint_funcs_set_pop_group_func) \
  X(hb_color_line_get_color_stops) X(hb_color_line_get_extend)
#define DEFINE(name) static __typeof__(name) *x_##name;
FUNCTIONS(DEFINE)

// x' = xx x + xy y + dx, y' = yx x + yy y + dy.
typedef struct matrix {
  double xx, yx, xy, yy, dx, dy;
} matrix;
typedef struct color {
  float part[4]; // red, green, blue, each times alpha; alpha
} color;

enum { DEEP = 64 };
typedef struct painter {
  const vt_face *f;
  int32_t wide, high;
  // What is pushed and not popped yet. Deeper ones are counted, and not drawn.
  matrix at[DEEP];      // the last: from the font's numbers to pixels, y down
  uint8_t *clip[DEEP];  // coverage, all of those before in it; the first is whole
  float *layer[DEEP];
  int transforms, clips, layers;
} painter;

static matrix times(matrix a, matrix b) {
  return (matrix){a.xx * b.xx + a.xy * b.yx, a.yx * b.xx + a.yy * b.yx, a.xx * b.xy + a.xy * b.yy,
                  a.yx * b.xy + a.yy * b.yy, a.xx * b.dx + a.xy * b.dy + a.dx, a.yx * b.dx + a.yy * b.dy + a.dy};
}
static bool turned_round(matrix m, matrix *into) {
  double d = m.xx * m.yy - m.xy * m.yx;
  if (!isfinite(d) || fabs(d) < 1e-12) return false;
  *into = (matrix){m.yy / d, -m.yx / d, -m.xy / d, m.xx / d, (m.xy * m.dy - m.yy * m.dx) / d, (m.yx * m.dx - m.xx * m.dy) / d};
  return true;
}
static size_t pixels_of(const painter *p) { return (size_t)p->wide * (size_t)p->high; }
static matrix here(const painter *p) { return p->at[p->transforms < DEEP ? p->transforms : DEEP - 1]; }
static uint8_t *clip_of(const painter *p) { return p->clips < DEEP ? p->clip[p->clips] : NULL; }
static float *layer_of(const painter *p) { return p->layers < DEEP ? p->layer[p->layers] : NULL; }

// --- Transforms and clips.

static void push_transform(hb_paint_funcs_t *s, void *data, float xx, float yx, float xy, float yy, float dx, float dy, void *u) {
  (void)s; (void)u;
  painter *p = data;
  matrix m = times(here(p), (matrix){(double)xx, (double)yx, (double)xy, (double)yy, (double)dx, (double)dy});
  if (++p->transforms < DEEP) p->at[p->transforms] = m;
}
static void pop_transform(hb_paint_funcs_t *s, void *data, void *u) {
  (void)s; (void)u;
  painter *p = data;
  if (p->transforms) p->transforms--;
}

// Pushes what `o`, in 64ths of pixels with y up, covers of what the last one does.
static void push_outline(painter *p, FT_Outline *o) {
  const uint8_t *before = clip_of(p);
  if (++p->clips >= DEEP) return;
  uint8_t *clip = p->clip[p->clips] = calloc(pixels_of(p) + 1, 1);
  if (!clip || !before || !o) return;
  FT_Bitmap to = {.rows = (unsigned)p->high, .width = (unsigned)p->wide, .pitch = p->wide, .buffer = clip, .num_grays = 256,
                  .pixel_mode = FT_PIXEL_MODE_GRAY};
  if (FT_Outline_Get_Bitmap(vt_freetype(), o, &to)) memset(clip, 0, pixels_of(p));
  for (size_t i = 0; i < pixels_of(p); i++) clip[i] = (uint8_t)((clip[i] * before[i] + 127) / 255);
}
// A point of the font's, in 64ths of a pixel from the picture's lower left corner. False when it is too far to count.
static bool place(const painter *p, matrix m, double x, double y, FT_Vector *into) {
  double px = m.xx * x + m.xy * y + m.dx, py = p->high - (m.yx * x + m.yy * y + m.dy);
  if (!(fabs(px) < 30000 && fabs(py) < 30000)) return false;
  *into = (FT_Vector){lround(px * 64), lround(py * 64)};
  return true;
}
static void push_clip_glyph(hb_paint_funcs_t *s, void *data, hb_codepoint_t glyph, hb_font_t *font, void *u) {
  (void)s; (void)u; (void)font;
  painter *p = data;
  FT_Face d = p->f->draws;
  FT_Outline *o = NULL;
  if (!FT_Load_Glyph(d, glyph, FT_LOAD_NO_SCALE | FT_LOAD_NO_BITMAP) && d->glyph->format == FT_GLYPH_FORMAT_OUTLINE) {
    o = &d->glyph->outline;
    matrix m = here(p);
    for (int i = 0; o && i < o->n_points; i++) {
      if (!place(p, m, (double)o->points[i].x * VT_FINE, (double)o->points[i].y * VT_FINE, &o->points[i])) o = NULL;
    }
  }
  push_outline(p, o);
}
static void push_clip_rectangle(hb_paint_funcs_t *s, void *data, float left, float low, float right, float high, void *u) {
  (void)s; (void)u;
  painter *p = data;
  const double corners[4][2] = {{(double)left, (double)low}, {(double)right, (double)low}, {(double)right, (double)high}, {(double)left, (double)high}};
  FT_Vector points[4];
  char tags[4] = {1, 1, 1, 1};
  short end = 3;
  matrix m = here(p);
  bool fits = true;
  for (int i = 0; i < 4; i++) fits = fits && place(p, m, corners[i][0], corners[i][1], &points[i]);
  FT_Outline o = {.n_contours = 1, .n_points = 4, .points = points, .tags = (void *)tags, .contours = (void *)&end};
  push_outline(p, fits ? &o : NULL);
}
static void pop_clip(hb_paint_funcs_t *s, void *data, void *u) {
  (void)s; (void)u;
  painter *p = data;
  if (!p->clips) return;
  if (p->clips < DEEP) {
    free(p->clip[p->clips]);
    p->clip[p->clips] = NULL;
  }
  p->clips--;
}

// --- Filling.

static color color_of(hb_color_t c, bool of_text) {
  // The text's colour is black here.
  float a = (float)(c & 0xFF) / 255;
  if (of_text) return (color){{0, 0, 0, a}};
  return (color){{(float)(c >> 8 & 0xFF) / 255 * a, (float)(c >> 16 & 0xFF) / 255 * a, (float)(c >> 24) / 255 * a, a}};
}
static void put(float *to, const color *c, uint8_t coverage) {
  float much = (float)coverage / 255, left = 1 - c->part[3] * much;
  for (int k = 0; k < 4; k++) to[k] = c->part[k] * much + to[k] * left;
}

enum { STOPS = 64, STEPS = 256 };
// A gradient's colours from its first stop to its last, and how it goes on.
typedef struct ramp {
  color steps[STEPS + 1];
  double first, last;
  hb_paint_extend_t extend;
} ramp;

static bool ramp_of(hb_color_line_t *line, ramp *r) {
  hb_color_stop_t stops[STOPS];
  unsigned count = STOPS;
  x_hb_color_line_get_color_stops(line, 0, &count, stops);
  if (!count) return false;
  if (count > STOPS) count = STOPS;
  // In order; there are few.
  for (unsigned i = 1; i < count; i++) {
    for (unsigned k = i; k > 0 && stops[k].offset < stops[k - 1].offset; k--) {
      hb_color_stop_t t = stops[k];
      stops[k] = stops[k - 1];
      stops[k - 1] = t;
    }
  }
  r->extend = x_hb_color_line_get_extend(line);
  r->first = (double)stops[0].offset;
  r->last = (double)stops[count - 1].offset;
  unsigned at = 0;
  for (int i = 0; i <= STEPS; i++) {
    double t = r->first + (r->last - r->first) * i / STEPS;
    while (at + 1 < count && (double)stops[at + 1].offset <= t) at++;
    color a = color_of(stops[at].color, stops[at].is_foreground);
    if (at + 1 < count) {
      color b = color_of(stops[at + 1].color, stops[at + 1].is_foreground);
      double apart = (double)stops[at + 1].offset - (double)stops[at].offset;
      float part = apart > 0 ? (float)fmin(fmax((t - (double)stops[at].offset) / apart, 0), 1) : 1;
      for (int k = 0; k < 4; k++) a.part[k] += (b.part[k] - a.part[k]) * part;
    }
    r->steps[i] = a;
  }
  return true;
}
static const color *ramp_at(const ramp *r, double t) {
  double wide = r->last - r->first;
  if (!(wide > 0)) return &r->steps[t < r->first ? 0 : STEPS];
  double at = (t - r->first) / wide;
  if (r->extend == HB_PAINT_EXTEND_REPEAT) at -= floor(at);
  else if (r->extend == HB_PAINT_EXTEND_REFLECT) at = 1 - fabs(at - 2 * floor(at / 2) - 1);
  return &r->steps[at > 0 ? (at < 1 ? (int)(at * STEPS + 0.5) : STEPS) : 0];
}

// What a gradient is at a place of the font's; NAN: nothing.
typedef struct gradient {
  int kind; // 0 linear, 1 radial, 2 sweep
  double x0, y0, r0, x1, y1, r1; // linear: from (x0, y0), `x1`, `y1` is what t grows by for each step; sweep: angles in r0, r1
} gradient;

static double gradient_at(const gradient *g, const ramp *r, double x, double y) {
  x -= g->x0;
  y -= g->y0;
  if (g->kind == 0) return x * g->x1 + y * g->y1;
  if (g->kind == 2) {
    double turn = atan2(y, x);
    if (turn < 0) turn += 2 * M_PI;
    // Between the two angles, in the turn that holds them.
    double wide = g->r1 - g->r0;
    return wide != 0 ? (turn - g->r0) / wide : turn < g->r0 ? -INFINITY : INFINITY;
  }
  // The larger circle of those through the place, whose radius isn't below 0: |c - t d| = r0 + t dr.
  double dx = g->x1 - g->x0, dy = g->y1 - g->y0, dr = g->r1 - g->r0;
  double a = dx * dx + dy * dy - dr * dr, b = x * dx + y * dy + g->r0 * dr, c = x * x + y * y - g->r0 * g->r0;
  double both[2];
  int n = 0;
  if (fabs(a) < 1e-9) {
    if (b == 0) return NAN;
    both[n++] = c / (2 * b);
  } else {
    double root = b * b - a * c;
    if (root < 0) return NAN;
    root = sqrt(root);
    both[n++] = fmax((b + root) / a, (b - root) / a);
    both[n++] = fmin((b + root) / a, (b - root) / a);
  }
  (void)r;
  for (int i = 0; i < n; i++) if (g->r0 + both[i] * dr >= 0) return both[i];
  return NAN;
}

static void fill(painter *p, const color *plain, const gradient *g, const ramp *r) {
  const uint8_t *clip = clip_of(p);
  float *to = layer_of(p);
  matrix back;
  if (!clip || !to || (g && !turned_round(here(p), &back))) return;
  for (int32_t y = 0; y < p->high; y++) {
    for (int32_t x = 0; x < p->wide; x++, clip++, to += 4) {
      if (!*clip) continue;
      const color *c = plain;
      if (g) {
        double px = x + 0.5, py = y + 0.5;
        double t = gradient_at(g, r, back.xx * px + back.xy * py + back.dx, back.yx * px + back.yy * py + back.dy);
        if (isnan(t)) continue;
        c = ramp_at(r, t);
      }
      put(to, c, *clip);
    }
  }
}
static void fill_color(hb_paint_funcs_t *s, void *data, hb_bool_t of_text, hb_color_t c, void *u) {
  (void)s; (void)u;
  color plain = color_of(c, of_text);
  fill(data, &plain, NULL, NULL);
}
static void fill_gradient(painter *p, hb_color_line_t *line, gradient g) {
  ramp *r = malloc(sizeof *r);
  if (r && ramp_of(line, r)) fill(p, NULL, &g, r);
  free(r);
}
static void linear(hb_paint_funcs_t *s, void *data, hb_color_line_t *line, float x0, float y0, float x1, float y1, float x2,
                   float y2, void *u) {
  (void)s; (void)u;
  // The colours go from the first place to the second, along the line that is square to the one from the first to the third.
  double dx = (double)x1 - (double)x0, dy = (double)y1 - (double)y0, qx = (double)y2 - (double)y0, qy = (double)x0 - (double)x2;
  double along = dx * qx + dy * qy;
  if (along == 0) return;
  fill_gradient(data, line, (gradient){.kind = 0, .x0 = (double)x0, .y0 = (double)y0, .x1 = qx / along, .y1 = qy / along});
}
static void radial(hb_paint_funcs_t *s, void *data, hb_color_line_t *line, float x0, float y0, float r0, float x1, float y1,
                   float r1, void *u) {
  (void)s; (void)u;
  fill_gradient(data, line, (gradient){1, (double)x0, (double)y0, (double)r0, (double)x1, (double)y1, (double)r1});
}
static void sweep(hb_paint_funcs_t *s, void *data, hb_color_line_t *line, float x0, float y0, float from, float to, void *u) {
  (void)s; (void)u;
  fill_gradient(data, line, (gradient){.kind = 2, .x0 = (double)x0, .y0 = (double)y0, .r0 = (double)from, .r1 = (double)to});
}

// --- Groups.

static void push_group(hb_paint_funcs_t *s, void *data, void *u) {
  (void)s; (void)u;
  painter *p = data;
  if (++p->layers < DEEP) p->layer[p->layers] = calloc(pixels_of(p) * 4 + 1, sizeof(float));
}

static float light_of(const float c[3]) { return 0.3f * c[0] + 0.59f * c[1] + 0.11f * c[2]; }
static float least3(const float c[3]) { return fminf(c[0], fminf(c[1], c[2])); }
static float most3(const float c[3]) { return fmaxf(c[0], fmaxf(c[1], c[2])); }
static void with_light(const float from[3], float light, float into[3]) {
  float more = light - light_of(from), c[3] = {from[0] + more, from[1] + more, from[2] + more};
  float l = light_of(c), low = least3(c), high = most3(c);
  for (int k = 0; k < 3; k++) {
    if (low < 0 && l > low) c[k] = l + (c[k] - l) * l / (l - low);
    if (high > 1 && high > l) c[k] = l + (c[k] - l) * (1 - l) / (high - l);
    into[k] = c[k];
  }
}
static void with_range(const float from[3], float range, float into[3]) {
  float low = least3(from), wide = most3(from) - low;
  for (int k = 0; k < 3; k++) into[k] = wide > 0 ? (from[k] - low) * range / wide : 0;
}
// The colours of `s` over `d`, neither premultiplied, as the W3C's "Compositing and Blending" mixes them.
static float mixed(hb_paint_composite_mode_t mode, float s, float d) {
  switch (mode) {
    case HB_PAINT_COMPOSITE_MODE_MULTIPLY: return s * d;
    case HB_PAINT_COMPOSITE_MODE_SCREEN: return s + d - s * d;
    case HB_PAINT_COMPOSITE_MODE_OVERLAY: return d <= 0.5f ? 2 * s * d : 1 - 2 * (1 - s) * (1 - d);
    case HB_PAINT_COMPOSITE_MODE_DARKEN: return fminf(s, d);
    case HB_PAINT_COMPOSITE_MODE_LIGHTEN: return fmaxf(s, d);
    case HB_PAINT_COMPOSITE_MODE_COLOR_DODGE: return d <= 0 ? 0 : s >= 1 ? 1 : fminf(1, d / (1 - s));
    case HB_PAINT_COMPOSITE_MODE_COLOR_BURN: return d >= 1 ? 1 : s <= 0 ? 0 : 1 - fminf(1, (1 - d) / s);
    case HB_PAINT_COMPOSITE_MODE_HARD_LIGHT: return s <= 0.5f ? 2 * s * d : 1 - 2 * (1 - s) * (1 - d);
    case HB_PAINT_COMPOSITE_MODE_SOFT_LIGHT:
      if (s <= 0.5f) return d - (1 - 2 * s) * d * (1 - d);
      return d + (2 * s - 1) * ((d <= 0.25f ? ((16 * d - 12) * d + 4) * d : sqrtf(d)) - d);
    case HB_PAINT_COMPOSITE_MODE_DIFFERENCE: return fabsf(s - d);
    case HB_PAINT_COMPOSITE_MODE_EXCLUSION: return s + d - 2 * s * d;
    default: return s;
  }
}
static void blend(hb_paint_composite_mode_t mode, const float s[4], float d[4]) {
  float a = s[3], b = d[3], of_s, of_d;
  switch (mode) {
    case HB_PAINT_COMPOSITE_MODE_CLEAR: of_s = 0, of_d = 0; break;
    case HB_PAINT_COMPOSITE_MODE_SRC: of_s = 1, of_d = 0; break;
    case HB_PAINT_COMPOSITE_MODE_DEST: of_s = 0, of_d = 1; break;
    case HB_PAINT_COMPOSITE_MODE_SRC_OVER: of_s = 1, of_d = 1 - a; break;
    case HB_PAINT_COMPOSITE_MODE_DEST_OVER: of_s = 1 - b, of_d = 1; break;
    case HB_PAINT_COMPOSITE_MODE_SRC_IN: of_s = b, of_d = 0; break;
    case HB_PAINT_COMPOSITE_MODE_DEST_IN: of_s = 0, of_d = a; break;
    case HB_PAINT_COMPOSITE_MODE_SRC_OUT: of_s = 1 - b, of_d = 0; break;
    case HB_PAINT_COMPOSITE_MODE_DEST_OUT: of_s = 0, of_d = 1 - a; break;
    case HB_PAINT_COMPOSITE_MODE_SRC_ATOP: of_s = b, of_d = 1 - a; break;
    case HB_PAINT_COMPOSITE_MODE_DEST_ATOP: of_s = 1 - b, of_d = a; break;
    case HB_PAINT_COMPOSITE_MODE_XOR: of_s = 1 - b, of_d = 1 - a; break;
    case HB_PAINT_COMPOSITE_MODE_PLUS:
      for (int k = 0; k < 4; k++) d[k] = fminf(s[k] + d[k], 1);
      return;
    default: {
      float cs[3], cd[3], m[3];
      for (int k = 0; k < 3; k++) {
        cs[k] = a > 0 ? s[k] / a : 0;
        cd[k] = b > 0 ? d[k] / b : 0;
        m[k] = mixed(mode, cs[k], cd[k]);
      }
      if (mode == HB_PAINT_COMPOSITE_MODE_HSL_HUE) {
        with_range(cs, most3(cd) - least3(cd), m);
        with_light(m, light_of(cd), m);
      } else if (mode == HB_PAINT_COMPOSITE_MODE_HSL_SATURATION) {
        with_range(cd, most3(cs) - least3(cs), m);
        with_light(m, light_of(cd), m);
      } else if (mode == HB_PAINT_COMPOSITE_MODE_HSL_COLOR) {
        with_light(cs, light_of(cd), m);
      } else if (mode == HB_PAINT_COMPOSITE_MODE_HSL_LUMINOSITY) {
        with_light(cd, light_of(cs), m);
      }
      for (int k = 0; k < 3; k++) d[k] = s[k] * (1 - b) + d[k] * (1 - a) + a * b * m[k];
      d[3] = a + b - a * b;
      return;
    }
  }
  for (int k = 0; k < 4; k++) d[k] = s[k] * of_s + d[k] * of_d;
}
static void pop_group(hb_paint_funcs_t *s, void *data, hb_paint_composite_mode_t mode, void *u) {
  (void)s; (void)u;
  painter *p = data;
  if (!p->layers) return;
  float *top = layer_of(p);
  if (p->layers < DEEP) p->layer[p->layers] = NULL;
  p->layers--;
  float *under = layer_of(p);
  const uint8_t *clip = clip_of(p);
  for (size_t i = 0; top && under && clip && i < pixels_of(p); i++) {
    if (!clip[i]) continue;
    float is[4], was[4], much = (float)clip[i] / 255;
    memcpy(is, under + i * 4, sizeof is);
    memcpy(was, is, sizeof was);
    blend(mode, top + i * 4, is);
    for (int k = 0; k < 4; k++) under[i * 4 + (size_t)k] = was[k] + (is[k] - was[k]) * much;
  }
  free(top);
}

// ---

static hb_paint_funcs_t *steps(void) {
  static hb_paint_funcs_t *all;
  static bool looked;
  if (looked) return all;
  looked = true;
  void *lib = dlopen("libharfbuzz.so.0", RTLD_NOW | RTLD_LOCAL);
  bool ok = lib;
#define FIND(name) ok = ok && (*(void **)&x_##name = dlsym(lib, #name));
  FUNCTIONS(FIND)
  if (!ok) return NULL;
  all = x_hb_paint_funcs_create();
  x_hb_paint_funcs_set_push_transform_func(all, push_transform, NULL, NULL);
  x_hb_paint_funcs_set_pop_transform_func(all, pop_transform, NULL, NULL);
  x_hb_paint_funcs_set_push_clip_glyph_func(all, push_clip_glyph, NULL, NULL);
  x_hb_paint_funcs_set_push_clip_rectangle_func(all, push_clip_rectangle, NULL, NULL);
  x_hb_paint_funcs_set_pop_clip_func(all, pop_clip, NULL, NULL);
  x_hb_paint_funcs_set_color_func(all, fill_color, NULL, NULL);
  x_hb_paint_funcs_set_linear_gradient_func(all, linear, NULL, NULL);
  x_hb_paint_funcs_set_radial_gradient_func(all, radial, NULL, NULL);
  x_hb_paint_funcs_set_sweep_gradient_func(all, sweep, NULL, NULL);
  x_hb_paint_funcs_set_push_group_func(all, push_group, NULL, NULL);
  x_hb_paint_funcs_set_pop_group_func(all, pop_group, NULL, NULL);
  return all;
}

vtext_image vt_painted_box(const vt_face *f, int32_t glyph, double pixels) {
  hb_glyph_extents_t e;
  if (!steps() || !x_hb_ot_color_glyph_has_paint(hb_font_get_face(f->shapes), (hb_codepoint_t)glyph) ||
      !hb_font_get_glyph_extents(f->shapes, (hb_codepoint_t)glyph, &e)) return (vtext_image){0};
  // Its height is below 0, as y goes up. A damaged font may have the edges the wrong way round.
  if (e.width <= 0 || e.height >= 0) return (vtext_image){0};
  double by = f->unit * pixels;
  double left = floor(e.x_bearing * by) - 1, right = ceil(((double)e.x_bearing + e.width) * by) + 1;
  double top = floor(-e.y_bearing * by) - 1, low = ceil(-((double)e.y_bearing + e.height) * by) + 1;
  if (!(right - left <= VTEXT_MOST && low - top <= VTEXT_MOST && right > left && low > top)) return (vtext_image){0};
  return (vtext_image){.width = (int32_t)(right - left), .height = (int32_t)(low - top), .left = (int32_t)left,
                       .top = (int32_t)top, .color = 1};
}

bool vt_paint(const vt_face *f, int32_t glyph, double pixels, vtext_image i, uint8_t *into, int64_t row) {
  if (i.width < 3 || i.height < 3) return false; // only an edge, which is clear
  painter *p = calloc(1, sizeof *p);
  if (!p) return false;
  double by = f->unit * pixels;
  p->f = f;
  p->wide = i.width;
  p->high = i.height;
  p->at[0] = (matrix){by, 0, 0, -by, -i.left, -i.top};
  p->clip[0] = calloc(pixels_of(p), 1);
  p->layer[0] = calloc(pixels_of(p) * 4, sizeof(float));
  bool ok = p->clip[0] && p->layer[0];
  if (ok) {
    // The outermost pixels stay clear, whatever the font says of its size.
    for (int32_t y = 1; y < i.height - 1; y++) memset(p->clip[0] + (size_t)y * (size_t)i.width + 1, 255, (size_t)i.width - 2);
    x_hb_font_paint_glyph(f->shapes, (hb_codepoint_t)glyph, steps(), p, 0, HB_COLOR(0, 0, 0, 255));
    for (int32_t y = 0; y < i.height; y++) {
      const float *from = p->layer[0] + (size_t)y * (size_t)i.width * 4;
      uint8_t *to = into + y * row;
      for (int32_t x = 0; x < i.width; x++, from += 4, to += 4) {
        int alpha = (int)(fminf(fmaxf(from[3], 0), 1) * 255 + 0.5f);
        for (int k = 0; k < 3; k++) to[k] = (uint8_t)fminf(fmaxf(from[k], 0) * 255 + 0.5f, (float)alpha);
        to[3] = (uint8_t)alpha;
      }
    }
  }
  for (int k = 0; k < DEEP; k++) {
    free(p->clip[k]);
    free(p->layer[k]);
  }
  free(p);
  return ok;
}
