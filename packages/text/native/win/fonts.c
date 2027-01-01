// system.h on DirectWrite: faces. A point is DirectWrite's own unit, 1/96 inch.
#define INITGUID
#include "win.h"

#include <stdlib.h>
#include <string.h>

static SRWLOCK one = SRWLOCK_INIT;
void vtext_lock(void) { AcquireSRWLockExclusive(&one); }
void vtext_unlock(void) { ReleaseSRWLockExclusive(&one); }

// Faces by number, and what was asked for with the number it got; both are kept for the process's life.
typedef struct {
  IDWriteFontFace5 *font;
  int32_t weight, italic;  // as asked for: a fallback font gets the same
  vtext_metrics unit;      // at a size of 1
} face;
typedef struct {
  char *family;
  int32_t weight, italic, face;
} answer;
static face *faces;
static int32_t face_count, face_room;
static answer *answers;
static int32_t answer_count, answer_room;

static IDWriteFactory6 *factory;
// The system's fonts by the names of whole families, as "Segoe UI Variable"; and of families without axes of their own but
// weight, width and slope, as "Segoe UI Variable Text".
static IDWriteFontCollection2 *installed, *older;
// Those of files that `vtext_add` was given; NULL without any.
static IDWriteFontCollection2 *added;
static IDWriteFontFallback *others;

IDWriteFactory6 *vtext_factory(void) {
  if (factory) return factory;
  // (Every Windows since 10, 1803, has all of it. Without it there is no text at all, and nothing to go on with.)
  if (FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, &IID_IDWriteFactory6, (IUnknown **)&factory)) ||
      FAILED(IDWriteFactory6_GetSystemFontFallback(factory, &others)) ||
      FAILED(IDWriteFactory6_GetSystemFontCollection(factory, FALSE, DWRITE_FONT_FAMILY_MODEL_TYPOGRAPHIC, &installed)) ||
      FAILED(IDWriteFactory6_GetSystemFontCollection(factory, FALSE, DWRITE_FONT_FAMILY_MODEL_WEIGHT_STRETCH_STYLE, &older)))
    abort();
  return factory;
}

// --- What a font says of itself

static int32_t be16(const uint8_t *t) { return (int16_t)(t[0] << 8 | t[1]); }

// From `hhea`, or `OS/2`'s typo ones where it says so. DirectWrite's own come from other places in the font.
static vtext_metrics metrics_of(IDWriteFontFace5 *font) {
  DWRITE_FONT_METRICS m;
  IDWriteFontFace_GetMetrics((IDWriteFontFace *)font, &m);
  double up = m.ascent, down = m.descent, gap = m.lineGap, unit = 1.0 / m.designUnitsPerEm;
  const uint8_t *t;
  UINT32 size;
  void *hold;
  BOOL there = FALSE;
  if (SUCCEEDED(IDWriteFontFace5_TryGetFontTable(font, DWRITE_MAKE_OPENTYPE_TAG('h', 'h', 'e', 'a'), (const void **)&t,
                                                 &size, &hold, &there)) && there) {
    if (size >= 10 && (be16(t + 4) || be16(t + 6))) up = be16(t + 4), down = -be16(t + 6), gap = be16(t + 8);
    IDWriteFontFace5_ReleaseFontTable(font, hold);
  }
  there = FALSE;
  if (SUCCEEDED(IDWriteFontFace5_TryGetFontTable(font, DWRITE_MAKE_OPENTYPE_TAG('O', 'S', '/', '2'), (const void **)&t,
                                                 &size, &hold, &there)) && there) {
    if (size >= 74 && (t[63] & 0x80)) up = be16(t + 68), down = -be16(t + 70), gap = be16(t + 72);
    IDWriteFontFace5_ReleaseFontTable(font, hold);
  }
  UINT32 blank = ' ';
  UINT16 glyph = 0;
  DWRITE_GLYPH_METRICS space = {0};
  IDWriteFontFace5_GetGlyphIndices(font, &blank, 1, &glyph);
  IDWriteFontFace5_GetDesignGlyphMetrics(font, &glyph, 1, &space, FALSE);
  return (vtext_metrics){.ascent = max(up, 0) * unit,
                         .descent = max(down, 0) * unit,
                         .leading = max(gap, 0) * unit,
                         .underline = -m.underlinePosition * unit,
                         .thickness = m.underlineThickness * unit,
                         .x_height = (m.xHeight ? m.xHeight : max(up, 0) / 2) * unit,
                         .space = space.advanceWidth * unit};
}

// --- Finding one

// `plain`, which it takes over, as a face; one with an axis for the weight is brought to it exactly, where a family's list has only steps.
static IDWriteFontFace5 *brought_to(IDWriteFontFace *plain, int32_t weight) {
  enum { AXES = 32 };
  IDWriteFontFace5 *out = NULL;
  IDWriteFontResource *all = NULL;
  IDWriteFontFace_QueryInterface(plain, &IID_IDWriteFontFace5, (void **)&out);
  IDWriteFontFace_Release(plain);
  if (!out || !IDWriteFontFace5_HasVariations(out) || FAILED(IDWriteFontFace5_GetFontResource(out, &all))) return out;
  DWRITE_FONT_AXIS_VALUE at[AXES];
  DWRITE_FONT_AXIS_RANGE range[AXES];
  UINT32 n = IDWriteFontFace5_GetFontAxisValueCount(out), ranges = IDWriteFontResource_GetFontAxisCount(all);
  bool weighs = false;
  if (n <= AXES && ranges <= AXES && SUCCEEDED(IDWriteFontFace5_GetFontAxisValues(out, at, n)) &&
      SUCCEEDED(IDWriteFontResource_GetFontAxisRanges(all, range, ranges))) {
    for (UINT32 i = 0; i < n; i++) {
      if (at[i].axisTag != DWRITE_FONT_AXIS_TAG_WEIGHT) continue;
      for (UINT32 k = 0; k < ranges; k++) {
        if (range[k].axisTag != at[i].axisTag || range[k].minValue >= range[k].maxValue) continue;
        at[i].value = min(max((float)weight, range[k].minValue), range[k].maxValue);
        weighs = true;
      }
    }
  }
  IDWriteFontFace5 *exact = NULL;
  DWRITE_FONT_SIMULATIONS made_up = IDWriteFontFace5_GetSimulations(out) & ~DWRITE_FONT_SIMULATIONS_BOLD;
  if (weighs && SUCCEEDED(IDWriteFontResource_CreateFontFace(all, made_up, at, n, &exact))) {
    IDWriteFontFace5_Release(out);
    out = exact;
  }
  IDWriteFontResource_Release(all);
  return out;
}
static IDWriteFontFace5 *made_of(IDWriteFont *font, int32_t weight) {
  IDWriteFontFace *plain = NULL;
  return SUCCEEDED(IDWriteFont_CreateFontFace(font, &plain)) ? brought_to(plain, weight) : NULL;
}

// The number of a face, which it takes over.
static int32_t number_of(IDWriteFontFace5 *font, int32_t weight, int32_t italic) {
  for (int32_t i = 0; i < face_count; i++) {
    if (!IDWriteFontFace5_Equals(faces[i].font, (IDWriteFontFace *)font)) continue;
    IDWriteFontFace5_Release(font);
    return i;
  }
  if (face_count == face_room) {
    face_room = face_room ? face_room * 2 : 16;
    faces = realloc(faces, (size_t)face_room * sizeof *faces);
  }
  faces[face_count] = (face){.font = font, .weight = weight, .italic = italic, .unit = metrics_of(font)};
  return face_count++;
}

static IDWriteFontFamily *member(IDWriteFontCollection2 *all, UINT32 index) {
  IDWriteFontFamily *f = NULL;
  return SUCCEEDED(IDWriteFontCollection_GetFontFamily((IDWriteFontCollection *)all, index, &f)) ? f : NULL;
}
static IDWriteFontFamily *family_named(const WCHAR *name) {
  IDWriteFontCollection2 *places[] = {added, installed, older};
  for (int i = 0; i < 3; i++) {
    if (!places[i]) continue;
    UINT32 index = 0;
    BOOL there = FALSE;
    if (SUCCEEDED(IDWriteFontCollection2_FindFamilyName(places[i], name, &index, &there)) && there)
      return member(places[i], index);
  }
  return NULL;
}
// NULL when there is no such family.
static IDWriteFontFamily *family_of(const char *name) {
  static const struct {
    const char *kind;
    const WCHAR *name;
  } kinds[] = {{"", L"Segoe UI"}, {"sans-serif", L"Segoe UI"}, {"serif", L"Times New Roman"},
               {"monospace", L"Consolas"}, {"emoji", L"Segoe UI Emoji"}};
  for (size_t i = 0; i < sizeof kinds / sizeof *kinds; i++) {
    if (_stricmp(name, kinds[i].kind)) continue;
    IDWriteFontFamily *f = family_named(kinds[i].name);
    // A Windows whose own font was taken away: any font is better than none.
    return f ? f : member(installed, 0);
  }
  WCHAR wide[256];
  return MultiByteToWideChar(CP_UTF8, 0, name, -1, wide, 256) ? family_named(wide) : NULL;
}

static int32_t look_for(const char *name, int32_t weight, int32_t italic) {
  vtext_factory();
  IDWriteFontFamily *family = family_of(name);
  IDWriteFont *font = NULL;
  if (!family) return -1;
  IDWriteFontFamily_GetFirstMatchingFont(family, (DWRITE_FONT_WEIGHT)weight, DWRITE_FONT_STRETCH_NORMAL,
                                         italic ? DWRITE_FONT_STYLE_ITALIC : DWRITE_FONT_STYLE_NORMAL, &font);
  IDWriteFontFamily_Release(family);
  IDWriteFontFace5 *f = font ? made_of(font, weight) : NULL;
  if (font) IDWriteFont_Release(font);
  return f ? number_of(f, weight, italic) : -1;
}
int32_t vtext_find(const char *family, int32_t weight, int32_t italic) {
  italic = italic != 0;
  for (int32_t i = 0; i < answer_count; i++) {
    const answer *a = &answers[i];
    if (a->weight == weight && a->italic == italic && !_stricmp(a->family, family)) return a->face;
  }
  int32_t found = look_for(family, weight, italic);
  if (found < 0 && !family[0]) abort(); // no font at all
  if (found < 0) return -1;
  if (answer_count == answer_room) {
    answer_room = answer_room ? answer_room * 2 : 16;
    answers = realloc(answers, (size_t)answer_room * sizeof *answers);
  }
  answers[answer_count++] = (answer){.family = _strdup(family), .weight = weight, .italic = italic, .face = found};
  return found;
}

// The set of all that the files hold, which grows by one.
static bool add_file(const WCHAR *path) {
  static IDWriteFontSetBuilder1 *files;
  IDWriteFontFile *file = NULL;
  IDWriteFontSet *all = NULL;
  IDWriteFontCollection2 *found = NULL;
  if (!files && FAILED(IDWriteFactory5_CreateFontSetBuilder((IDWriteFactory5 *)vtext_factory(), &files))) return false;
  if (FAILED(IDWriteFactory_CreateFontFileReference((IDWriteFactory *)vtext_factory(), path, NULL, &file))) return false;
  bool good = SUCCEEDED(IDWriteFontSetBuilder1_AddFontFile(files, file)) &&
              SUCCEEDED(IDWriteFontSetBuilder1_CreateFontSet(files, &all)) &&
              SUCCEEDED(IDWriteFactory6_CreateFontCollectionFromFontSet(vtext_factory(), all,
                                                                       DWRITE_FONT_FAMILY_MODEL_TYPOGRAPHIC, &found));
  IDWriteFontFile_Release(file);
  if (all) IDWriteFontSet_Release(all);
  if (!good) return false;
  if (added) IDWriteFontCollection2_Release(added);
  added = found;
  return true;
}
int32_t vtext_add(const char *path) {
  static WCHAR **known;
  static int32_t count;
  WCHAR wide[1024], full[1024];
  if (!MultiByteToWideChar(CP_UTF8, 0, path, -1, wide, 1024)) return 0;
  DWORD length = GetFullPathNameW(wide, 1024, full, NULL);
  if (!length || length >= 1024) return 0;
  for (int32_t i = 0; i < count; i++) {
    if (!_wcsicmp(known[i], full)) return 1;
  }
  if (!add_file(full)) return 0;
  known = realloc(known, (size_t)(count + 1) * sizeof *known);
  known[count++] = _wcsdup(full);
  // A family that was the system's may be the file's now.
  for (int32_t i = 0; i < answer_count; i++) free(answers[i].family);
  answer_count = 0;
  return 1;
}

int32_t vtext_open_bytes(const vtext_font *font, int32_t weight, int32_t italic) {
  static IDWriteInMemoryFontFileLoader *loader;
  IDWriteFactory *f = (IDWriteFactory *)vtext_factory();
  if (!loader) {
    IDWriteInMemoryFontFileLoader *made = NULL;
    if (FAILED(IDWriteFactory5_CreateInMemoryFontFileLoader((IDWriteFactory5 *)f, &made))) return -1;
    if (FAILED(IDWriteFactory_RegisterFontFileLoader(f, (IDWriteFontFileLoader *)made))) {
      IDWriteInMemoryFontFileLoader_Release(made);
      return -1;
    }
    loader = made;
  }
  // One file for all faces of the same bytes: a file made anew is another font to DirectWrite, and its faces have other numbers.
  static struct { const uint8_t *bytes; IDWriteFontFile *file; } *files;
  static int32_t file_count;
  int32_t at = 0;
  while (at < file_count && files[at].bytes != font->bytes) at++;
  IDWriteFontFile *file = at < file_count ? files[at].file : NULL;
  // (Without an owner DirectWrite takes a copy of its own: what is no font is given back then, and its place may be another's.)
  if (!file && FAILED(IDWriteInMemoryFontFileLoader_CreateInMemoryFontFileReference(loader, f, font->bytes, (UINT32)font->size, NULL, &file))) return -1;
  BOOL known = FALSE;
  DWRITE_FONT_FILE_TYPE kind;
  DWRITE_FONT_FACE_TYPE like;
  UINT32 fonts = 0;
  const DWRITE_FONT_SIMULATIONS made_up = (weight >= 600 && font->light ? DWRITE_FONT_SIMULATIONS_BOLD : DWRITE_FONT_SIMULATIONS_NONE) |
                                          (italic && font->upright ? DWRITE_FONT_SIMULATIONS_OBLIQUE : DWRITE_FONT_SIMULATIONS_NONE);
  IDWriteFontFace *plain = NULL;
  if (SUCCEEDED(IDWriteFontFile_Analyze(file, &known, &kind, &like, &fonts)) && known && (UINT32)font->index < fonts)
    IDWriteFactory_CreateFontFace(f, like, 1, &file, (UINT32)font->index, made_up, &plain);
  IDWriteFontFace5 *face = plain ? brought_to(plain, weight) : NULL;
  if (at == file_count && face) {
    files = realloc(files, (size_t)(file_count + 1) * sizeof *files);
    files[file_count].bytes = font->bytes;
    files[file_count++].file = file;
  } else if (at == file_count) {
    IDWriteFontFile_Release(file);
  }
  return face ? number_of(face, weight, italic) : -1;
}

static const face *face_at(int32_t number) {
  if (number < 0 || number >= face_count) number = vtext_find("", 400, 0);
  return &faces[number];
}
IDWriteFontFace5 *vtext_font_at(int32_t number) { return face_at(number)->font; }

vtext_metrics vtext_face_metrics(int32_t number, double size) {
  vtext_metrics m = face_at(number)->unit;
  return (vtext_metrics){.ascent = m.ascent * size, .descent = m.descent * size, .leading = m.leading * size,
                         .underline = m.underline * size, .thickness = m.thickness * size,
                         .x_height = m.x_height * size, .space = m.space * size};
}

void vtext_glyphs_of(int32_t number, const uint32_t *characters, int32_t count, uint16_t *glyphs) {
  if (FAILED(IDWriteFontFace5_GetGlyphIndices(vtext_font_at(number), characters, (UINT32)count, glyphs)))
    memset(glyphs, 0, (size_t)count * sizeof *glyphs);
}

int32_t vtext_fallback(IDWriteTextAnalysisSource *source, int32_t from, int32_t *length, int32_t like, float *scale) {
  const face *f = face_at(like);
  int32_t weight = f->weight, italic = f->italic;
  UINT32 mapped = 0;
  IDWriteFont *font = NULL;
  *scale = 1;
  HRESULT done = IDWriteFontFallback_MapCharacters(others, source, (UINT32)from, (UINT32)*length, NULL, NULL,
                                                   (DWRITE_FONT_WEIGHT)weight,
                                                   italic ? DWRITE_FONT_STYLE_ITALIC : DWRITE_FONT_STYLE_NORMAL,
                                                   DWRITE_FONT_STRETCH_NORMAL, &mapped, &font, scale);
  if (SUCCEEDED(done) && mapped) *length = min(*length, (int32_t)mapped);
  if (FAILED(done) || !font) return -1;
  IDWriteFontFace5 *found = made_of(font, weight);
  IDWriteFont_Release(font);
  return found ? number_of(found, weight, italic) : -1;
}
