// system.h on Windows' own ICU (icu.dll, since 10, 1903): graphemes, words, places to break, letters and directions. It is
// looked up at run time, as no import library names it. Windows has no rules to hyphenate by.
#include "win.h"

#include <stdlib.h>
#include <string.h>

enum { L = 0, R = 1, S = 8, B = 7, WS = 9, AL = 13, BN = 18, FSI = 19, LRI = 20, RLI = 21, PDI = 22 }; // u_charDirection
enum { JOIN_CAUSING = 1, DUAL, LEFT, RIGHT, TRANSPARENT_ };                                         // Joining_Type
enum { EMOJI = 57, JOINING_TYPE = 0x1007 };                                                         // of UProperty

typedef struct UBreakIterator UBreakIterator;
typedef struct UBiDi UBiDi;
#define FUNCTIONS(X)                                                                                      \
  X(int32_t, u_charDirection, (int32_t c))                                                                \
  X(int8_t, u_charType, (int32_t c))                                                                      \
  X(int32_t, u_getIntPropertyValue, (int32_t c, int32_t which))                                           \
  X(int8_t, u_hasBinaryProperty, (int32_t c, int32_t which))                                              \
  X(UBiDi *, ubidi_open, (void))                                                                          \
  X(void, ubidi_setPara, (UBiDi *b, const uint16_t *text, int32_t n, uint8_t level, uint8_t *given, int *error)) \
  X(const uint8_t *, ubidi_getLevels, (UBiDi *b, int *error))                                             \
  X(void, ubidi_close, (UBiDi *b))                                                                        \
  X(UBreakIterator *, ubrk_open, (int kind, const char *locale, const uint16_t *text, int32_t n, int *error)) \
  X(void, ubrk_setText, (UBreakIterator *b, const uint16_t *text, int32_t n, int *error))                 \
  X(int32_t, ubrk_next, (UBreakIterator *b))                                                              \
  X(int32_t, ubrk_following, (UBreakIterator *b, int32_t at))                                             \
  X(int32_t, ubrk_getRuleStatus, (UBreakIterator *b))                                                     \
  X(void, ubrk_close, (UBreakIterator *b))
static struct {
  int looked;
#define FIELD(result, name, arguments) result(*name) arguments;
  FUNCTIONS(FIELD)
} icu;
// `vtext_is_letter` and others come from any thread, without the lock.
static INIT_ONCE once = INIT_ONCE_STATIC_INIT;
static BOOL CALLBACK look(PINIT_ONCE o, PVOID given, PVOID *made) {
  (void)o, (void)given, (void)made;
  HMODULE lib = LoadLibraryExW(L"icu.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
  if (!lib) abort();
#define FIND(result, name, arguments) \
  if (!(icu.name = (result(*) arguments)(void *)GetProcAddress(lib, #name))) abort();
  FUNCTIONS(FIND)
  return TRUE;
}
static void start(void) { InitOnceExecuteOnce(&once, look, NULL, NULL); }

static bool high(uint16_t c) { return c >= 0xD800 && c <= 0xDBFF; }
static bool low(uint16_t c) { return c >= 0xDC00 && c <= 0xDFFF; }
uint32_t vtext_character(const uint16_t *u, int32_t length, int32_t i) {
  bool pair = high(u[i]) && i + 1 < length && low(u[i + 1]);
  return pair ? 0x10000 + ((uint32_t)(u[i] - 0xD800) << 10) + (u[i + 1] - 0xDC00u) : u[i];
}

// --- Letters and directions

bool vtext_is_letter(uint16_t c) {
  if (c < 0x80) return (c | 0x20) >= 'a' && (c | 0x20) <= 'z';
  start();
  int8_t type = icu.u_charType(c);
  return type >= 1 && type <= 8; // the letters' five, the accents' three
}
bool vtext_is_emoji(uint32_t c) {
  start();
  return icu.u_hasBinaryProperty((int32_t)c, EMOJI);
}

bool vtext_reads_rtl(const uint16_t *u, int32_t length) {
  start();
  int32_t inside = 0; // isolates, of which what they hold tells nothing
  for (int32_t i = 0; i < length; i++) {
    uint32_t c = vtext_character(u, length, i);
    if (c > 0xFFFF) i++;
    int32_t d = icu.u_charDirection((int32_t)c);
    if (d >= FSI && d <= RLI) inside++;
    else if (d == PDI) inside -= inside > 0;
    else if (!inside && (d == L || d == R || d == AL)) return d != L;
  }
  return false;
}

void vtext_levels(const uint16_t *u, int32_t length, bool rtl, uint8_t *into) {
  memset(into, rtl, (size_t)length);
  bool plain = !rtl;
  for (int32_t i = 0; plain && i < length; i++) plain = u[i] < 0x590;
  if (plain) return;
  start();
  int error = 0;
  UBiDi *b = icu.ubidi_open();
  icu.ubidi_setPara(b, u, length, rtl, NULL, &error);
  const uint8_t *levels = error <= 0 ? icu.ubidi_getLevels(b, &error) : NULL;
  if (levels && error <= 0) memcpy(into, levels, (size_t)length);
  icu.ubidi_close(b);
}
bool vtext_trails(uint16_t c) {
  start();
  int32_t d = icu.u_charDirection(c);
  return d == WS || d == S || d == B || d == BN || (d >= 11 && d <= 12) || (d >= 14 && d <= 16) || (d >= FSI && d <= PDI);
}

bool vtext_joins(const uint16_t *u, int32_t length, int32_t i) {
  if (i <= 0 || i >= length || u[i] < 0x300 || u[i - 1] < 0x300) return false;
  start();
  int32_t type = TRANSPARENT_, k = i;
  while (type == TRANSPARENT_ && k > 0) {
    k -= k > 1 && low(u[k - 1]) && high(u[k - 2]) ? 2 : 1;
    type = icu.u_getIntPropertyValue((int32_t)vtext_character(u, length, k), JOINING_TYPE);
  }
  if (type != JOIN_CAUSING && type != DUAL && type != LEFT) return false;
  type = TRANSPARENT_;
  for (k = i; type == TRANSPARENT_ && k < length; k++) {
    uint32_t c = vtext_character(u, length, k);
    type = icu.u_getIntPropertyValue((int32_t)c, JOINING_TYPE);
    if (c > 0xFFFF) k++;
  }
  return type == JOIN_CAUSING || type == DUAL || type == RIGHT;
}

// --- Where things begin and end

enum { CHARACTERS = 0, WORDS = 1, LINES = 2 }; // UBreakIteratorType

// Kept, as making one takes longer than laying out a short text; of the language asked for last.
static UBreakIterator *over(int kind, const char *language, const uint16_t *u, int32_t length) {
  static UBreakIterator *kept[3];
  static char of[3][160];  // longer than any that ICU knows
  start();
  int error = 0;
  if (strlen(language) >= sizeof of[kind]) language = "";
  if (kept[kind] && strcmp(of[kind], language)) {
    icu.ubrk_close(kept[kind]);
    kept[kind] = NULL;
  }
  if (!kept[kind]) {
    kept[kind] = icu.ubrk_open(kind, language, NULL, 0, &error);
    if (error > 0 || !kept[kind]) abort();
    strcpy(of[kind], language);
  }
  icu.ubrk_setText(kept[kind], u, length, &error);
  return kept[kind];
}

// Never one grapheme with another of these beside it: most letters of long texts, so most are not asked about.
static bool stands_alone(uint16_t c) {
  return (c < 0x300 && c != '\r' && c != '\n') || (c >= 0x3041 && c <= 0x3096) || (c >= 0x30A1 && c <= 0x30FA) ||
         (c >= 0x4E00 && c <= 0x9FFF);
}
static void graphemes(const uint16_t *u, int32_t length, uint8_t *into) {
  UBreakIterator *b = NULL;
  for (int32_t i = 0; i < length;) {
    into[i] |= VTEXT_GRAPHEME;
    if (stands_alone(u[i]) && (i + 1 == length || stands_alone(u[i + 1]))) {
      i++;
      continue;
    }
    if (!b) b = over(CHARACTERS, "", u, length);
    int32_t next = icu.ubrk_following(b, i);
    i = next > i ? next : length;
  }
}

void vtext_marks(const uint16_t *u, int32_t length, const char *language, int32_t which, uint8_t *into) {
  if (which & VTEXT_GRAPHEME) graphemes(u, length, into);
  if (which & (VTEXT_SEGMENT | VTEXT_WORD)) {
    UBreakIterator *b = over(WORDS, language, u, length);
    for (int32_t from = 0, to; from < length && (to = icu.ubrk_next(b)) > 0; from = to) {
      into[from] |= VTEXT_SEGMENT;
      if (icu.ubrk_getRuleStatus(b) >= 100) into[from] |= VTEXT_WORD; // below: no letters nor digits
    }
  }
  if (which & VTEXT_BREAK) {
    UBreakIterator *b = over(LINES, language, u, length);
    for (int32_t at; (at = icu.ubrk_next(b)) > 0;) into[at] |= VTEXT_BREAK;
  }
}

int32_t vtext_hyphenates(const char *language) {
  (void)language;
  return 0;
}
