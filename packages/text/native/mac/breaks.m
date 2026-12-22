// text.h on CoreFoundation: where graphemes and words begin. Compiled without ARC.
#import <Cocoa/Cocoa.h>

#include "../common.h"
#include "../text.h"
#include "breaks.h"

// Thai's and Lao's AM, which CoreFoundation parts from its letter.
static bool is_am(unichar c) { return c == 0xE33 || c == 0xEB3; }

// Never one grapheme with another of these beside it: most letters of long texts, so most are not asked about.
static bool stands_alone(unichar c) {
  return c < 0x300 || (c >= 0x3041 && c <= 0x3096) || (c >= 0x30A1 && c <= 0x30FA) ||
         (c >= 0x4E00 && c <= 0x9FFF);
}

// The end of the grapheme that starts at `i` in `s`, whose units are `u`.
static CFIndex grapheme_end(CFStringRef s, const uint16_t *u, CFIndex length, CFIndex i) {
  if (u[i] == '\r' && i + 1 < length && u[i + 1] == '\n') return i + 2;
  if (vtext_is_control(u[i])) return i + 1;
  if (stands_alone(u[i]) && (i + 1 == length || stands_alone(u[i + 1]))) return i + 1;
  for (;;) {
    CFRange r = CFStringGetRangeOfComposedCharactersAtIndex(s, i);
    i = MAX(i + 1, r.location + r.length);
    if (i >= length || !is_am(u[i])) return i;
  }
}

bool *vtext_graphemes(const uint16_t *u, int32_t length) {
  bool *starts = calloc((size_t)length + 1, sizeof *starts);
  CFStringRef s = CFStringCreateWithCharactersNoCopy(NULL, u, length, kCFAllocatorNull);
  for (CFIndex i = 0; i < length; i = grapheme_end(s, u, length, i)) starts[i] = true;
  starts[length] = true;
  CFRelease(s);
  return starts;
}

void vtext_breaks(const char *text, int64_t bytes, uint8_t *into) {
  int32_t length;
  uint16_t *u = vtext_utf16(text, bytes, &length);
  bool *starts = vtext_graphemes(u, length);
  for (int32_t i = 0; i <= length; i++) into[i] = starts[i] ? VTEXT_GRAPHEME : 0;
  free(starts);
  into[length] |= VTEXT_SEGMENT;
  if (length) {
    CFStringRef s = CFStringCreateWithCharacters(NULL, u, length);
    CFStringTokenizerRef words = CFStringTokenizerCreate(NULL, s, CFRangeMake(0, length),
                                                         kCFStringTokenizerUnitWordBoundary, NULL);
    CFStringTokenizerTokenType kind;
    while ((kind = CFStringTokenizerAdvanceToNextToken(words)) != kCFStringTokenizerTokenNone) {
      CFRange r = CFStringTokenizerGetCurrentTokenRange(words);
      into[r.location] |= VTEXT_SEGMENT;
      if (!(kind & kCFStringTokenizerTokenHasNonLettersMask)) into[r.location] |= VTEXT_WORD;
    }
    CFRelease(words);
    CFRelease(s);
    into[0] |= VTEXT_SEGMENT;
  }
  free(u);
}
