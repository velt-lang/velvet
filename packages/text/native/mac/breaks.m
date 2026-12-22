// text.h on CoreFoundation: where graphemes and words begin. Compiled without ARC.
#import <Cocoa/Cocoa.h>

#include "../text.h"

void vtext_breaks(const char *text, int64_t bytes, uint8_t *into) {
  @autoreleasepool {
    NSString *s = [[[NSString alloc] initWithBytes:text
                                            length:(NSUInteger)bytes
                                          encoding:NSUTF8StringEncoding] autorelease];
    CFIndex length = (CFIndex)s.length;
    memset(into, 0, (size_t)length + 1);
    into[length] = VTEXT_GRAPHEME | VTEXT_SEGMENT;
    if (!length) return;
    for (CFIndex i = 0; i < length;) {
      into[i] |= VTEXT_GRAPHEME;
      // CoreFoundation parts \r\n.
      bool pair = i + 1 < length && [s characterAtIndex:(NSUInteger)i] == '\r' &&
                  [s characterAtIndex:(NSUInteger)i + 1] == '\n';
      CFRange r = CFStringGetRangeOfComposedCharactersAtIndex((CFStringRef)s, i);
      i = pair ? i + 2 : MAX(i + 1, r.location + r.length);
    }
    CFStringTokenizerRef words = CFStringTokenizerCreate(NULL, (CFStringRef)s, CFRangeMake(0, length),
                                                         kCFStringTokenizerUnitWordBoundary, NULL);
    CFStringTokenizerTokenType kind;
    while ((kind = CFStringTokenizerAdvanceToNextToken(words)) != kCFStringTokenizerTokenNone) {
      CFRange r = CFStringTokenizerGetCurrentTokenRange(words);
      into[r.location] |= VTEXT_SEGMENT;
      if (!(kind & kCFStringTokenizerTokenHasNonLettersMask)) into[r.location] |= VTEXT_WORD;
    }
    CFRelease(words);
    into[0] |= VTEXT_SEGMENT;
  }
}
