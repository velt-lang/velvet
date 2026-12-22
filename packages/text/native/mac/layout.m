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

static void add_glyphs(vtext_layout *l, CTRunRef run, int32_t from) {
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
    int32_t cluster = from + (int32_t)c[i];
    l->glyphs[at + i] = (vtext_glyph){font, g[i], cluster, (float)p[i].x, (float)-p[i].y};
    l->places[at + i] = (vtext_place){(float)a[i].width, flags};
  }
  l->info.glyphs += count;
  free(g);
  free(p);
  free(a);
  free(c);
}

// `from`: the index in the text of the typeset string's first character.
static void add_line(vtext_layout *l, CTLineRef line, int32_t from, vtext_line r) {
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

static void set_paragraph(NSMutableAttributedString *a, int32_t start, int32_t end, bool rtl) {
  CTWritingDirection direction = rtl ? kCTWritingDirectionRightToLeft : kCTWritingDirectionLeftToRight;
  CTParagraphStyleSetting set[] = {
      {kCTParagraphStyleSpecifierBaseWritingDirection, sizeof direction, &direction}};
  CTParagraphStyleRef style = CTParagraphStyleCreate(set, 1);
  [a addAttribute:(id)kCTParagraphStyleAttributeName
            value:(id)style
            range:NSMakeRange((NSUInteger)start, (NSUInteger)(end - start))];
  CFRelease(style);
}

vtext_layout *vtext_layout_new(const char *text, int64_t bytes, const vtext_run *runs, int32_t count,
                               double width, int32_t last_line) {
  @autoreleasepool {
    vtext_layout *l = calloc(1, sizeof *l);
    NSString *s = [[[NSString alloc] initWithBytes:text
                                            length:(NSUInteger)bytes
                                          encoding:NSUTF8StringEncoding] autorelease];
    int32_t length = (int32_t)s.length;
    if (!length) {
      add_line(l, NULL, 0, (vtext_line){0});
      return l;
    }
    unichar *u = malloc((size_t)length * sizeof *u);
    [s getCharacters:u range:NSMakeRange(0, s.length)];
    NSMutableAttributedString *a = attributed(s, runs, count);
    // A paragraph's direction, at each of its characters. The typesetter copies the string: styles first.
    uint8_t *rtl = malloc((size_t)length);
    for (int32_t start = 0, end, stop; start < length; start = end) {
      end = start;
      do end = newline_after(u, length, end, &stop);
      while (end < length && !ends_paragraph(u[stop]));
      memset(rtl + start, reads_right_to_left(a, u, start, end), (size_t)(end - start));
      set_paragraph(a, start, end, rtl[start]);
    }
    CTTypesetterRef setter = CTTypesetterCreateWithAttributedString((CFAttributedStringRef)a);
    double most = width > 0 ? width + NEAR : 1e7;
    for (int32_t start = 0, stop, after; start < length; start = after) {
      after = newline_after(u, length, start, &stop);
      while (start < after) {
        int32_t end = start + (int32_t)MAX(1, CTTypesetterSuggestLineBreak(setter, start, most));
        if (end >= stop) end = after;
        CTLineRef line = CTTypesetterCreateLine(setter, CFRangeMake(start, end - start));
        add_line(l, line, 0, (vtext_line){.start = start,
                                          .end = MIN(end, stop),
                                          .next = end,
                                          .flags = rtl[start] ? VTEXT_RTL : 0});
        CFRelease(line);
        start = end;
      }
    }
    if (last_line && ends_line(u[length - 1])) {
      add_line(l, NULL, 0, (vtext_line){.start = length, .end = length, .next = length});
    }
    CFRelease(setter);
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
