// system.h on CoreFoundation: graphemes, words, places to break and to hyphenate, letters and directions. Compiled without
// ARC: every Create and Copy has its CFRelease.
#include "system_fonts.h"

#include "../system.h"

// The locale of a language, NULL (the user's) for "". The last one is kept: a text asks again and again.
static CFLocaleRef locale_of(const char *language) {
  static char name[64];
  static CFLocaleRef locale;
  if (!language[0]) return NULL;
  if (locale && !strcmp(name, language)) return locale;
  CFStringRef s = CFStringCreateWithCString(NULL, language, kCFStringEncodingUTF8);
  if (!s) return NULL;
  if (locale) CFRelease(locale);
  locale = CFLocaleCreate(NULL, s);
  CFRelease(s);
  strlcpy(name, strlen(language) < sizeof name ? language : "", sizeof name);
  return locale;
}

// Never one grapheme with another of these beside it: most letters of long texts, so most are not asked about.
static bool stands_alone(unichar c) {
  return c < 0x300 || (c >= 0x3041 && c <= 0x3096) || (c >= 0x30A1 && c <= 0x30FA) ||
         (c >= 0x4E00 && c <= 0x9FFF);
}

// One half of a flag, of two units, begins at `i`.
static bool is_flag(const uint16_t *u, CFIndex length, CFIndex i) {
  return i + 1 < length && u[i] == 0xD83C && u[i + 1] >= 0xDDE6 && u[i + 1] <= 0xDDFF;
}

static void graphemes(CFStringRef s, const uint16_t *u, CFIndex length, uint8_t *into) {
  for (CFIndex i = 0; i < length;) {
    into[i] |= VTEXT_GRAPHEME;
    if (stands_alone(u[i]) && (i + 1 == length || stands_alone(u[i + 1]))) {
      i++;
      continue;
    }
    // CoreFoundation looks back to the first of a row of flags for each, to know which halves are pairs.
    if (is_flag(u, length, i) && is_flag(u, length, i + 2) &&
        (i + 4 == length || stands_alone(u[i + 4]) || is_flag(u, length, i + 4))) {
      i += 4;
      continue;
    }
    CFRange r = CFStringGetRangeOfComposedCharactersAtIndex(s, i);
    i = MAX(i + 1, r.location + r.length);
  }
}

static void words(CFStringRef s, CFIndex length, CFLocaleRef locale, uint8_t *into) {
  CFStringTokenizerRef parts = CFStringTokenizerCreate(NULL, s, CFRangeMake(0, length),
                                                       kCFStringTokenizerUnitWordBoundary, locale);
  CFStringTokenizerTokenType kind;
  while ((kind = CFStringTokenizerAdvanceToNextToken(parts)) != kCFStringTokenizerTokenNone) {
    CFRange r = CFStringTokenizerGetCurrentTokenRange(parts);
    into[r.location] |= VTEXT_SEGMENT;
    if (!(kind & kCFStringTokenizerTokenHasNonLettersMask)) into[r.location] |= VTEXT_WORD;
  }
  CFRelease(parts);
}

static void breaks(CFStringRef s, CFIndex length, CFLocaleRef locale, uint8_t *into) {
  // Kept, as making one takes longer than laying out a short text.
  static CFStringTokenizerRef parts;
  static CFLocaleRef of;
  CFRange all = CFRangeMake(0, length);
  if (parts && of == locale) {
    CFStringTokenizerSetString(parts, s, all);
  } else {
    if (parts) CFRelease(parts);
    if (of) CFRelease(of);
    parts = CFStringTokenizerCreate(NULL, s, all, kCFStringTokenizerUnitLineBreak, locale);
    of = locale ? (CFLocaleRef)CFRetain(locale) : NULL;
  }
  while (CFStringTokenizerAdvanceToNextToken(parts) != kCFStringTokenizerTokenNone) {
    CFRange r = CFStringTokenizerGetCurrentTokenRange(parts);
    into[r.location + r.length] |= VTEXT_BREAK;
  }
  CFStringTokenizerSetString(parts, CFSTR(""), CFRangeMake(0, 0));
}

static void hyphens(CFStringRef s, CFIndex length, CFLocaleRef locale, uint8_t *into) {
  UTF32Char mark = 0;
  for (CFIndex at = length; at > 0;) {
    at = CFStringGetHyphenationLocationBeforeIndex(s, at, CFRangeMake(0, length), 0, locale, &mark);
    if (at == kCFNotFound || at <= 0) return;
    into[at] |= VTEXT_HYPHEN;
  }
}

void vtext_marks(const uint16_t *u, int32_t length, const char *language, int32_t which, uint8_t *into) {
  CFLocaleRef locale = locale_of(language);
  CFStringRef s = CFStringCreateWithCharacters(NULL, u, length);
  if (which & VTEXT_GRAPHEME) graphemes(s, u, length, into);
  if (which & (VTEXT_SEGMENT | VTEXT_WORD)) words(s, length, locale, into);
  if (which & VTEXT_BREAK) breaks(s, length, locale, into);
  if ((which & VTEXT_HYPHEN) && vtext_hyphenates(language)) hyphens(s, length, locale, into);
  CFRelease(s);
}

int32_t vtext_hyphenates(const char *language) {
  CFLocaleRef locale = locale_of(language);
  return locale && CFStringIsHyphenationAvailableForLocale(locale);
}

bool vtext_is_letter(uint16_t c) {
  if (c < 0x80) return (c | 0x20) >= 'a' && (c | 0x20) <= 'z';
  return [[NSCharacterSet letterCharacterSet] characterIsMember:c];
}

// An accent and the like: NSCharacterSet counts it among the letters, but it has no direction of its own.
static bool is_accent(uint16_t c) {
  return c >= 0x300 && [[NSCharacterSet nonBaseCharacterSet] characterIsMember:c];
}

// Only the text up to the first letter of any kind matters, unless marks hide some of it. An emoji is none, nor is any other
// pair of surrogates taken for one: if it is a letter, that is seen when all up to the next is looked at.
bool vtext_reads_rtl(const uint16_t *u, int32_t length) {
  int32_t end = 0;
  bool plain = true, marked = false;
  for (; end < length && (!vtext_is_letter(u[end]) || is_accent(u[end])); end++) {
    if (u[end] >= 0x590) plain = false;
    if ((u[end] >= 0x202A && u[end] <= 0x202E) || (u[end] >= 0x2066 && u[end] <= 0x2069)) marked = true;
  }
  if (plain && end < length && u[end] < 0x590) return false;
  CFIndex n = marked ? length : MIN(end + 1, length);
  CFStringRef s = CFStringCreateWithCharacters(NULL, u, n);
  CFAttributedStringRef a = CFAttributedStringCreate(NULL, s, NULL);
  uint8_t *levels = malloc((size_t)n), *directions = malloc((size_t)n);
  CFAttributedStringGetBidiLevelsAndResolvedDirections(a, CFRangeMake(0, n), NSWritingDirectionNatural, levels,
                                                       directions);
  bool rtl = directions[0] == NSWritingDirectionRightToLeft;
  free(levels);
  free(directions);
  CFRelease(a);
  CFRelease(s);
  return rtl;
}
