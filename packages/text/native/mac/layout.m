// text.h on CoreText: layouts. Compiled without ARC: every Create and Copy has its CFRelease.
//
// CoreText proposes where a line ends; `ends_at` and the glyphs' own sum, added up as src/compose.velt does
// it, decide. So a line's width is one number, the same for the check and for the caller, and a text laid
// out at the width it came to gives the same lines.
#import <Cocoa/Cocoa.h>

#include "../common.h"
#include "breaks.h"
#include "fonts.h"

struct vtext_layout {
  vtext_info info;
  vtext_glyph *glyphs;
  vtext_place *places;
  vtext_line *lines;
  int32_t glyph_room, line_room;
};

static const double UNLIMITED = 1e7;
// CoreText is asked for lines this much wider: a proposal that's too long is found out at once.
static const double SLACK = 1;

// The longest word looked at whole, in UTF-16 units: to hyphenate it, or to join its letters.
enum { WORD = 128 };
// What is typeset at once, and how far from its end a line must stay unless its paragraph ends there:
// CoreText's search for a line's end takes time in step with all the text it holds.
enum { WINDOW = 1024, MARGIN = WORD + 32 };

typedef struct paragraph {
  int32_t start;
  int32_t end;
  bool rtl;
  bool marked;  // holds marks that set directions for a stretch: any before a line may tell its order
} paragraph;

// The text while it is broken into lines.
typedef struct breaker {
  vtext_layout *layout;
  const uint16_t *u;
  int32_t length;
  int32_t *run_starts;
  int32_t run_count;
  NSArray *looks;  // the attributes of each run, left to right and right to left
  paragraph *paragraphs;
  int32_t paragraph_count;
  double width;  // UNLIMITED: no limit
  CFLocaleRef locale;  // whose rules hyphenate, or NULL
  // What is typeset now: the text from `from` to `to`, for lines from `asked` on.
  NSAttributedString *window;
  CTTypesetterRef setter;
  int32_t from, to, asked;
  bool *graphemes;  // where they start
  bool *breaks;  // where lines may break in it, from `from` on; NULL until asked for
} breaker;

// The end of the grapheme at `i`, and the start of the one before, `least` at the least.
static int32_t grapheme_end(const breaker *b, int32_t i) {
  do i++;
  while (i < b->length && !b->graphemes[i]);
  return MIN(i, b->length);
}

static int32_t grapheme_before(const breaker *b, int32_t i, int32_t least) {
  do i--;
  while (i > least && !b->graphemes[i]);
  return MAX(i, least);
}

// A string typeset: it begins at `from` in the text, and from `added` on isn't in it: those glyphs are
// `cluster`'s.
typedef struct piece {
  CTLineRef line;
  int32_t from;
  int32_t added;
  int32_t cluster;
} piece;

// Where the line that starts at `start` stops: `*stop` at its newline, the result after it.
static int32_t newline_after(const uint16_t *u, int32_t length, int32_t start, int32_t *stop) {
  int32_t i = start;
  while (i < length && !vtext_ends_line(u[i])) i++;
  *stop = i;
  if (i + 1 < length && u[i] == '\r' && u[i + 1] == '\n') return i + 2;
  return i < length ? i + 1 : i;
}

// Glyphs and lines of the result.

static void add_glyphs(vtext_layout *l, CTRunRef run, const piece *p) {
  int32_t count = (int32_t)CTRunGetGlyphCount(run), at = l->info.glyphs;
  if (at + count > l->glyph_room) {
    l->glyph_room = (at + count) * 2;
    l->glyphs = realloc(l->glyphs, (size_t)l->glyph_room * sizeof *l->glyphs);
    l->places = realloc(l->places, (size_t)l->glyph_room * sizeof *l->places);
  }
  int32_t font = vtext_number_of(CFDictionaryGetValue(CTRunGetAttributes(run), kCTFontAttributeName));
  int32_t flags = CTRunGetStatus(run) & kCTRunStatusRightToLeft ? VTEXT_RTL : 0;
  size_t n = (size_t)count;
  CGGlyph *g = malloc(n * sizeof *g);
  CGPoint *o = malloc(n * sizeof *o);
  CGSize *a = malloc(n * sizeof *a);
  CFIndex *c = malloc(n * sizeof *c);
  CFRange all = CFRangeMake(0, 0);
  CTRunGetGlyphs(run, all, g);
  CTRunGetPositions(run, all, o);
  CTRunGetAdvances(run, all, a);
  CTRunGetStringIndices(run, all, c);
  for (int32_t i = 0; i < count; i++) {
    int32_t cluster = p->from + (int32_t)c[i], added = 0;
    if (cluster >= p->added) {
      cluster = p->cluster;
      added = VTEXT_ADDED;
    }
    l->glyphs[at + i] = (vtext_glyph){font, g[i], cluster, (float)o[i].x, (float)-o[i].y};
    l->places[at + i] = (vtext_place){(float)a[i].width, flags | added};
  }
  l->info.glyphs += count;
  free(g);
  free(o);
  free(a);
  free(c);
}

// Adds the piece's glyphs, frees its line, and gives the width of the text from `start` to `end` without
// the white space it ends with: to the bit what src/compose.velt `#part` finds.
static double put(vtext_layout *l, piece p, const uint16_t *u, int32_t start, int32_t end) {
  int32_t before = l->info.glyphs;
  CFArrayRef runs = CTLineGetGlyphRuns(p.line);
  for (CFIndex i = 0; i < CFArrayGetCount(runs); i++) add_glyphs(l, CFArrayGetValueAtIndex(runs, i), &p);
  CFRelease(p.line);
  while (end > start && vtext_is_space(u[end - 1])) end--;
  double left = INFINITY, right = -INFINITY;
  for (int32_t i = before; i < l->info.glyphs; i++) {
    if (l->glyphs[i].cluster >= end) continue;
    double x = l->glyphs[i].x;
    left = fmin(left, x);
    right = fmax(right, x + (double)l->places[i].advance);
  }
  return left < right ? right - left : 0;
}

static void drop(vtext_layout *l, int32_t glyphs) { l->info.glyphs = glyphs; }

// A line of the glyphs added since there were `before`.
static void add_line(vtext_layout *l, int32_t before, vtext_line r) {
  r.glyphs = l->info.glyphs - before;
  if (l->info.lines == l->line_room) {
    l->line_room = l->line_room ? l->line_room * 2 : 4;
    l->lines = realloc(l->lines, (size_t)l->line_room * sizeof *l->lines);
  }
  l->lines[l->info.lines++] = r;
}

// Paragraphs and their directions.

static bool is_letter(uint16_t c) {
  if (c < 0x80) return (c | 0x20) >= 'a' && (c | 0x20) <= 'z';
  return [[NSCharacterSet letterCharacterSet] characterIsMember:c];
}

// An accent and the like: NSCharacterSet counts it among the letters, but it has no direction of its own.
static bool is_accent(uint16_t c) {
  return c >= 0x300 && [[NSCharacterSet nonBaseCharacterSet] characterIsMember:c];
}

// The direction of the first strong letter. Only the text up to the first letter of any kind matters,
// unless marks hide some of it. An emoji is none, nor is any other pair of surrogates taken for one: if it
// is a letter, that is seen when all up to the next is looked at.
static bool reads_right_to_left(const uint16_t *u, const paragraph *p) {
  int32_t end = p->start;
  while (end < p->end && (!is_letter(u[end]) || is_accent(u[end]))) end++;
  if (end < p->end && u[end] < 0x590 && !p->marked) {
    bool plain = true;
    for (int32_t i = p->start; i < end && plain; i++) plain = u[i] < 0x590;
    if (plain) return false;
  }
  end = p->marked ? p->end : MIN(end + 1, p->end);
  CFIndex n = end - p->start;
  CFStringRef s = CFStringCreateWithCharacters(NULL, u + p->start, n);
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

static void find_paragraphs(breaker *b, int32_t direction) {
  int32_t room = 0;
  for (int32_t start = 0; start < b->length;) {
    paragraph p = {.start = start, .end = start, .rtl = direction == VTEXT_RIGHT_TO_LEFT};
    bool simple = true;
    while (p.end < b->length) {
      uint16_t c = b->u[p.end++];
      if (c >= 0x590) simple = false;
      if ((c >= 0x202A && c <= 0x202E) || (c >= 0x2066 && c <= 0x2069)) p.marked = true;
      if (!vtext_ends_paragraph(c)) continue;
      if (c == '\r' && p.end < b->length && b->u[p.end] == '\n') p.end++;
      break;
    }
    if (direction == VTEXT_AUTO && !simple) p.rtl = reads_right_to_left(b->u, &p);
    if (b->paragraph_count == room) {
      room = room ? room * 2 : 8;
      b->paragraphs = realloc(b->paragraphs, (size_t)room * sizeof p);
    }
    b->paragraphs[b->paragraph_count++] = p;
    start = p.end;
  }
}

// The paragraph `at` is in.
static const paragraph *paragraph_of(const breaker *b, int32_t at) {
  int32_t low = 0, high = b->paragraph_count - 1;
  while (low < high) {
    int32_t middle = (low + high + 1) / 2;
    if (b->paragraphs[middle].start <= at) low = middle;
    else high = middle - 1;
  }
  return &b->paragraphs[low];
}

// Typesetting.

static CTParagraphStyleRef paragraph_style(bool rtl, double tab) {
  CTWritingDirection direction = rtl ? kCTWritingDirectionRightToLeft : kCTWritingDirectionLeftToRight;
  CFArrayRef stops = (CFArrayRef) @[];
  CGFloat apart = tab;
  CTParagraphStyleSetting set[] = {
      {kCTParagraphStyleSpecifierBaseWritingDirection, sizeof direction, &direction},
      {kCTParagraphStyleSpecifierTabStops, sizeof stops, &stops},
      {kCTParagraphStyleSpecifierDefaultTabInterval, sizeof apart, &apart}};
  return CTParagraphStyleCreate(set, 3);
}

static NSArray *looks_of(const vtext_run *runs, int32_t count, double tab) {
  NSMutableArray *looks = [NSMutableArray arrayWithCapacity:(NSUInteger)count * 2];
  CTParagraphStyleRef styles[] = {paragraph_style(false, tab), paragraph_style(true, tab)};
  for (int32_t i = 0; i < count * 2; i++) {
    const vtext_run *r = &runs[i / 2];
    NSMutableDictionary *d = [NSMutableDictionary dictionaryWithCapacity:3];
    d[(id)kCTFontAttributeName] = (id)vtext_font_at(r->font);
    d[(id)kCTParagraphStyleAttributeName] = (id)styles[i % 2];
    if (r->spacing != 0) d[(id)kCTTrackingAttributeName] = @(r->spacing);
    [looks addObject:d];
  }
  CFRelease(styles[0]);
  CFRelease(styles[1]);
  return looks;
}

// The run `at` is in: the last that starts there or before.
static int32_t run_of(const breaker *b, int32_t at) {
  int32_t low = 0, high = b->run_count - 1;
  while (low < high) {
    int32_t middle = (low + high + 1) / 2;
    if (b->run_starts[middle] <= at) low = middle;
    else high = middle - 1;
  }
  return low;
}

static NSDictionary *look_at(const breaker *b, int32_t at) {
  return b->looks[(NSUInteger)(run_of(b, at) * 2 + paragraph_of(b, at)->rtl)];
}

static NSMutableAttributedString *text_of(const breaker *b, int32_t from, int32_t to) {
  NSString *s = [NSString stringWithCharacters:b->u + from length:(NSUInteger)(to - from)];
  NSMutableAttributedString *a = [[[NSMutableAttributedString alloc] initWithString:s] autorelease];
  if (from >= to) return a;
  const paragraph *p = paragraph_of(b, from);
  int32_t run = run_of(b, from);
  for (int32_t at = from, end; at < to; at = end) {
    while (p->end <= at) p++;
    while (run + 1 < b->run_count && b->run_starts[run + 1] <= at) run++;
    end = MIN(to, p->end);
    if (run + 1 < b->run_count) end = MIN(end, b->run_starts[run + 1]);
    [a setAttributes:b->looks[(NSUInteger)(run * 2 + p->rtl)]
               range:NSMakeRange((NSUInteger)(at - from), (NSUInteger)(end - at))];
  }
  return a;
}

// Where to typeset from for a line that starts at `start`: far enough back for its letters to join as in
// the whole text, and for the letter that decides the direction of the digits and signs after it.
static int32_t context_of(const breaker *b, int32_t start) {
  const paragraph *p = paragraph_of(b, start);
  if (p->marked) return p->start;
  int32_t i = start, least = MAX(p->start, start - WINDOW);
  while (i > least && !is_letter(b->u[i - 1])) i--;
  least = MAX(p->start, i - WORD);
  while (i > least && b->u[i - 1] < 0x2E80 && !vtext_is_space(b->u[i - 1])) i--;
  return i > p->start ? grapheme_before(b, i, p->start) : i;
}

static void close_window(breaker *b) {
  if (b->setter) CFRelease(b->setter);
  [b->window release];
  free(b->breaks);
  b->setter = NULL;
  b->window = nil;
  b->breaks = NULL;
}

// Typesets more of the text for the line that starts at `start`.
static void widen(breaker *b, int32_t start) {
  int32_t size = b->setter && b->asked == start ? (b->to - start) * 2 : WINDOW;
  close_window(b);
  const paragraph *p = paragraph_of(b, start);
  b->asked = start;
  b->from = context_of(b, start);
  b->to = b->length - start > size ? start + size : b->length;
  // It begins at the paragraph's start then: once whole costs less than a longer window for each few lines.
  if (p->marked && b->to < p->end) b->to = p->end;
  b->window = [text_of(b, b->from, b->to) retain];
  b->setter = CTTypesetterCreateWithAttributedString((CFAttributedStringRef)b->window);
}

// What is typeset tells where a line that ends at `end` does so; `after` ends the text up to the newline.
static bool sees(const breaker *b, int32_t start, int32_t end, int32_t after) {
  return b->setter && start >= b->asked && (b->to >= after || end + MARGIN <= b->to);
}

// The text from `start` to `end`, in its place in the paragraph.
static piece typeset(breaker *b, int32_t start, int32_t end, int32_t after) {
  while (!sees(b, start, end, after)) widen(b, start);
  CTLineRef line = CTTypesetterCreateLine(b->setter, CFRangeMake(start - b->from, end - start));
  return (piece){line, b->from, INT32_MAX, 0};
}

// The text from `start` to `end` with `mark` after it, which looks like the character at `like`.
static piece typeset_with(const breaker *b, int32_t start, int32_t end, NSString *mark, int32_t like) {
  int32_t from = context_of(b, start);
  NSMutableAttributedString *a = text_of(b, from, end);
  NSDictionary *look = look_at(b, like);
  [a appendAttributedString:[[[NSAttributedString alloc] initWithString:mark attributes:look] autorelease]];
  CTTypesetterRef setter = CTTypesetterCreateWithAttributedString((CFAttributedStringRef)a);
  int32_t skip = start - from;
  CTLineRef line = CTTypesetterCreateLine(setter, CFRangeMake(skip, (CFIndex)a.length - skip));
  CFRelease(setter);
  return (piece){line, from, end, like};
}

// A width as CoreText sums it, without the white space at the end.
static double own_width(piece p) {
  double w = CTLineGetTypographicBounds(p.line, NULL, NULL, NULL) - CTLineGetTrailingWhitespaceWidth(p.line);
  CFRelease(p.line);
  return w;
}

// White space a line may end after, which the next can't start with. No-break spaces aren't.
static bool parts_words(uint16_t c) { return vtext_is_space(c) && c != 0xA0 && c != 0x2007 && c != 0x202F; }

// A line's end with the white space after it: it hangs over the edge, so it always has room. CoreText
// leaves some of it to the next line, in some fonts.
static int32_t hung(const breaker *b, int32_t end, int32_t stop, int32_t after) {
  while (end < stop && parts_words(b->u[end]) && b->graphemes[end + 1]) end++;
  return end < stop ? end : after;
}

// Where CoreText ends a line at most `width` wide: at a break of the text's, else (`letters`: always)
// after the last grapheme that fits, but after one at least. `after` when all fits up to the newline at
// `stop`.
static int32_t suggest(breaker *b, int32_t start, int32_t stop, int32_t after, double width, bool letters) {
  int32_t end;
  for (;; widen(b, start)) {
    if (!sees(b, start, start, after)) continue;
    CFIndex at = start - b->from;
    CFIndex n = letters ? CTTypesetterSuggestClusterBreak(b->setter, at, width)
                        : CTTypesetterSuggestLineBreak(b->setter, at, width);
    end = start + (int32_t)MAX(1, n);
    if (sees(b, start, end, after)) break;
  }
  if (end < stop && !b->graphemes[end]) {
    int32_t back = grapheme_before(b, end, start);
    end = back > start ? back : grapheme_end(b, start);
  }
  return hung(b, end, stop, after);
}

// Breaking.

static vtext_line line_of(const breaker *b, int32_t start, int32_t end, int32_t next, int32_t cut) {
  int32_t flags = paragraph_of(b, start)->rtl ? VTEXT_RTL : 0;
  return (vtext_line){.start = start, .end = end, .next = next, .cut = cut, .flags = flags};
}

// Unicode's rules let a line that starts at `start` end at `end`.
static bool may_break(breaker *b, int32_t start, int32_t end, int32_t after) {
  while (!sees(b, start, end, after)) widen(b, start);
  if (!b->breaks) {
    CFStringRef s = (CFStringRef)b->window.string;
    b->breaks = calloc((size_t)(b->to - b->from) + 1, sizeof *b->breaks);
    // Kept, as making one takes longer than laying out a short text.
    static _Thread_local CFStringTokenizerRef parts;
    CFRange all = CFRangeMake(0, CFStringGetLength(s));
    if (!parts) parts = CFStringTokenizerCreate(NULL, s, all, kCFStringTokenizerUnitLineBreak, NULL);
    else CFStringTokenizerSetString(parts, s, all);
    while (CFStringTokenizerAdvanceToNextToken(parts) != kCFStringTokenizerTokenNone) {
      CFRange r = CFStringTokenizerGetCurrentTokenRange(parts);
      b->breaks[r.location + r.length] = true;
    }
    CFStringTokenizerSetString(parts, CFSTR(""), CFRangeMake(0, 0));
  }
  return b->breaks[end - b->from];
}

// A line from `start` may end at `at`, with the white space it ends in. Only this says so, for lines and
// for `min_width`: CoreText's own breaks differ a little beside spaces.
static bool ends_at(breaker *b, int32_t start, int32_t at, int32_t after) {
  if (parts_words(b->u[at])) return false;
  return b->graphemes[at] && (parts_words(b->u[at - 1]) || may_break(b, start, at, after));
}

// Alphabets have words to hyphenate; ideographs don't, and go on without a space for pages.
static bool in_word(uint16_t c) { return c < 0x2E80 && is_letter(c); }

// The word the letter at `at` is in.
static void word_at(const breaker *b, int32_t at, int32_t start, int32_t stop, int32_t *first, int32_t *past) {
  *first = *past = at;
  while (*first > start && at - *first < WORD && in_word(b->u[*first - 1])) --*first;
  while (*past < stop && *past - at < WORD && in_word(b->u[*past])) ++*past;
}

// The last place before `at` where the word `first` to `past` may be hyphenated, or -1.
static int32_t hyphen_before(const breaker *b, int32_t at, int32_t first, int32_t past) {
  if (at <= first || at >= past) return -1;
  CFStringRef s = CFStringCreateWithCharacters(NULL, b->u + first, past - first);
  UTF32Char mark = 0;
  CFIndex found = CFStringGetHyphenationLocationBeforeIndex(s, at - first, CFRangeMake(0, past - first), 0,
                                                            b->locale, &mark);
  CFRelease(s);
  return found == kCFNotFound || found <= 0 ? -1 : first + (int32_t)found;
}

// Puts the line from `start` that ends in a hyphen inside the word that a line up to `end` breaks before,
// or in. Gives its end, or -1, with nothing put, when the word has no place for it.
static int32_t put_hyphenated(breaker *b, int32_t start, int32_t end, int32_t stop, int32_t after) {
  if (end >= stop) return -1;
  // Else the line ends there only because the word is wider than it.
  bool whole = ends_at(b, start, end, after);
  int32_t begin = paragraph_of(b, start)->start, before = b->layout->info.glyphs;
  int32_t most = suggest(b, start, stop, after, b->width + SLACK, true) + 1;
  int32_t at = end;
  if (whole && !in_word(b->u[at])) return -1;
  for (;;) {
    // A part too wide for the line may end in signs, or hold several words.
    while (at > start && !in_word(b->u[at])) at--;
    int32_t first, past;
    word_at(b, at, begin, stop, &first, &past);
    for (int32_t k = hyphen_before(b, MIN(most, past - 1), first, past); k > (whole ? end : start);
         k = hyphen_before(b, k, first, past)) {
      double width = put(b->layout, typeset_with(b, start, k, @"-", k - 1), b->u, start, k);
      if (width <= b->width) return k;
      drop(b->layout, before);
    }
    if (whole || first <= start) return -1;
    at = first - 1;
  }
}

// Puts the line from `start` to `end`, with a hyphen after a soft one; gives its width.
static double put_plain(breaker *b, int32_t start, int32_t end, int32_t stop, int32_t after) {
  bool soft = end < stop && b->u[end - 1] == 0xAD;
  piece p = soft ? typeset_with(b, start, end - 1, @"-", end - 1) : typeset(b, start, end, after);
  return put(b->layout, p, b->u, start, end);
}

// The next place after `end` where the line may end; `end` when there is none near.
static int32_t next_end(breaker *b, int32_t start, int32_t end, int32_t stop, int32_t after) {
  for (int32_t at = end + 1; at - end <= WORD * 4; at++) {
    if (at >= stop) return after;
    if (ends_at(b, start, at, after)) return at;
  }
  return end;
}

// Makes the line from `start`, put up to `end`, which fits, longer for as long as it does: by whole parts,
// or by graphemes when it ends inside a word. Gives its end.
static int32_t grow(breaker *b, int32_t before, int32_t start, int32_t end, int32_t stop, int32_t after) {
  for (bool letters = false; end < stop;) {
    int32_t next = letters ? hung(b, grapheme_end(b, end), stop, after) : next_end(b, start, end, stop, after);
    if (next != end) {
      drop(b->layout, before);
      if (put_plain(b, start, next, stop, after) <= b->width) {
        end = next;
        continue;
      }
      drop(b->layout, before);
      put_plain(b, start, end, stop, after);
    }
    if (letters || ends_at(b, start, end, after)) break;
    letters = true;
  }
  return end;
}

// Puts the longest line from `start` that fits, up to its newline at `stop`; gives its end (`after`, when
// it goes that far). CoreText proposes an end, by breaks and sums of its own: from there on, ours decide.
static int32_t put_longest(breaker *b, int32_t start, int32_t stop, int32_t after) {
  int32_t before = b->layout->info.glyphs;
  double width = b->width + SLACK;
  int32_t end = suggest(b, start, stop, after, width, false);
  if (end < stop && !ends_at(b, start, end, after)) {
    int32_t at = end - 1;
    while (at > start && !ends_at(b, start, at, after)) at--;
    if (at > start) end = at;
  }
  if (put_plain(b, start, end, stop, after) <= b->width) return grow(b, before, start, end, stop, after);
  for (int32_t at = MIN(end, stop) - 1; at > start; at--) {
    if (!ends_at(b, start, at, after)) continue;
    drop(b->layout, before);
    if (put_plain(b, start, at, stop, after) <= b->width) return at;
  }
  // A word wider than the line: as many graphemes as fit, one at least.
  int32_t one = grapheme_end(b, start);
  for (end = suggest(b, start, stop, after, width, true);; end = grapheme_before(b, MIN(end, stop), start)) {
    if (end <= one) end = hung(b, one, stop, after);
    drop(b->layout, before);
    if (put_plain(b, start, end, stop, after) <= b->width) return grow(b, before, start, end, stop, after);
    if (end <= hung(b, one, stop, after)) return end;
  }
}

// The same, with the word after it hyphenated if that makes the line longer.
static int32_t put_wrapped(breaker *b, int32_t start, int32_t stop, int32_t after) {
  int32_t before = b->layout->info.glyphs, end = put_longest(b, start, stop, after);
  if (!b->locale || end >= stop || b->u[end - 1] == 0xAD) return end;
  drop(b->layout, before);
  int32_t hyphen = put_hyphenated(b, start, end, stop, after);
  if (hyphen >= 0) return hyphen;
  put_plain(b, start, end, stop, after);
  return end;
}

// Adds the line from `start` that ends in "…", for all from there to `end` that doesn't fit before it;
// `most`: the "…" is there or before.
static void add_cut_line(breaker *b, int32_t start, int32_t most, int32_t stop, int32_t after, int32_t end,
                         int32_t next) {
  int32_t before = b->layout->info.glyphs, cut = most;
  if (b->width < UNLIMITED) {
    // More than fits, as a letter may come closer to the "…" than to nothing; then less until it does.
    int32_t like = MIN(most, b->length - 1);
    double mark = own_width(typeset_with(b, like, like, @"…", like));
    cut = MIN(most, suggest(b, start, stop, after, fmax(0, b->width + SLACK - mark / 2), true));
  }
  for (;;) {
    while (cut > start && vtext_is_space(b->u[cut - 1])) cut--;
    double width = put(b->layout, typeset_with(b, start, cut, @"…", cut), b->u, start, end);
    if (cut == start || width <= b->width) break;
    drop(b->layout, before);
    cut = grapheme_before(b, cut, start);
  }
  add_line(b->layout, before, line_of(b, start, end, next, cut));
}

static void break_lines(breaker *b, vtext_options o) {
  vtext_layout *l = b->layout;
  int32_t length = b->length, seen = length;
  // A "…" stands for text that would be seen.
  while (seen > 0 && vtext_is_space(b->u[seen - 1])) seen--;
  for (int32_t start = 0, stop; start < length;) {
    // [start, stop) is up to the next newline, which ends at `after`.
    int32_t after = newline_after(b->u, length, start, &stop);
    while (start < after) {
      @autoreleasepool {
        bool last = o.max_lines > 0 && l->info.lines + 1 >= o.max_lines;
        int32_t before = l->info.glyphs, next = after;
        bool wide = false;
        if (stop == start) {
          put(l, typeset(b, start, after, after), b->u, start, stop);
        } else if (o.wrap) {
          next = put_wrapped(b, start, stop, after);
        } else {
          double width = put(l, typeset(b, start, after, after), b->u, start, stop);
          wide = o.max_lines > 0 && width > b->width;
        }
        bool more = last && next < seen;
        if (wide || more) {
          drop(l, before);
          int32_t most = more ? stop : grapheme_before(b, stop, start);
          add_cut_line(b, start, most, stop, after, last ? length : stop, last ? length : after);
          next = after;
        } else {
          add_line(l, before, line_of(b, start, MIN(next, stop), next, -1));
        }
        if (last) return;
        start = next;
      }
    }
  }
  if (o.last_line && vtext_ends_line(b->u[length - 1])) {
    int32_t flags = o.direction == VTEXT_RIGHT_TO_LEFT ? VTEXT_RTL : 0;
    add_line(l, l->info.glyphs,
             (vtext_line){.start = length, .end = length, .next = length, .cut = -1, .flags = flags});
  }
}

// The end of the part from `from` that no line breaks.
static int32_t part_end(breaker *b, int32_t from, int32_t stop, int32_t after) {
  for (int32_t at = from + 1; at < stop; at++) {
    if (ends_at(b, from, at, after)) return at;
  }
  return after;
}

// The widest of the parts of [`start`, `end`), a part no line breaks but with a hyphen.
static double part_width(breaker *b, int32_t start, int32_t end, int32_t stop, int32_t after) {
  double widest = 0;
  bool soft = end < stop && b->u[end - 1] == 0xAD;
  int32_t from = start;
  for (int32_t at = start; b->locale && at < end; at++) {
    if (!in_word(b->u[at])) continue;
    int32_t first, past;
    word_at(b, at, start, end, &first, &past);
    // The rules give the places from the last to the first.
    bool places[WORD * 2] = {false};
    for (int32_t k = hyphen_before(b, past - 1, first, past); k > first; k = hyphen_before(b, k, first, past)) {
      if (k - first < WORD * 2) places[k - first] = true;
    }
    for (int32_t k = first + 1; k < past && k - first < WORD * 2; k++) {
      if (!places[k - first]) continue;
      widest = fmax(widest, put(b->layout, typeset_with(b, from, k, @"-", k - 1), b->u, from, k));
      from = k;
    }
    at = past;
  }
  piece p = soft ? typeset_with(b, from, end - 1, @"-", end - 1) : typeset(b, from, end, after);
  widest = fmax(widest, put(b->layout, p, b->u, from, end));
  drop(b->layout, 0);
  return widest;
}

static double min_width(breaker *b, vtext_options o) {
  double widest = 0;
  for (int32_t start = 0, stop, after; start < b->length; start = after) {
    after = newline_after(b->u, b->length, start, &stop);
    for (int32_t from = start, end; from < stop; from = end) {
      @autoreleasepool {
        end = o.wrap ? part_end(b, from, stop, after) : after;
        widest = fmax(widest, part_width(b, from, end, stop, after));
      }
    }
  }
  return widest;
}

// Calls `work` with a breaker of the text, which has at least one character.
static double with_breaker(vtext_layout *l, uint16_t *u, int32_t length, const vtext_run *runs, int32_t count,
                           const char *language, vtext_options o, double (*work)(breaker *, vtext_options)) {
  if (o.hyphens == VTEXT_HYPHENS_NONE) {
    // A word joiner instead: as long, shows as little, and nothing breaks at it.
    for (int32_t i = 0; i < length; i++) u[i] = u[i] == 0xAD ? 0x2060 : u[i];
  }
  breaker b = {.layout = l,
               .u = u,
               .length = length,
               .graphemes = vtext_graphemes(u, length),
               .run_starts = malloc((size_t)count * sizeof(int32_t)),
               .run_count = count,
               .looks = looks_of(runs, count, o.tab),
               .width = o.width > 0 ? o.width : UNLIMITED};
  for (int32_t i = 0, at = 0; i < count; at += runs[i++].length) b.run_starts[i] = at;
  find_paragraphs(&b, o.direction);
  if (o.hyphens == VTEXT_HYPHENS_AUTO && language[0]) {
    CFStringRef name = (CFStringRef)([NSString stringWithUTF8String:language] ?: @"");
    CFLocaleRef locale = CFLocaleCreate(NULL, name);
    if (locale && CFStringIsHyphenationAvailableForLocale(locale)) b.locale = locale;
    else if (locale) CFRelease(locale);
  }
  double result = work(&b, o);
  if (b.locale) CFRelease(b.locale);
  close_window(&b);
  free(b.paragraphs);
  free(b.graphemes);
  free(b.run_starts);
  return result;
}

static double lines(breaker *b, vtext_options o) {
  break_lines(b, o);
  return 0;
}

vtext_layout *vtext_layout_new(const char *text, int64_t bytes, const vtext_run *runs, int32_t count,
                               const char *language, vtext_options o) {
  @autoreleasepool {
    vtext_layout *l = calloc(1, sizeof *l);
    int32_t length;
    uint16_t *u = vtext_utf16(text, bytes, &length);
    if (length) {
      with_breaker(l, u, length, runs, count, language, o, lines);
    } else {
      add_line(l, 0, (vtext_line){.cut = -1, .flags = o.direction == VTEXT_RIGHT_TO_LEFT ? VTEXT_RTL : 0});
    }
    free(u);
    return l;
  }
}

double vtext_min_width(const char *text, int64_t bytes, const vtext_run *runs, int32_t count,
                       const char *language, vtext_options o) {
  @autoreleasepool {
    vtext_layout *l = calloc(1, sizeof *l);
    int32_t length;
    uint16_t *u = vtext_utf16(text, bytes, &length);
    double w = length ? with_breaker(l, u, length, runs, count, language, o, min_width) : 0;
    free(u);
    vtext_layout_free(l);
    return w;
  }
}

vtext_info vtext_layout_info(vtext_layout *l) { return l->info; }

void vtext_layout_copy(vtext_layout *l, vtext_glyph *glyphs, vtext_place *places, vtext_line *lines) {
  if (l->info.glyphs) {
    memcpy(glyphs, l->glyphs, (size_t)l->info.glyphs * sizeof *glyphs);
    memcpy(places, l->places, (size_t)l->info.glyphs * sizeof *places);
  }
  memcpy(lines, l->lines, (size_t)l->info.lines * sizeof *lines);
}

void vtext_layout_free(vtext_layout *l) {
  free(l->glyphs);
  free(l->places);
  free(l->lines);
  free(l);
}
