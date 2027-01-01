// system.h's faces on Android: the system finds them (its list of fonts, and its choice for a text), FreeType draws them, and HarfBuzz measures them.
// The choice works in an app only, whose Java has set up the system's fonts.
#include <android/font.h>
#include <android/font_matcher.h>
#include <android/system_fonts.h>
#include <limits.h>
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../common.h"
#include "../linux/fonts.h"

static pthread_mutex_t one = PTHREAD_MUTEX_INITIALIZER;
void vtext_lock(void) { pthread_mutex_lock(&one); }
void vtext_unlock(void) { pthread_mutex_unlock(&one); }

FT_Library vt_freetype(void) {
  static FT_Library library;
  static bool tried;
  if (!tried && FT_Init_FreeType(&library)) library = NULL;
  tried = true;
  return library;
}

static vt_face *faces;
static int32_t face_count, face_room;

// --- A font as a face.

enum { AXES = 16 };
typedef struct {
  const char *file;
  int32_t index, weight;
  bool italic, colored;
  const AFont *on; // its places on its axes, as the system has them; NULL: as the file has them
} font;

// Puts it on its axes: where the system has it, but the weight and the slope as they were asked for.
static int32_t set_axes(FT_Face f, const font *from, int32_t weight, int32_t italic, FT_Fixed at[AXES], bool *weighs, bool *slants) {
  FT_MM_Var *all = NULL;
  *weighs = *slants = false;
  if (FT_Get_MM_Var(f, &all)) return 0;
  int32_t count = (int32_t)all->num_axis;
  if (count > AXES || FT_Get_Var_Design_Coordinates(f, (FT_UInt)count, at)) count = 0;
  for (int32_t i = 0; i < count; i++) {
    const FT_Var_Axis *a = &all->axis[i];
    double to = at[i] / 65536.0;
    for (size_t n = 0; from->on && n < AFont_getAxisCount(from->on); n++)
      if (AFont_getAxisTag(from->on, (uint32_t)n) == a->tag) to = AFont_getAxisValue(from->on, (uint32_t)n);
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

static hb_font_t *shaper_of(const char *file, int32_t index, const FT_Fixed *at, int32_t axes) {
  hb_blob_t *blob = hb_blob_create_from_file(file);
  hb_face_t *face = hb_face_create(blob, (unsigned)index);
  hb_font_t *shapes = hb_font_create(face);
  int scale = (int)hb_face_get_upem(face) * VT_FINE;
  hb_font_set_scale(shapes, scale, scale);
  float places[AXES];
  for (int32_t i = 0; i < axes; i++) places[i] = (float)(at[i] / 65536.0);
  if (axes) hb_font_set_var_coords_design(shapes, places, (unsigned)axes);
  hb_face_destroy(face);
  hb_blob_destroy(blob);
  return shapes;
}

// Its number as it should look; -1 when it can't be used.
static int32_t face_of(const font *from, int32_t weight, int32_t italic, const char *kind) {
  FT_Face f;
  if (!vt_freetype() || FT_New_Face(vt_freetype(), from->file, from->index, &f)) return -1;
  FT_Fixed at[AXES];
  bool weighs, slants, colored = FT_HAS_COLOR(f);
  int32_t axes = set_axes(f, from, weight, italic, at, &weighs, &slants);
  bool bold = !colored && !weighs && weight >= 600 && from->weight < 550;
  bool slanted = !colored && !slants && italic && !from->italic;
  char key[1024];
  int n = snprintf(key, sizeof key, "%s:%d:%d%d", from->file, from->index, bold, slanted);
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
  hb_font_t *shapes = shaper_of(from->file, from->index, at, axes);
  hb_codepoint_t blank = 0;
  hb_font_get_nominal_glyph(shapes, ' ', &blank);
  faces[face_count] = (vt_face){.key = strdup(key), .draws = f, .shapes = shapes,
                                .unit = 1.0 / ((double)hb_face_get_upem(hb_font_get_face(shapes)) * VT_FINE),
                                .bold = bold, .slanted = slanted, .weight = weight, .italic = italic, .kind = kind,
                                .blank = (int32_t)blank};
  return face_count++;
}

// --- Finding.

// The system's choice for a text in a family of its own kinds.
static int32_t chosen(const char *kind, int32_t weight, int32_t italic, const char *language, const uint16_t *text, uint32_t length) {
  AFontMatcher *m = AFontMatcher_create();
  AFontMatcher_setStyle(m, (uint16_t)(weight < 1 ? 1 : weight > 1000 ? 1000 : weight), italic != 0);
  if (language[0]) AFontMatcher_setLocales(m, language);
  uint32_t run;
  AFont *a = AFontMatcher_match(m, kind, text, length, &run);
  const font f = {.file = AFont_getFontFilePath(a), .index = (int32_t)AFont_getCollectionIndex(a), .weight = AFont_getWeight(a),
                  .italic = AFont_isItalic(a), .on = a};
  int32_t face = face_of(&f, weight, italic, kind);
  AFont_close(a);
  AFontMatcher_destroy(m);
  return face;
}

typedef struct {
  char *file, *family;
  int32_t index, weight;
  bool italic;
} entry;
typedef struct {
  entry *all;
  int32_t count;
} list;

static void enter(list *to, const char *file, int32_t index, int32_t weight, int italic) {
  FT_Face f;
  if (FT_New_Face(vt_freetype(), file, index, &f)) return;
  if (f->family_name) {
    to->all = realloc(to->all, (size_t)(to->count + 1) * sizeof *to->all);
    to->all[to->count++] = (entry){.file = strdup(file), .family = strdup(f->family_name), .index = index,
                                   .weight = weight ? weight : f->style_flags & FT_STYLE_FLAG_BOLD ? 700 : 400,
                                   .italic = italic >= 0 ? italic : (f->style_flags & FT_STYLE_FLAG_ITALIC) != 0};
  }
  FT_Done_Face(f);
}
// The system's fonts by name: some hundred files, looked into once, when somebody asks for a family by its name.
static const list *system_fonts(void) {
  static list all;
  static bool tried;
  if (tried) return &all;
  tried = true;
  ASystemFontIterator *i = ASystemFontIterator_open();
  for (AFont *a; (a = ASystemFontIterator_next(i)); AFont_close(a))
    enter(&all, AFont_getFontFilePath(a), (int32_t)AFont_getCollectionIndex(a), AFont_getWeight(a), AFont_isItalic(a));
  ASystemFontIterator_close(i);
  return &all;
}
static list brought;

static int32_t in(const list *from, const char *family, int32_t weight, int32_t italic) {
  const entry *best = NULL;
  int32_t least = INT32_MAX;
  for (int32_t i = 0; i < from->count; i++) {
    const entry *e = &from->all[i];
    int32_t off = abs(e->weight - weight) + (e->italic != (italic != 0) ? 2000 : 0);
    if (!strcasecmp(e->family, family) && off < least) best = e, least = off;
  }
  if (!best) return -1;
  const font f = {.file = best->file, .index = best->index, .weight = best->weight, .italic = best->italic};
  return face_of(&f, weight, italic, "sans-serif");
}

int32_t vtext_add(const char *given) {
  char path[PATH_MAX];
  if (!vt_freetype() || !realpath(given, path)) return 0;
  for (int32_t i = 0; i < brought.count; i++) if (!strcmp(brought.all[i].file, path)) return 1;
  FT_Face f;
  if (FT_New_Face(vt_freetype(), path, -1, &f)) return 0;
  int32_t fonts = (int32_t)f->num_faces, before = brought.count;
  FT_Done_Face(f);
  for (int32_t i = 0; i < fonts; i++) enter(&brought, path, i, 0, -1);
  return brought.count > before;
}

int32_t vtext_find(const char *family, int32_t weight, int32_t italic) {
  static const uint16_t letter[] = {'a'}, face[] = {0xD83D, 0xDE00};
  if (!vt_freetype()) return family[0] ? -1 : 0;
  if (!family[0] || !strcasecmp(family, "sans-serif")) return chosen("sans-serif", weight, italic, "", letter, 1);
  if (!strcasecmp(family, "serif")) return chosen("serif", weight, italic, "", letter, 1);
  if (!strcasecmp(family, "monospace")) return chosen("monospace", weight, italic, "", letter, 1);
  if (!strcasecmp(family, "emoji")) return chosen("sans-serif", weight, italic, "", face, 2);
  int32_t found = in(&brought, family, weight, italic);
  return found >= 0 ? found : in(system_fonts(), family, weight, italic);
}

const vt_face *vt_face_at(int32_t number) {
  if (!vt_freetype()) return NULL;
  if (number < 0 || number >= face_count) number = vtext_find("", 400, 0);
  return number < 0 || number >= face_count ? NULL : &faces[number];
}
bool vt_has(const vt_face *f, uint32_t c) {
  hb_codepoint_t glyph;
  return hb_font_get_nominal_glyph(f->shapes, c, &glyph);
}

// --- What a face lacks.

int32_t vt_emoji_face(uint32_t character) {
  static int32_t colored = -2;
  if (colored == -2) colored = vtext_find("emoji", 400, 0);
  return colored >= 0 && vt_has(vt_face_at(colored), character) ? colored : -1;
}

// Found lately, by the first character of graphemes that have no other: a text asks for the same few again and again.
static struct {
  uint32_t character;
  int32_t from, face;
  char language[32];
} lately[1024];

int32_t vt_face_for(int32_t face, const uint32_t *characters, int32_t count, bool plain, const char *language) {
  const vt_face *f = vt_face_at(face);
  if (!f) return -1;
  uint32_t place = (characters[0] ^ (uint32_t)face * 31u) % 1024;
  bool simple = count == 1 && !plain && strlen(language) < sizeof lately[0].language;
  if (simple && lately[place].character == characters[0] && lately[place].from == face &&
      !strcmp(lately[place].language, language)) return lately[place].face;
  uint16_t text[64];
  uint32_t n = 0;
  for (int32_t i = 0; i < count && n < 60; i++) {
    uint32_t c = characters[i];
    if (c >= 0x10000) text[n++] = (uint16_t)(0xD800 + ((c - 0x10000) >> 10)), text[n++] = (uint16_t)(0xDC00 + ((c - 0x10000) & 0x3FF));
    else text[n++] = (uint16_t)c;
    if (!i && plain) text[n++] = 0xFE0E; // asks the system for one without colour
  }
  int32_t found = chosen(f->kind, f->weight, f->italic, language, text, n);
  if (found >= 0 && !vt_has(vt_face_at(found), characters[0])) found = -1;
  if (simple) {
    lately[place].character = characters[0];
    lately[place].from = face;
    lately[place].face = found;
    strcpy(lately[place].language, language);
  }
  return found;
}

// --- Measures.

vtext_metrics vtext_face_metrics(int32_t face, double size) {
  const vt_face *f = vt_face_at(face);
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
