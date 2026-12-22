// text.h on CoreText: layouts. Compiled without ARC: every Create and Copy has its CFRelease.
#import <Cocoa/Cocoa.h>

#include "fonts.h"

struct vtext_layout {
  vtext_info info;
  vtext_glyph *glyphs;
  vtext_place *places;
  vtext_line *lines;
  int32_t glyph_room, line_room;
};

// CoreText's sums of widths differ in the last digits: a text measured at a width must fit it again.
static const double NEAR = 1.0 / 1024;

static bool ends_line(unichar c) {
  return (c >= 0x0A && c <= 0x0D) || c == 0x85 || c == 0x2028 || c == 0x2029;
}

// Those that end a paragraph too, and with it its direction.
static bool ends_paragraph(unichar c) { return ends_line(c) && c != 0x0B && c != 0x0C && c != 0x2028; }

// Where the line that starts at `start` stops: `*stop` at its newline, the result after it.
static int32_t newline_after(const unichar *u, int32_t length, int32_t start, int32_t *stop) {
  int32_t i = start;
  while (i < length && !ends_line(u[i])) i++;
  *stop = i;
  if (i + 1 < length && u[i] == '\r' && u[i + 1] == '\n') return i + 2;
  return i < length ? i + 1 : i;
}

// A string typeset: it begins at `from` in the text, and from `added` on isn't in it: those glyphs are
// `cluster`'s.
typedef struct piece {
  int32_t from;
  int32_t added;
  int32_t cluster;
} piece;

static const piece WHOLE = {0, INT32_MAX, 0};

static void add_glyphs(vtext_layout *l, CTRunRef run, piece from) {
  int32_t count = (int32_t)CTRunGetGlyphCount(run), at = l->info.glyphs;
  if (at + count > l->glyph_room) {
    l->glyph_room = (at + count) * 2;
    l->glyphs = realloc(l->glyphs, (size_t)l->glyph_room * sizeof *l->glyphs);
    l->places = realloc(l->places, (size_t)l->glyph_room * sizeof *l->places);
  }
  int32_t font = vtext_number_of(CFDictionaryGetValue(CTRunGetAttributes(run), kCTFontAttributeName));
  int32_t flags = CTRunGetStatus(run) & kCTRunStatusRightToLeft ? VTEXT_RTL : 0;
  CGGlyph *g = malloc((size_t)count * sizeof *g);
  CGPoint *p = malloc((size_t)count * sizeof *p);
  CGSize *a = malloc((size_t)count * sizeof *a);
  CFIndex *c = malloc((size_t)count * sizeof *c);
  CFRange all = CFRangeMake(0, 0);
  CTRunGetGlyphs(run, all, g);
  CTRunGetPositions(run, all, p);
  CTRunGetAdvances(run, all, a);
  CTRunGetStringIndices(run, all, c);
  for (int32_t i = 0; i < count; i++) {
    int32_t cluster = from.from + (int32_t)c[i], added = 0;
    if (cluster >= from.added) {
      cluster = from.cluster;
      added = VTEXT_ADDED;
    }
    l->glyphs[at + i] = (vtext_glyph){font, g[i], cluster, (float)p[i].x, (float)-p[i].y};
    l->places[at + i] = (vtext_place){(float)a[i].width, flags | added};
  }
  l->info.glyphs += count;
  free(g);
  free(p);
  free(a);
  free(c);
}

static void add_line(vtext_layout *l, CTLineRef line, piece from, vtext_line r) {
  int32_t before = l->info.glyphs;
  if (line) {
    CFArrayRef runs = CTLineGetGlyphRuns(line);
    for (CFIndex i = 0; i < CFArrayGetCount(runs); i++) {
      add_glyphs(l, CFArrayGetValueAtIndex(runs, i), from);
    }
  }
  r.glyphs = l->info.glyphs - before;
  if (l->info.lines == l->line_room) {
    l->line_room = l->line_room ? l->line_room * 2 : 4;
    l->lines = realloc(l->lines, (size_t)l->line_room * sizeof *l->lines);
  }
  l->lines[l->info.lines++] = r;
}

// The text with its runs' fonts and spacing.
static NSMutableAttributedString *attributed(NSString *s, const vtext_run *runs, int32_t count) {
  NSMutableAttributedString *a = [[[NSMutableAttributedString alloc] initWithString:s] autorelease];
  NSUInteger at = 0;
  for (int32_t i = 0; i < count && at < s.length; i++) {
    NSRange r = NSMakeRange(at, MIN((NSUInteger)runs[i].length, s.length - at));
    NSMutableDictionary *d = [NSMutableDictionary dictionaryWithCapacity:2];
    d[(id)kCTFontAttributeName] = (id)vtext_font_at(runs[i].font);
    if (runs[i].spacing != 0) d[(id)kCTTrackingAttributeName] = @(runs[i].spacing);
    [a setAttributes:d range:r];
    at += r.length;
  }
  return a;
}

// The paragraph's direction: its first strong letter's.
static bool reads_right_to_left(NSAttributedString *a, const unichar *u, int32_t start, int32_t end) {
  bool simple = true;
  for (int32_t i = start; i < end && simple; i++) simple = u[i] < 0x590;
  if (simple) return false;
  size_t n = (size_t)(end - start);
  uint8_t *levels = malloc(n), *directions = malloc(n);
  CFAttributedStringGetBidiLevelsAndResolvedDirections(
      (CFAttributedStringRef)a, CFRangeMake(start, end - start), NSWritingDirectionNatural, levels, directions);
  bool rtl = directions[0] == NSWritingDirectionRightToLeft;
  free(levels);
  free(directions);
  return rtl;
}

static void set_paragraph(NSMutableAttributedString *a, int32_t start, int32_t end, bool rtl, double tab) {
  CTWritingDirection direction = rtl ? kCTWritingDirectionRightToLeft : kCTWritingDirectionLeftToRight;
  CFArrayRef stops = (CFArrayRef) @[];
  CGFloat apart = tab;
  CTParagraphStyleSetting set[] = {
      {kCTParagraphStyleSpecifierBaseWritingDirection, sizeof direction, &direction},
      {kCTParagraphStyleSpecifierTabStops, sizeof stops, &stops},
      {kCTParagraphStyleSpecifierDefaultTabInterval, sizeof apart, &apart}};
  CTParagraphStyleRef style = CTParagraphStyleCreate(set, 3);
  [a addAttribute:(id)kCTParagraphStyleAttributeName
            value:(id)style
            range:NSMakeRange((NSUInteger)start, (NSUInteger)(end - start))];
  CFRelease(style);
}

// The text while it is broken into lines.
typedef struct breaker {
  vtext_layout *layout;
  NSMutableAttributedString *text;
  CTTypesetterRef setter;
  const unichar *u;
  const uint8_t *rtl;
  int32_t length;
  int32_t paragraph;  // where the one that is broken now starts
  double width;       // 1e7: no limit
  CFLocaleRef locale;  // whose rules hyphenate, or NULL
} breaker;

static bool is_space(unichar c) {
  return [[NSCharacterSet whitespaceAndNewlineCharacterSet] characterIsMember:c] && c != 0xA0 && c != 0x202F &&
         c != 0x2007;
}

// A line's width without the white space at its end.
static double width_of(CTLineRef line) {
  return CTLineGetTypographicBounds(line, NULL, NULL, NULL) - CTLineGetTrailingWhitespaceWidth(line);
}

static double added_width(const breaker *b, NSString *mark, int32_t like) {
  NSDictionary *d = [b->text attributesAtIndex:(NSUInteger)like effectiveRange:NULL];
  NSAttributedString *a = [[[NSAttributedString alloc] initWithString:mark attributes:d] autorelease];
  CTLineRef line = CTLineCreateWithAttributedString((CFAttributedStringRef)a);
  double w = CTLineGetTypographicBounds(line, NULL, NULL, NULL);
  CFRelease(line);
  return w;
}

// The text from `start` to `end` with `mark` after it, which looks like the character at `like`. The
// paragraph before it is typeset too: it decides the direction of what has none of its own.
static CTLineRef line_with(const breaker *b, int32_t start, int32_t end, NSString *mark, int32_t like,
                           piece *from) {
  NSDictionary *d = [b->text attributesAtIndex:(NSUInteger)like effectiveRange:NULL];
  NSRange r = NSMakeRange((NSUInteger)b->paragraph, (NSUInteger)(end - b->paragraph));
  NSMutableAttributedString *a = [[[b->text attributedSubstringFromRange:r] mutableCopy] autorelease];
  [a appendAttributedString:[[[NSAttributedString alloc] initWithString:mark attributes:d] autorelease]];
  CTTypesetterRef setter = CTTypesetterCreateWithAttributedString((CFAttributedStringRef)a);
  int32_t skip = start - b->paragraph;
  CTLineRef line = CTTypesetterCreateLine(setter, CFRangeMake(skip, (CFIndex)a.length - skip));
  CFRelease(setter);
  *from = (piece){b->paragraph, end, like};
  return line;
}

// The grapheme before `end` left out.
static int32_t one_less(const breaker *b, int32_t end) {
  return (int32_t)[b->text.string rangeOfComposedCharacterSequenceAtIndex:(NSUInteger)(end - 1)].location;
}

// A line from `start` that ends in "…" for the rest up to `end`; `stop`: its newline or the text's end.
static void add_cut_line(const breaker *b, int32_t start, int32_t stop, int32_t end, int32_t next) {
  int32_t cut = stop;
  if (b->width < 1e7) {
    double left = b->width - added_width(b, @"…", MIN(stop, b->length - 1));
    if (left < 0) left = 0;
    CFIndex fits = CTTypesetterSuggestClusterBreak(b->setter, start, left);
    cut = start + (int32_t)MIN(fits, stop - start);
  }
  CTLineRef line;
  piece from;
  for (;;) {
    while (cut > start && is_space(b->u[cut - 1])) cut--;
    line = line_with(b, start, cut, @"…", cut, &from);
    if (cut == start || width_of(line) <= b->width) break;
    CFRelease(line);
    cut = one_less(b, cut);
  }
  add_line(b->layout, line, from, (vtext_line){.start = start,
                                               .end = end,
                                               .next = next,
                                               .cut = cut,
                                               .flags = b->rtl[start] ? VTEXT_RTL : 0});
  CFRelease(line);
}

static bool is_letter(unichar c) { return [[NSCharacterSet letterCharacterSet] characterIsMember:c]; }

// Where the word the line `start` to `end` breaks before (or in) can be hyphenated, so that it still
// fits: the line's new end, or `end`.
static int32_t hyphenated(const breaker *b, int32_t start, int32_t end, int32_t stop) {
  if (end >= stop || !is_letter(b->u[end])) return end;
  int32_t first = end, past = end;
  while (first > b->paragraph && is_letter(b->u[first - 1])) first--;
  while (past < stop && is_letter(b->u[past])) past++;
  double left = b->width - added_width(b, @"-", end);
  if (left <= 0) return end;
  int32_t at = start + (int32_t)CTTypesetterSuggestClusterBreak(b->setter, start, left) + 1;
  if (at >= past) at = past - 1;
  while (at > start && at > first) {
    UTF32Char mark = 0;
    CFIndex found = CFStringGetHyphenationLocationBeforeIndex(
        (CFStringRef)b->text.string, at, CFRangeMake(first, past - first), 0, b->locale, &mark);
    if (found == kCFNotFound || found <= start || found <= first) break;
    at = (int32_t)found;
    piece from;
    CTLineRef line = line_with(b, start, at, @"-", at - 1, &from);
    bool fits = width_of(line) <= b->width;
    CFRelease(line);
    // A word wider than the line is broken at `end` anyway; a hyphen is better than none.
    if (fits) return at;
  }
  return end;
}

// Adds the line from `start`, wrapped or up to its newline at `stop`, which ends at `after`; gives where
// the next one starts.
static int32_t add_wrapped_line(const breaker *b, int32_t start, int32_t stop, int32_t after) {
  int32_t end = start + (int32_t)MAX(1, CTTypesetterSuggestLineBreak(b->setter, start, b->width));
  CTLineRef line = NULL;
  piece from = WHOLE;
  if (end < stop && b->u[end - 1] == 0xAD) {
    line = line_with(b, start, end - 1, @"-", end - 1, &from);
    if (width_of(line) > b->width) {
      CFRelease(line);
      line = NULL;
      double left = fmax(1, b->width - added_width(b, @"-", end - 1));
      end = start + (int32_t)MAX(1, CTTypesetterSuggestLineBreak(b->setter, start, left));
      if (b->u[end - 1] == 0xAD) line = line_with(b, start, end - 1, @"-", end - 1, &from);
    }
  }
  if (!line && b->locale) {
    int32_t at = hyphenated(b, start, end, stop);
    if (at != end) line = line_with(b, start, at, @"-", at - 1, &from);
    end = at;
  }
  if (end >= stop) end = after;
  if (!line) line = CTTypesetterCreateLine(b->setter, CFRangeMake(start, end - start));
  add_line(b->layout, line, from, (vtext_line){.start = start,
                                               .end = MIN(end, stop),
                                               .next = end,
                                               .cut = -1,
                                               .flags = b->rtl[start] ? VTEXT_RTL : 0});
  CFRelease(line);
  return end;
}

static void break_lines(breaker *b, vtext_options o) {
  bool fresh = true;
  for (int32_t start = 0, stop, after; start < b->length; start = after) {
    // [start, stop) is up to the next newline, which ends at `after`.
    after = newline_after(b->u, b->length, start, &stop);
    if (fresh) b->paragraph = start;
    fresh = after > stop && ends_paragraph(b->u[stop]);
    while (start < after) {
      bool last = o.max_lines > 0 && b->layout->info.lines + 1 >= o.max_lines;
      bool cut = false;
      if (last || (!o.wrap && o.max_lines > 0)) {
        // What a line without a "…" leaves over.
        CFIndex n = CTTypesetterSuggestLineBreak(b->setter, start, o.wrap ? b->width : 1e7);
        int32_t rest = MIN(start + (int32_t)MAX(1, n), stop);
        while (rest < b->length && is_space(b->u[rest])) rest++;
        cut = last && rest < b->length;
        if (!o.wrap && !cut) {
          CTLineRef line = CTTypesetterCreateLine(b->setter, CFRangeMake(start, stop - start));
          cut = width_of(line) > b->width;
          CFRelease(line);
        }
      }
      if (cut) {
        add_cut_line(b, start, stop, last ? b->length : stop, last ? b->length : after);
        start = after;
      } else if (!o.wrap) {
        double width = b->width;
        b->width = 1e7;
        start = add_wrapped_line(b, start, stop, after);
        b->width = width;
      } else {
        start = add_wrapped_line(b, start, stop, after);
      }
      if (last) return;
    }
  }
  if (o.last_line && ends_line(b->u[b->length - 1])) {
    int32_t end = b->length;
    bool rtl = o.direction == VTEXT_RIGHT_TO_LEFT;
    add_line(b->layout, NULL, WHOLE,
             (vtext_line){.start = end, .end = end, .next = end, .cut = -1, .flags = rtl ? VTEXT_RTL : 0});
  }
}

vtext_layout *vtext_layout_new(const char *text, int64_t bytes, const vtext_run *runs, int32_t count,
                               const char *language, vtext_options o) {
  @autoreleasepool {
    vtext_layout *l = calloc(1, sizeof *l);
    NSString *s = [[[NSString alloc] initWithBytes:text
                                            length:(NSUInteger)bytes
                                          encoding:NSUTF8StringEncoding] autorelease];
    int32_t length = (int32_t)s.length;
    bool all_rtl = o.direction == VTEXT_RIGHT_TO_LEFT;
    if (!length) {
      add_line(l, NULL, WHOLE, (vtext_line){.cut = -1, .flags = all_rtl ? VTEXT_RTL : 0});
      return l;
    }
    unichar *u = malloc((size_t)length * sizeof *u);
    [s getCharacters:u range:NSMakeRange(0, s.length)];
    if (o.hyphens == VTEXT_HYPHENS_NONE) {
      // A word joiner instead: as long, shows as little, and nothing breaks at it.
      for (int32_t i = 0; i < length; i++) u[i] = u[i] == 0xAD ? 0x2060 : u[i];
      s = [NSString stringWithCharacters:u length:s.length];
    }
    NSMutableAttributedString *a = attributed(s, runs, count);
    // A paragraph's direction, at each of its characters. The typesetter copies the string: styles first.
    uint8_t *rtl = malloc((size_t)length);
    for (int32_t start = 0, end, stop; start < length; start = end) {
      end = start;
      do end = newline_after(u, length, end, &stop);
      while (end < length && !ends_paragraph(u[stop]));
      bool own = o.direction == VTEXT_AUTO ? reads_right_to_left(a, u, start, end) : all_rtl;
      memset(rtl + start, own, (size_t)(end - start));
      set_paragraph(a, start, end, own, o.tab);
    }
    breaker b = {.layout = l,
                 .text = a,
                 .setter = CTTypesetterCreateWithAttributedString((CFAttributedStringRef)a),
                 .u = u,
                 .rtl = rtl,
                 .length = length,
                 .width = o.width > 0 ? o.width + NEAR : 1e7};
    if (o.hyphens == VTEXT_HYPHENS_AUTO && language[0]) {
      CFStringRef name = (CFStringRef)([NSString stringWithUTF8String:language] ?: @"");
      b.locale = CFLocaleCreate(NULL, name);
      if (b.locale && !CFStringIsHyphenationAvailableForLocale(b.locale)) {
        CFRelease(b.locale);
        b.locale = NULL;
      }
    }
    break_lines(&b, o);
    if (b.locale) CFRelease(b.locale);
    CFRelease(b.setter);
    free(u);
    free(rtl);
    return l;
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
