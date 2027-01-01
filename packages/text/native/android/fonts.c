// system.h's faces on Android: the system finds them (its list of fonts, and its choice for a text), FreeType draws them, and HarfBuzz measures them.
// The choice works in an app only, whose Java has set up the system's fonts.
#include <android/font.h>
#include <android/font_matcher.h>
#include <android/system_fonts.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../common.h"
#include "../linux/fonts.h"

FT_Library vt_freetype(void) {
  static FT_Library library;
  static bool tried;
  if (!tried && FT_Init_FreeType(&library)) library = NULL;
  tried = true;
  return library;
}

// --- A font as a face.

// Where the system has it on that axis.
static double place(const void *of, FT_ULong tag, double otherwise) {
  for (size_t n = 0; n < AFont_getAxisCount(of); n++)
    if (AFont_getAxisTag(of, (uint32_t)n) == tag) return AFont_getAxisValue(of, (uint32_t)n);
  return otherwise;
}

// --- Finding.

// The system's choice for a text in a family of its own kinds.
static int32_t chosen(const char *kind, int32_t weight, int32_t italic, const char *language, const uint16_t *text, uint32_t length) {
  AFontMatcher *m = AFontMatcher_create();
  AFontMatcher_setStyle(m, (uint16_t)(weight < 1 ? 1 : weight > 1000 ? 1000 : weight), italic != 0);
  if (language[0]) AFontMatcher_setLocales(m, language);
  AFont *a = AFontMatcher_match(m, kind, text, length, NULL); // (how much of the text it is for isn't asked)
  const vt_found f = {.file = AFont_getFontFilePath(a), .index = (int32_t)AFont_getCollectionIndex(a), .light = AFont_getWeight(a) < 550,
                      .upright = !AFont_isItalic(a), .place = place, .of = a};
  int32_t face = vt_face_new(&f, weight, italic, kind);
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
  if (!i) return &all; // then no family is there by its name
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
  const vt_found f = {.file = best->file, .index = best->index, .light = best->weight < 550, .upright = !best->italic};
  return vt_face_new(&f, weight, italic, "sans-serif");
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

// One of the system's kinds, which is always there (system.h): without FreeType, or with a font that it can't open, it is face 0.
static int32_t always(const char *kind, int32_t weight, int32_t italic, const uint16_t *text, uint32_t length) {
  static bool said;
  const int32_t face = vt_freetype() ? chosen(kind, weight, italic, "", text, length) : -1;
  if (face < 0 && !vt_face_count() && !said) fputs("velvet: no text can be drawn: none of this system's fonts can be opened\n", stderr), said = true;
  return face < 0 ? 0 : face;
}

int32_t vtext_find(const char *family, int32_t weight, int32_t italic) {
  static const uint16_t letter[] = {'a'}, smile[] = {0xD83D, 0xDE00};
  if (!family[0] || !strcasecmp(family, "sans-serif")) return always("sans-serif", weight, italic, letter, 1);
  if (!strcasecmp(family, "serif")) return always("serif", weight, italic, letter, 1);
  if (!strcasecmp(family, "monospace")) return always("monospace", weight, italic, letter, 1);
  if (!strcasecmp(family, "emoji")) return always("sans-serif", weight, italic, smile, 2);
  if (!vt_freetype()) return -1;
  int32_t found = in(&brought, family, weight, italic);
  return found >= 0 ? found : in(system_fonts(), family, weight, italic);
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

// The system is asked for all of a grapheme and decides itself what matters more, a letter or its accent: only that the font has the first
// of them is looked at here. (On Linux, where each font is asked by us, one that has them all goes first.)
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
