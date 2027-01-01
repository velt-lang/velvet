// system.h's marks in a text, and unicode.h, by ICU. Without it: the simple rules, which part the scripts that need a
// dictionary nowhere, and let every character stand alone.
#include <dirent.h>
#include <dlfcn.h>
#include <iconv.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../common.h"
#include "libs.h"
#include "unicode.h"

// ICU's few functions that this needs, by its documentation, which promises that they stay as they are.
typedef struct UBreakIterator UBreakIterator;
typedef struct UBiDi UBiDi;
typedef int32_t UErrorCode; // above 0: it failed
#define FUNCTIONS(X) \
  X(int32_t, u_charDirection, (int32_t c)) \
  X(int8_t, u_hasBinaryProperty, (int32_t c, int32_t which)) \
  X(int32_t, u_getIntPropertyValue, (int32_t c, int32_t which)) \
  X(UBiDi *, ubidi_open, (void)) \
  X(void, ubidi_setPara, (UBiDi *, const uint16_t *text, int32_t length, uint8_t level, uint8_t *levels, UErrorCode *)) \
  X(const uint8_t *, ubidi_getLevels, (UBiDi *, UErrorCode *)) \
  X(UBreakIterator *, ubrk_open, (int32_t kind, const char *locale, const uint16_t *text, int32_t length, UErrorCode *)) \
  X(void, ubrk_close, (UBreakIterator *)) \
  X(void, ubrk_setText, (UBreakIterator *, const uint16_t *text, int32_t length, UErrorCode *)) \
  X(int32_t, ubrk_first, (UBreakIterator *)) \
  X(int32_t, ubrk_next, (UBreakIterator *)) \
  X(int32_t, ubrk_getRuleStatus, (UBreakIterator *))
#define DEFINE(gives, name, takes) static gives(*x_##name) takes;
FUNCTIONS(DEFINE)
enum { LEFT = 0, RIGHT = 1, ARABIC = 13, LRI = 20, RLI = 21, FSI = 19, PDI = 22 }; // u_charDirection's
enum { EMOJI = 58 };                                       // a property: Emoji_Presentation

// 1 when ICU is there.
static bool icu(void) {
  static int there = -1;
  if (there >= 0) return there;
  there = 0;
  // Android's own, from 12 on, whose functions have no number in their names; before that it gives an app none. Then, on Linux, only
  // the newest: another one may be of a program's own.
  void *lib = dlopen("libicu.so", RTLD_NOW | RTLD_LOCAL);
  int version = 120, numbered = !lib;
  for (; version >= 50 && !lib; version--) {
    char file[32];
    snprintf(file, sizeof file, "libicuuc.so.%d", version);
    lib = dlopen(file, RTLD_NOW | RTLD_LOCAL);
    if (lib) break;
  }
  const char *missing = NULL;
  char name[64];
#define FIND(gives, it, takes) \
  snprintf(name, sizeof name, "%s_%d", #it, version); \
  if (lib && !(*(void **)&x_##it = dlsym(lib, name)) && !(*(void **)&x_##it = dlsym(lib, #it))) missing = #it;
  FUNCTIONS(FIND)
  if (!lib) fputs("velvet: this system has no ICU (libicuuc.so, libicu.so): words, line ends and mixed directions of text are "
                  "guessed\n", stderr);
  else if (missing) fprintf(stderr, "velvet: libicu%s.so.%d has no %s: words, line ends and mixed directions of text "
                            "are guessed\n", numbered ? "uc" : "", numbered ? version : 0, missing);
  else there = 1;
  return there;
}

uint32_t vt_character(const uint16_t *u, int32_t length, int32_t i, int32_t *next) {
  uint32_t c = u[i];
  bool pair = c >= 0xD800 && c < 0xDC00 && i + 1 < length && u[i + 1] >= 0xDC00 && u[i + 1] < 0xE000;
  *next = i + (pair ? 2 : 1);
  return pair ? 0x10000 + ((c - 0xD800) << 10) + (u[i + 1] - 0xDC00u) : c;
}

// HarfBuzz knows what kind a character is as well, and which way its script reads.
static hb_unicode_general_category_t kind_of(uint32_t c) {
  return vt_libraries() ? hb_unicode_general_category(hb_unicode_funcs_get_default(), c)
                        : HB_UNICODE_GENERAL_CATEGORY_UNASSIGNED;
}
static bool is_mark(uint32_t c) {
  hb_unicode_general_category_t k = kind_of(c);
  return k == HB_UNICODE_GENERAL_CATEGORY_NON_SPACING_MARK || k == HB_UNICODE_GENERAL_CATEGORY_SPACING_MARK ||
         k == HB_UNICODE_GENERAL_CATEGORY_ENCLOSING_MARK;
}
static bool is_letter(uint32_t c) {
  if (c < 0x80) return (c | 0x20) >= 'a' && (c | 0x20) <= 'z';
  hb_unicode_general_category_t k = kind_of(c);
  return k == HB_UNICODE_GENERAL_CATEGORY_LOWERCASE_LETTER || k == HB_UNICODE_GENERAL_CATEGORY_MODIFIER_LETTER ||
         k == HB_UNICODE_GENERAL_CATEGORY_OTHER_LETTER || k == HB_UNICODE_GENERAL_CATEGORY_TITLECASE_LETTER ||
         k == HB_UNICODE_GENERAL_CATEGORY_UPPERCASE_LETTER;
}
bool vtext_is_letter(uint16_t c) { return is_letter(c) || (c >= 0x300 && is_mark(c)); }

bool vt_is_emoji(uint32_t c) {
  if (c < 0x231A) return false;
  return icu() ? x_u_hasBinaryProperty((int32_t)c, EMOJI) : c >= 0x1F300 && c < 0x1FB00;
}

enum { JOINING_TYPE = 0x1007 }; // a property, and its values
enum { JOIN_CAUSING = 1, DUAL = 2, LEFT_JOINING = 3, RIGHT_JOINING = 4, TRANSPARENT_JOINING = 5 };
static int32_t joining_of(uint32_t c) {
  if (icu()) return x_u_getIntPropertyValue((int32_t)c, JOINING_TYPE);
  // Without ICU all letters of these scripts join: rather no space than one inside a word.
  if (is_mark(c)) return TRANSPARENT_JOINING;
  hb_script_t s = c == 0x200D || c == 0x640 ? HB_SCRIPT_ARABIC : hb_unicode_script(hb_unicode_funcs_get_default(), c);
  bool joined = s == HB_SCRIPT_ARABIC || s == HB_SCRIPT_SYRIAC || s == HB_SCRIPT_MONGOLIAN || s == HB_SCRIPT_NKO ||
                s == HB_SCRIPT_MANDAIC || s == HB_SCRIPT_MANICHAEAN || s == HB_SCRIPT_PHAGS_PA || s == HB_SCRIPT_ADLAM ||
                s == HB_SCRIPT_PSALTER_PAHLAVI || s == HB_SCRIPT_HANIFI_ROHINGYA || s == HB_SCRIPT_SOGDIAN;
  return joined && (is_letter(c) || c == 0x200D) ? DUAL : 0;
}
bool vt_joins(const uint16_t *u, int32_t length, int32_t i) {
  if (i <= 0 || i >= length || u[i] < 0x300 || u[i - 1] < 0x300) return false;
  int32_t type = TRANSPARENT_JOINING;
  for (int32_t k = i, next; type == TRANSPARENT_JOINING && k > 0;) {
    k -= k > 1 && u[k - 1] >= 0xDC00 && u[k - 1] < 0xE000 && u[k - 2] >= 0xD800 && u[k - 2] < 0xDC00 ? 2 : 1;
    type = joining_of(vt_character(u, length, k, &next));
  }
  if (type != JOIN_CAUSING && type != DUAL && type != LEFT_JOINING) return false;
  type = TRANSPARENT_JOINING;
  for (int32_t k = i; type == TRANSPARENT_JOINING && k < length;) type = joining_of(vt_character(u, length, k, &k));
  return type == JOIN_CAUSING || type == DUAL || type == RIGHT_JOINING;
}

// --- Directions.

// LEFT, RIGHT, or -1 for what has none.
static int strong(uint32_t c) {
  if (c < 0x590) return is_letter(c) ? LEFT : -1;
  if (icu()) {
    int32_t d = x_u_charDirection((int32_t)c);
    return d == LEFT ? LEFT : d == RIGHT || d == ARABIC ? RIGHT : -1;
  }
  if (c == 0x200E || c == 0x200F) return c == 0x200F;
  if (!is_letter(c)) return -1;
  hb_script_t s = hb_unicode_script(hb_unicode_funcs_get_default(), c);
  return hb_script_get_horizontal_direction(s) == HB_DIRECTION_RTL ? RIGHT : LEFT;
}

bool vtext_reads_rtl(const uint16_t *u, int32_t length) {
  int32_t isolates = 0;
  for (int32_t i = 0, next; i < length; i = next) {
    uint32_t c = vt_character(u, length, i, &next);
    if (c >= 0x2066 && c <= 0x2068) isolates++;
    else if (c == 0x2069) isolates -= isolates > 0;
    int d = isolates ? -1 : strong(c);
    if (d >= 0) return d == RIGHT;
  }
  return false;
}

static bool is_digit(uint16_t c) { return c >= '0' && c <= '9'; }
// Letters by themselves, numbers as numbers, all else like what is on both sides of it, or like the paragraph.
static void simple_levels(const uint16_t *u, int32_t length, bool rtl, uint8_t *into) {
  int before = rtl;
  bool arabic = false;
  for (int32_t i = 0, next; i < length;) {
    int d = strong(vt_character(u, length, i, &next));
    if (d >= 0) {
      memset(into + i, d == RIGHT ? 1 : rtl ? 2 : 0, (size_t)(next - i));
      before = d;
      arabic = d == RIGHT && u[i] >= 0x600 && u[i] < 0x900;
      i = next;
      continue;
    }
    if (is_digit(u[i])) {
      // With what parts it: "3.5" always, "12-34" but after Arabic, where each is a number.
      int32_t past = i + 1;
      while (past < length && (is_digit(u[past]) || (past + 1 < length && is_digit(u[past + 1]) &&
                               strchr(arabic ? ".,:/" : ".,:/+-", u[past] < 0x80 ? u[past] : 'x')))) past++;
      memset(into + i, before == RIGHT || rtl ? 2 : 0, (size_t)(past - i));
      i = past;
      continue;
    }
    int32_t end = i;
    int after = rtl;
    while (end < length && (d = strong(vt_character(u, length, end, &next))) < 0 && !is_digit(u[end])) end = next;
    if (end < length) after = d >= 0 ? d : before;
    int is = before == after ? after : rtl;
    memset(into + i, is == RIGHT ? 1 : rtl ? 2 : 0, (size_t)(end - i));
    i = end;
  }
}

void vt_levels(const uint16_t *u, int32_t length, bool rtl, uint8_t *into) {
  // Most texts: nothing in it reads from the right.
  bool plain = !rtl;
  for (int32_t i = 0; i < length && plain; i++) plain = u[i] < 0x590 || (u[i] >= 0x3000 && u[i] < 0xD800);
  if (plain) {
    memset(into, 0, (size_t)length);
    return;
  }
  static UBiDi *bidi;
  UErrorCode failed = 0;
  if (icu()) {
    if (!bidi) bidi = x_ubidi_open();
    if (bidi) x_ubidi_setPara(bidi, u, length, rtl, NULL, &failed);
    const uint8_t *levels = bidi && failed <= 0 ? x_ubidi_getLevels(bidi, &failed) : NULL;
    if (levels && failed <= 0) {
      memcpy(into, levels, (size_t)length);
      return;
    }
  }
  simple_levels(u, length, rtl, into);
}

// --- Graphemes, words, line ends.

enum { CHARACTERS, WORDS, LINES };

// ICU's iterator of a kind over a text. Kept, as making one takes longer than most texts.
static UBreakIterator *over(int32_t kind, const char *language, const uint16_t *u, int32_t length) {
  static struct {
    UBreakIterator *it;
    char language[64];
  } kept[3];
  if (!icu()) return NULL;
  UErrorCode failed = 0;
  if (strlen(language) >= sizeof kept[0].language) language = "";
  if (kept[kind].it && strcmp(kept[kind].language, language)) {
    x_ubrk_close(kept[kind].it);
    kept[kind].it = NULL;
  }
  if (!kept[kind].it) {
    kept[kind].it = x_ubrk_open(kind, language, NULL, 0, &failed);
    if (failed > 0) kept[kind].it = NULL;
    strcpy(kept[kind].language, language);
  }
  if (!kept[kind].it) return NULL;
  failed = 0;
  x_ubrk_setText(kept[kind].it, u, length, &failed);
  return failed > 0 ? NULL : kept[kind].it;
}

static void simple_marks(const uint16_t *u, int32_t length, int32_t which, uint8_t *into) {
  bool before = false;
  for (int32_t i = 0, next; i < length; i = next) {
    uint32_t c = vt_character(u, length, i, &next);
    bool joins = i && (is_mark(c) || c == 0x200D || (c >= 0xFE00 && c <= 0xFE0F) || u[i - 1] == 0x200D);
    if (joins) continue;
    bool word = is_letter(c) || (c >= '0' && c <= '9');
    int32_t found = VTEXT_GRAPHEME;
    if (!i || !word || !before || c >= 0x2E80) found |= VTEXT_SEGMENT | (word ? VTEXT_WORD : 0);
    bool apart = c >= 0x2E80 && word; // ideographs, kana and Hangul
    if (i && (vtext_is_space(u[i - 1]) || u[i - 1] == '-' || u[i - 1] == 0xAD || u[i - 1] == 0x200B || apart))
      found |= VTEXT_BREAK;
    into[i] |= (uint8_t)(found & which);
    before = word;
  }
}

// --- Hyphens, by libhyphen and the dictionaries of LibreOffice, where they are installed.

typedef struct HyphenDict HyphenDict;
static HyphenDict *(*x_hnj_hyphen_load)(const char *file);
static void (*x_hnj_hyphen_free)(HyphenDict *);
static int (*x_hnj_hyphen_hyphenate2)(HyphenDict *, const char *word, int size, char *hyphens, char *joined, char ***rep,
                                      int **pos, int **cut);

#ifndef VT_HYPHENS // (a test has its own)
#define VT_HYPHENS "/usr/share/hyphen"
#endif
// The file for a language, "" when there is none: of its country, of the country that has its name, or any.
static void file_for(const char *language, char into[512]) {
  into[0] = 0;
  char first[16] = "", country[16] = "";
  sscanf(language, "%15[A-Za-z]%*[-_]%15[A-Za-z]", first, country);
  size_t n = strlen(first);
  if (n < 2) return;
  int best = 0;
  DIR *d = opendir(VT_HYPHENS);
  for (struct dirent *f; d && (f = readdir(d));) {
    const char *name = f->d_name;
    size_t whole = strlen(name);
    if (strncmp(name, "hyph_", 5) || strncasecmp(name + 5, first, n) || whole < 9 || strcmp(name + whole - 4, ".dic")) continue;
    const char *rest = name + 5 + n;
    if (*rest != '_' && *rest != '.') continue;
    size_t more = *rest == '_' ? whole - 4 - (size_t)(rest + 1 - name) : 0;
    bool same = more && more == strlen(country) && !strncasecmp(rest + 1, country, more);
    bool home = more == n && !strncasecmp(rest + 1, first, n);
    bool american = more == 2 && !strncmp(rest + 1, "US", 2);
    int good = same ? 4 : !more || home ? 3 : american ? 2 : 1;
    if (good <= best) continue;
    best = good;
    snprintf(into, 512, "%s/%s", VT_HYPHENS, name);
  }
  if (d) closedir(d);
}

// The rules of a file; some take seconds to load, so those of a few files stay.
enum { FILES = 8, LANGUAGES = 32 };
typedef struct rules {
  char file[PATH_MAX]; // "": a free place
  HyphenDict *words; // NULL: the file is no good
  iconv_t to; // the letters as the dictionary has them
} rules;
static rules kept_rules[FILES];

static rules *load_rules(const char *file) {
  static int oldest;
  for (int i = 0; i < FILES; i++) if (!strcmp(kept_rules[i].file, file)) return &kept_rules[i];
  rules *r = &kept_rules[oldest];
  oldest = (oldest + 1) % FILES;
  if (r->words) x_hnj_hyphen_free(r->words);
  if (r->file[0] && r->to != (iconv_t)-1) iconv_close(r->to);
  *r = (rules){.to = (iconv_t)-1};
  strcpy(r->file, file);
  char letters[32] = "";
  FILE *f = fopen(file, "r");
  if (!f) return r;
  if (fscanf(f, "%31s", letters) != 1) letters[0] = 0;
  fclose(f);
  r->to = iconv_open(letters, "UTF-16LE");
  if (r->to != (iconv_t)-1) r->words = x_hnj_hyphen_load(file);
  return r;
}

// The rules for a language; NULL when there are none.
static const rules *rules_for(const char *language) {
  static int there = -1;
  if (there < 0) {
    void *lib = dlopen("libhyphen.so.0", RTLD_NOW | RTLD_LOCAL);
    there = lib && (*(void **)&x_hnj_hyphen_load = dlsym(lib, "hnj_hyphen_load")) &&
            (*(void **)&x_hnj_hyphen_free = dlsym(lib, "hnj_hyphen_free")) &&
            (*(void **)&x_hnj_hyphen_hyphenate2 = dlsym(lib, "hnj_hyphen_hyphenate2"));
  }
  // Which file a language has: the folder is read once for each.
  static struct { char language[64], file[PATH_MAX]; } known[LANGUAGES];
  static int next;
  if (!there || !language[0] || strlen(language) >= sizeof known[0].language) return NULL;
  int at = 0;
  while (at < LANGUAGES && strcmp(known[at].language, language)) at++;
  if (at == LANGUAGES) {
    at = next;
    next = (next + 1) % LANGUAGES;
    strcpy(known[at].language, language);
    char name[512];
    file_for(language, name);
    // Where a link leads: those of several countries are one file.
    if (!name[0] || !realpath(name, known[at].file)) known[at].file[0] = 0;
  }
  const rules *r = known[at].file[0] ? load_rules(known[at].file) : NULL;
  return r && r->words ? r : NULL;
}

int32_t vtext_hyphenates(const char *language) { return rules_for(language) != NULL; }

static void hyphenate(const rules *r, const uint16_t *u, int32_t length, uint8_t *into) {
  // Letter by letter: the answer counts them as the dictionary writes them.
  enum { MOST = 256 };
  char word[MOST * 4], marks[MOST * 4 + 8];
  int32_t unit_after[MOST * 4], n = 0;
  if (length > MOST) return;
  for (int32_t i = 0, next; i < length; i = next) {
    uint32_t c = vt_character(u, length, i, &next);
    uint16_t small[2] = {u[i], next - i > 1 ? u[i + 1] : 0};
    if (next - i == 1) small[0] = (uint16_t)(c < 0x80 ? c | 0x20 : (c >= 0xC0 && c < 0xDF) || (c >= 0x410 && c < 0x430) ? c + 0x20 : c);
    char *from = (char *)small, *to = word + n;
    size_t left = (size_t)(next - i) * 2, room = 4;
    if (iconv(r->to, &from, &left, &to, &room) == (size_t)-1) {
      iconv(r->to, NULL, NULL, NULL, NULL);
      return; // a letter that the language doesn't have
    }
    for (int32_t past = (int32_t)(to - word); n < past; n++) unit_after[n] = next;
  }
  char **rep = NULL;
  int *pos = NULL, *cut = NULL;
  memset(marks, 0, sizeof marks);
  // (With `rep`, a word would be written otherwise when it is parted, "Schiff-fahrt": those places are left out.)
  if (n < 2 || x_hnj_hyphen_hyphenate2(r->words, word, n, marks, NULL, &rep, &pos, &cut)) return;
  int32_t letter = 0;
  for (int32_t i = 0; i < n; i++) {
    // One mark for each letter, however many bytes it has.
    if (i + 1 < n && unit_after[i + 1] == unit_after[i]) continue;
    if ((marks[letter] & 1) && !(rep && rep[letter]) && unit_after[i] < length) into[unit_after[i]] |= VTEXT_HYPHEN;
    letter++;
  }
  if (rep) for (int32_t i = 0; i < letter; i++) free(rep[i]);
  free(rep);
  free(pos);
  free(cut);
}

void vtext_marks(const uint16_t *u, int32_t length, const char *language, int32_t which, uint8_t *into) {
  int32_t left = which;
  UBreakIterator *it;
  if ((which & VTEXT_GRAPHEME) && (it = over(CHARACTERS, language, u, length))) {
    left &= ~VTEXT_GRAPHEME;
    for (int32_t i = x_ubrk_first(it); i >= 0 && i < length; i = x_ubrk_next(it)) into[i] |= VTEXT_GRAPHEME;
  }
  if ((which & (VTEXT_SEGMENT | VTEXT_WORD)) && (it = over(WORDS, language, u, length))) {
    left &= ~(VTEXT_SEGMENT | VTEXT_WORD);
    // What a part is, ICU says at its end.
    for (int32_t from = x_ubrk_first(it), to; (to = x_ubrk_next(it)) >= 0; from = to)
      into[from] |= (uint8_t)((VTEXT_SEGMENT | (x_ubrk_getRuleStatus(it) >= 100 ? VTEXT_WORD : 0)) & which);
  }
  if ((which & VTEXT_BREAK) && (it = over(LINES, language, u, length))) {
    left &= ~VTEXT_BREAK;
    x_ubrk_first(it);
    for (int32_t i; (i = x_ubrk_next(it)) >= 0;) into[i] |= VTEXT_BREAK;
  }
  const rules *r = which & VTEXT_HYPHEN ? rules_for(language) : NULL;
  if (r) hyphenate(r, u, length, into);
  left &= ~VTEXT_HYPHEN;
  if (left) simple_marks(u, length, left, into);
}
