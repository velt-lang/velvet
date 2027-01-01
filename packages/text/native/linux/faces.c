// system.h's faces by number, whoever found them (fonts.c, and Android's): FreeType draws them, HarfBuzz measures them.
#define _GNU_SOURCE
#include "fonts.h"

#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static pthread_mutex_t one = PTHREAD_MUTEX_INITIALIZER;
void vtext_lock(void) { pthread_mutex_lock(&one); }
void vtext_unlock(void) { pthread_mutex_unlock(&one); }

static vt_face *faces;
static int32_t face_count, face_room;

enum { AXES = 16 };

// Puts the font on its axes: where the system has it, but the weight and the slope as they were asked for. Gives the
// places, and what of the two the font can do itself.
static int32_t set_axes(FT_Face f, const vt_found *found, int32_t weight, int32_t italic, FT_Fixed at[AXES], bool *weighs, bool *slants) {
  FT_MM_Var *all = NULL;
  *weighs = *slants = false;
  if (FT_Get_MM_Var(f, &all)) return 0;
  int32_t count = (int32_t)all->num_axis;
  if (count > AXES || FT_Get_Var_Design_Coordinates(f, (FT_UInt)count, at)) count = 0;
  for (int32_t i = 0; i < count; i++) {
    const FT_Var_Axis *a = &all->axis[i];
    double to = found->place ? found->place(found->of, a->tag, at[i] / 65536.0) : at[i] / 65536.0;
    if (a->tag == FT_MAKE_TAG('w', 'g', 'h', 't')) {
      to = weight;
      *weighs = a->maximum / 65536.0 > 500;
    } else if (a->tag == FT_MAKE_TAG('i', 't', 'a', 'l') && italic) {
      to = 1;
      *slants = a->maximum > 0;
    } else if (a->tag == FT_MAKE_TAG('s', 'l', 'n', 't') && italic) {
      to = -12;
      *slants = a->minimum < 0;
    }
    at[i] = (FT_Fixed)lround(fmin(fmax(to * 65536, (double)a->minimum), (double)a->maximum));
  }
  FT_Done_MM_Var(vt_freetype(), all);
  if (count && FT_Set_Var_Design_Coordinates(f, (FT_UInt)count, at)) count = 0;
  return count;
}

static hb_font_t *shaper_of(const vt_found *found, const FT_Fixed *at, int32_t axes) {
  hb_blob_t *blob = found->bytes ? hb_blob_create((const char *)found->bytes, (unsigned)found->size, HB_MEMORY_MODE_READONLY, NULL, NULL)
                                 : hb_blob_create_from_file(found->file);
  hb_face_t *face = hb_face_create(blob, (unsigned)found->index & 0xFFFF);
  hb_font_t *font = hb_font_create(face);
  int scale = (int)hb_face_get_upem(face) * VT_FINE;
  hb_font_set_scale(font, scale, scale);
  float places[AXES];
  for (int32_t i = 0; i < axes; i++) places[i] = (float)(at[i] / 65536.0);
  if (axes) hb_font_set_var_coords_design(font, places, (unsigned)axes);
  hb_face_destroy(face);
  hb_blob_destroy(blob);
  return font;
}

static bool opened(const vt_found *found, FT_Face *f) {
  if (!vt_freetype()) return false;
  return !(found->bytes ? FT_New_Memory_Face(vt_freetype(), found->bytes, (FT_Long)found->size, found->index, f)
                        : FT_New_Face(vt_freetype(), found->file, found->index, f));
}

int32_t vt_face_new(const vt_found *found, int32_t weight, int32_t italic, const char *kind) {
  FT_Face f;
  if (!opened(found, &f)) return -1;
  FT_Fixed at[AXES];
  bool weighs, slants, colored = FT_HAS_COLOR(f);
  int32_t axes = set_axes(f, found, weight, italic, at, &weighs, &slants);
  bool bold = !colored && !weighs && weight >= 600 && found->light;
  bool slanted = !colored && !slants && italic && found->upright;

  char key[1024];
  // (Bytes by their place in memory, which no others get: no file's full path begins so.)
  int n = found->bytes ? snprintf(key, sizeof key, "%p", (const void *)found->bytes) : snprintf(key, sizeof key, "%s", found->file);
  if (n < (int)sizeof key) n += snprintf(key + n, sizeof key - (size_t)n, ":%d:%d%d", found->index & 0xFFFF, bold, slanted);
  for (int32_t i = 0; i < axes && n < (int)sizeof key; i++) n += snprintf(key + n, sizeof key - (size_t)n, ",%ld", at[i]);
  for (int32_t i = 0; i < face_count; i++) {
    if (strcmp(faces[i].key, key)) continue;
    FT_Done_Face(f);
    return i;
  }
  if (face_count == face_room) {
    face_room = face_room ? face_room * 2 : 16;
    faces = realloc(faces, (size_t)face_room * sizeof *faces);
  }
  hb_font_t *shapes = shaper_of(found, at, axes);
  hb_codepoint_t blank = 0;
  hb_font_get_nominal_glyph(shapes, ' ', &blank);
  faces[face_count] = (vt_face){.key = strdup(key), .draws = f, .shapes = shapes,
                                .unit = 1.0 / ((double)hb_face_get_upem(hb_font_get_face(shapes)) * VT_FINE),
                                .bold = bold, .slanted = slanted, .weight = weight, .italic = italic, .kind = kind,
                                .blank = (int32_t)blank};
  return face_count++;
}

int32_t vtext_open_bytes(const vtext_font *font, int32_t weight, int32_t italic) {
  const vt_found found = {.bytes = font->bytes, .size = font->size, .index = font->index, .light = font->light, .upright = font->upright};
  return vt_face_new(&found, weight, italic, "sans-serif");
}

int32_t vt_face_count(void) { return face_count; }
const vt_face *vt_face_at(int32_t number) {
  if (!vt_freetype()) return NULL;
  if (number < 0 || number >= face_count) number = vtext_find("", 400, 0);
  return number < 0 || number >= face_count ? NULL : &faces[number];
}

bool vt_has(const vt_face *f, uint32_t c) {
  hb_codepoint_t glyph;
  return hb_font_get_nominal_glyph(f->shapes, c, &glyph);
}

// --- Measures.

vtext_metrics vtext_face_metrics(int32_t face, double size) {
  const vt_face *f = vt_face_at(face);
  // Of no font: so that a program goes on, with its lines apart.
  if (!f) return (vtext_metrics){.ascent = size * 0.95, .descent = size * 0.25, .underline = size * 0.1,
                                 .thickness = size / 15, .x_height = size / 2, .space = size / 2};
  double unit = f->unit * size;
  hb_font_extents_t line = {0};
  hb_position_t under = 0, thick = 0, x = 0;
  hb_font_get_h_extents(f->shapes, &line);
  hb_ot_metrics_get_position(f->shapes, HB_OT_METRICS_TAG_UNDERLINE_OFFSET, &under);
  hb_ot_metrics_get_position(f->shapes, HB_OT_METRICS_TAG_UNDERLINE_SIZE, &thick);
  hb_ot_metrics_get_position(f->shapes, HB_OT_METRICS_TAG_X_HEIGHT, &x);
  double ascent = fmax(line.ascender * unit, 0);
  return (vtext_metrics){.ascent = ascent,
                         .descent = fmax(-line.descender * unit, 0),
                         .leading = fmax(line.line_gap * unit, 0),
                         .underline = -under * unit,
                         .thickness = fmax(thick * unit, 0),
                         .x_height = x > 0 ? x * unit : ascent / 2,
                         .space = fmax(hb_font_get_glyph_h_advance(f->shapes, (hb_codepoint_t)f->blank) * unit, 0)};
}
