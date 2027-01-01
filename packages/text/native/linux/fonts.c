// system.h's faces on fontconfig, which finds them, FreeType, which draws them, and HarfBuzz, which measures them.
#define _GNU_SOURCE
#include "fonts.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../common.h"
#include "desktop.h"

FT_Library vt_freetype(void) {
  static FT_Library library;
  static bool tried;
  if (!tried && vt_libraries() && FT_Init_FreeType(&library)) library = NULL;
  if (!tried && library && !FcInit()) library = NULL;
  tried = true;
  return library;
}

// --- A font of fontconfig's as a face.

// Where fontconfig has it on that axis.
static double place(const void *of, FT_ULong tag, double otherwise) {
  const char name[6] = {(char)(tag >> 24), (char)(tag >> 16), (char)(tag >> 8), (char)tag, '=', 0};
  const char *value = strstr(of, name);
  return value ? strtod(value + 5, NULL) : otherwise;
}

// The number of the font `found` as it should look; -1 when it can't be used.
static int32_t face_of(FcPattern *found, int32_t weight, int32_t italic, const char *kind) {
  FcChar8 *file;
  int index = 0, slant = FC_SLANT_ROMAN;
  double is = FC_WEIGHT_REGULAR;
  FcBool outlines = FcFalse, colored = FcFalse, thin = FcFalse;
  FcMatrix *turned = NULL;
  if (!vt_freetype() || FcPatternGetString(found, FC_FILE, 0, &file) != FcResultMatch) return -1;
  FcPatternGetInteger(found, FC_INDEX, 0, &index);
  FcPatternGetInteger(found, FC_SLANT, 0, &slant);
  FcPatternGetDouble(found, FC_WEIGHT, 0, &is);
  FcPatternGetBool(found, FC_SCALABLE, 0, &outlines);
  FcPatternGetBool(found, FC_COLOR, 0, &colored);
  // fontconfig's usual rules say what is still to be done to it, and call it bold and slanted already.
  FcPatternGetBool(found, FC_EMBOLDEN, 0, &thin);
  FcPatternGetMatrix(found, FC_MATRIX, 0, &turned);
  bool upright = slant == FC_SLANT_ROMAN || (turned && turned->xy != 0);
  if (!outlines && !colored) return -1; // pictures of a few sizes, in black

  FcChar8 *text;
  const char *said = FcPatternGetString(found, "fontvariations", 0, &text) == FcResultMatch ? (const char *)text : "";
  return vt_face_new(&(vt_found){.file = (const char *)file, .index = index, .light = (thin || FcWeightToOpenTypeDouble(is) < 550), .upright = upright,
                                 .place = place, .of = said}, weight, italic, kind);
}

// --- Finding.

static FcPattern *wish(const char *family, int32_t weight, int32_t italic, const char *language) {
  FcPattern *p = FcPatternCreate();
  if (family[0]) FcPatternAddString(p, FC_FAMILY, (const FcChar8 *)family);
  FcPatternAddDouble(p, FC_WEIGHT, FcWeightFromOpenTypeDouble(weight));
  FcPatternAddInteger(p, FC_SLANT, italic ? FC_SLANT_ITALIC : FC_SLANT_ROMAN);
  if (language[0]) {
    // fontconfig tells the two ways to write Chinese apart by country.
    bool chinese = !strncasecmp(language, "zh", 2);
    bool old = strcasestr(language, "Hant") || strcasestr(language, "TW") || strcasestr(language, "HK");
    FcPatternAddString(p, FC_LANG, (const FcChar8 *)(chinese ? (old ? "zh-tw" : "zh-cn") : language));
  }
  return p;
}

static bool is_generic(const char *family) {
  static const char *const all[] = {"sans-serif", "serif", "monospace", "emoji"};
  for (int i = 0; i < 4; i++) if (!strcasecmp(family, all[i])) return true;
  return !family[0];
}

// These are always there; where a system has no font, a number for nothing.
static int32_t none_at_all(void) {
  static bool said;
  if (!vt_face_count() && !said) fputs("velvet: no text can be drawn: this system has no fonts\n", stderr);
  said = true;
  return 0;
}

// The fonts of files that the program brought, apart from the system's: fontconfig would give a system's font of the same
// name before one of these.
static FcConfig *brought;

int32_t vtext_add(const char *given) {
  static char **known;
  static int32_t count;
  // In full: each weight opens it anew, and the program may have gone to another folder by then.
  char path[PATH_MAX];
  if (!vt_freetype() || !realpath(given, path)) return 0;
  for (int32_t i = 0; i < count; i++) if (!strcmp(known[i], path)) return 1;
  // (fontconfig takes a file that is none as well: it would find no font in it.)
  FT_Face f;
  if (FT_New_Face(vt_freetype(), path, 0, &f)) return 0;
  FT_Done_Face(f);
  if (!brought) brought = FcConfigCreate();
  if (!brought || !FcConfigAppFontAddFile(brought, (const FcChar8 *)path)) return 0;
  known = realloc(known, (size_t)(count + 1) * sizeof *known);
  known[count++] = strdup(path);
  return 1;
}

static bool is_family(FcPattern *font, const char *family) {
  FcChar8 *its;
  for (int i = 0; FcPatternGetString(font, FC_FAMILY, i, &its) == FcResultMatch; i++)
    if (!FcStrCmpIgnoreCase(its, (const FcChar8 *)family)) return true;
  return false;
}

int32_t vtext_find(const char *family, int32_t weight, int32_t italic) {
  bool generic = is_generic(family);
  // The font of the user's desktop, if it is there.
  char own[VT_FAMILY];
  strcpy(own, !family[0] && vt_freetype() ? vt_desktop_font() : "");
  while (own[0] && !is_generic(own)) {
    int32_t face = vtext_find(own, weight, italic);
    if (face >= 0) return face;
    if (!vt_less_style(own)) break;
  }
  if (!vt_freetype()) return generic ? 0 : -1;
  const char *name = family[0] ? family : "system-ui";
  FcPattern *p = wish(name, weight, italic, "");
  // The system's own rules put another in a family's place: only for the kinds, whose place they are.
  if (generic) FcConfigSubstitute(NULL, p, FcMatchPattern);
  FcDefaultSubstitute(p);
  FcResult result;
  FcPattern *found = !generic && brought ? FcFontMatch(brought, p, &result) : NULL;
  if (found && !is_family(found, family)) {
    FcPatternDestroy(found);
    found = NULL;
  }
  if (!found) found = FcFontMatch(NULL, p, &result);
  if (!found) {
    FcPatternDestroy(p);
    return generic ? none_at_all() : -1;
  }
  bool same = generic || is_family(found, family);
  int spacing = 0;
  FcPatternGetInteger(found, FC_SPACING, 0, &spacing);
  const char *kind = !strcasecmp(family, "monospace") || spacing == FC_MONO ? "monospace"
                     : !strcasecmp(family, "serif")                         ? "serif"
                                                                            : "sans-serif";
  int32_t face = same ? face_of(found, weight, italic, kind) : -1;
  FcPatternDestroy(found);
  // The best one for a kind may be made of pictures only: then the next that can be drawn.
  FcFontSet *next = face < 0 && generic ? FcFontSort(NULL, p, FcTrue, NULL, &result) : NULL;
  for (int i = 0; next && face < 0 && i < next->nfont; i++) face = face_of(next->fonts[i], weight, italic, kind);
  if (next) FcFontSetDestroy(next);
  FcPatternDestroy(p);
  if (face < 0 && generic) face = none_at_all();
  return face;
}

// --- What a face lacks.

// The system's fonts for a wish, the best first. Few are ever asked for.
typedef struct {
  char language[32];
  const char *kind;
  int32_t weight, italic;
  FcPattern *asked;
  FcFontSet *fonts; // without those whose characters all are in the ones before
  FcFontSet *all;   // with them; NULL: nobody asked yet
} choice;
static choice choices[32];
static int32_t choice_count;

static choice *choice_for(const vt_face *f, const char *language) {
  if (strlen(language) >= sizeof choices[0].language) language = "";
  for (int32_t i = 0; i < choice_count; i++) {
    choice *c = &choices[i];
    if (c->weight == f->weight && c->italic == f->italic && c->kind == f->kind && !strcmp(c->language, language)) return c;
  }
  if (choice_count == 32) {
    // (Somebody goes through all languages: from the start again.)
    for (int32_t i = 0; i < 32; i++) {
      FcPatternDestroy(choices[i].asked);
      if (choices[i].fonts) FcFontSetDestroy(choices[i].fonts);
      if (choices[i].all) FcFontSetDestroy(choices[i].all);
    }
    choice_count = 0;
  }
  choice *c = &choices[choice_count++];
  *c = (choice){.kind = f->kind, .weight = f->weight, .italic = f->italic};
  strcpy(c->language, language);
  c->asked = wish(f->kind, f->weight, f->italic, language);
  FcConfigSubstitute(NULL, c->asked, FcMatchPattern);
  FcDefaultSubstitute(c->asked);
  FcResult result;
  c->fonts = FcFontSort(NULL, c->asked, FcTrue, NULL, &result);
  return c;
}

// Shows nothing by itself, so no font needs it.
static bool shows(uint32_t c) {
  return !(c == 0x200C || c == 0x200D || (c >= 0xFE00 && c <= 0xFE0F) || c < 0x20 ||
           (c < 0x10000 && vtext_is_control((uint16_t)c)) || (c >= 0xE0000 && c < 0xE1000));
}
static bool font_has(FcPattern *font, const uint32_t *characters, int32_t count) {
  FcCharSet *set;
  if (FcPatternGetCharSet(font, FC_CHARSET, 0, &set) != FcResultMatch) return false;
  for (int32_t i = 0; i < count; i++) if (shows(characters[i]) && !FcCharSetHasChar(set, characters[i])) return false;
  return true;
}

// Found lately, by the first character of graphemes that have no other: a text asks for the same few again and again.
static struct {
  uint32_t character;
  int32_t from, face;
  char language[32];
} lately[1024];

static bool is_colored(FcPattern *font) {
  FcBool colored = FcFalse;
  FcPatternGetBool(font, FC_COLOR, 0, &colored);
  return colored;
}
static int32_t look_for(const vt_face *f, const uint32_t *characters, int32_t count, bool plain, const char *language) {
  choice *c = choice_for(f, language);
  // A plain font may have nothing that the one in colour lacks.
  FcResult result;
  if (plain && !c->all) c->all = FcFontSort(NULL, c->asked, FcFalse, NULL, &result);
  const FcFontSet *from = plain ? c->all : c->fonts;
  // All of it from one font; or else its letter, and an accent goes without.
  for (int32_t much = count; much > 0; much = much > 1 ? 1 : 0) {
    for (int i = 0; from && i < from->nfont; i++) {
      if (!font_has(from->fonts[i], characters, much) || (plain && is_colored(from->fonts[i]))) continue;
      FcPattern *whole = FcFontRenderPrepare(NULL, c->asked, from->fonts[i]);
      int32_t face = whole ? face_of(whole, f->weight, f->italic, f->kind) : -1;
      if (whole) FcPatternDestroy(whole);
      if (face >= 0) return face;
    }
  }
  return -1;
}

int32_t vt_emoji_face(uint32_t character) {
  static int32_t colored = -2;
  if (colored == -2) colored = vtext_find("emoji", 400, 0);
  return colored >= 0 && vt_has(vt_face_at(colored), character) ? colored : -1;
}

int32_t vt_face_for(int32_t face, const uint32_t *characters, int32_t count, bool plain, const char *language) {
  const vt_face *f = vt_face_at(face);
  if (!f) return -1;
  uint32_t place = (characters[0] ^ (uint32_t)face * 31u) % 1024;
  bool simple = count == 1 && !plain && strlen(language) < sizeof lately[0].language;
  if (simple && lately[place].character == characters[0] && lately[place].from == face &&
      !strcmp(lately[place].language, language)) return lately[place].face;
  vt_face wished = *f;
  int32_t found = look_for(&wished, characters, count, plain, language);
  if (found < 0 && plain) found = look_for(&wished, characters, count, false, language);
  if (simple) {
    lately[place].character = characters[0];
    lately[place].from = face;
    lately[place].face = found;
    strcpy(lately[place].language, language);
  }
  return found;
}
