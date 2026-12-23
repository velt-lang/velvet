// system.h on CoreText: the glyphs of a line. Compiled without ARC: every Create and Copy has its CFRelease.
#import <Cocoa/Cocoa.h>

#include "../common.h"
#include "fonts.h"

// The longest word whose letters are joined as in the whole text, in units.
enum { WORD = 128 };
// What is typeset at once, and how far from its end a line must stay unless its paragraph ends there.
enum { WINDOW = 1024, MARGIN = WORD + 32 };

struct vtext_text {
  const vtext_source *source;
  NSArray *looks;  // the attributes of each run, left to right and right to left
  // What is typeset now: the text from `from` to `to`, for lines from `asked` on.
  CTTypesetterRef setter;
  int32_t from, to, asked;
};

// The face a run of the text asked for, among its attributes: CoreText hands it back with the glyphs.
static NSString *const FACE = @"VelvetFace";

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

static NSArray *looks_of(const vtext_source *s) {
  NSMutableArray *looks = [NSMutableArray arrayWithCapacity:(NSUInteger)s->run_count * 2];
  CTParagraphStyleRef styles[] = {paragraph_style(false, s->tab), paragraph_style(true, s->tab)};
  NSString *language = s->language[0] ? [NSString stringWithUTF8String:s->language] : nil;
  for (int32_t i = 0; i < s->run_count * 2; i++) {
    const vtext_run *r = &s->runs[i / 2];
    NSMutableDictionary *d = [NSMutableDictionary dictionaryWithCapacity:5];
    d[FACE] = @(r->face);
    d[(id)kCTFontAttributeName] = (id)vtext_font_at(r->face, r->size);
    d[(id)kCTParagraphStyleAttributeName] = (id)styles[i % 2];
    if (r->spacing != 0) d[(id)kCTTrackingAttributeName] = @(r->spacing);
    if (language) d[(id)kCTLanguageAttributeName] = language;
    [looks addObject:d];
  }
  CFRelease(styles[0]);
  CFRelease(styles[1]);
  return looks;
}

vtext_text *vtext_open(const vtext_source *source) {
  @autoreleasepool {
    vtext_text *t = calloc(1, sizeof *t);
    t->source = source;
    t->looks = [looks_of(source) retain];
    return t;
  }
}

void vtext_close(vtext_text *t) {
  if (t->setter) CFRelease(t->setter);
  [t->looks release];
  free(t);
}

static NSDictionary *look_at(const vtext_text *t, int32_t at) {
  return t->looks[(NSUInteger)(vtext_run_at(t->source, at) * 2 + vtext_paragraph_at(t->source, at)->rtl)];
}

// Which font shows an emoji is ours to say (system.h), and CoreText sees it otherwise in two cases. It takes "a" from another
// font when U+FE0F follows, though none has a picture of it, and it gives up the emoji font at U+FE0E even where a run asked
// for just that font. Neither sign is anything to it then but a word joiner, which is as long and shows as little.
static bool is_void(const vtext_source *s, int32_t at) {
  const uint16_t *u = s->units;
  static int32_t emoji = -1;
  if (at == 0 || (u[at] != 0xFE0E && u[at] != 0xFE0F)) return false;
  const vtext_run *r = &s->runs[vtext_run_at(s, at)];
  if (emoji < 0) emoji = vtext_find("emoji", 400, 0);
  bool pair = at > 1 && u[at - 1] >= 0xDC00 && u[at - 1] <= 0xDFFF;
  CGGlyph glyphs[2] = {0};
  CTFontRef font = vtext_font_at(u[at] == 0xFE0F ? emoji : r->face, r->size);
  bool has = CTFontGetGlyphsForCharacters(font, u + at - (pair ? 2 : 1), glyphs, pair ? 2 : 1);
  return has == (u[at] == 0xFE0E);
}

static NSMutableAttributedString *text_of(const vtext_text *t, int32_t from, int32_t to) {
  const vtext_source *s = t->source;
  NSString *plain = [NSString stringWithCharacters:s->units + from length:(NSUInteger)(to - from)];
  NSMutableAttributedString *a = [[[NSMutableAttributedString alloc] initWithString:plain] autorelease];
  if (from >= to) return a;
  for (int32_t at = from; at < to; at++) {
    if (is_void(s, at)) [a replaceCharactersInRange:NSMakeRange((NSUInteger)(at - from), 1) withString:@"\u2060"];
  }
  const vtext_paragraph *p = vtext_paragraph_at(s, from);
  int32_t run = vtext_run_at(s, from);
  for (int32_t at = from, end; at < to; at = end) {
    while (p->end <= at) p++;
    while (run + 1 < s->run_count && s->run_starts[run + 1] <= at) run++;
    end = MIN(to, p->end);
    if (run + 1 < s->run_count) end = MIN(end, s->run_starts[run + 1]);
    [a setAttributes:t->looks[(NSUInteger)(run * 2 + p->rtl)]
               range:NSMakeRange((NSUInteger)(at - from), (NSUInteger)(end - at))];
  }
  return a;
}

// Where to typeset from for a line that starts at `start`: far enough back for its letters to join as in the whole text, and
// for the letter that decides the direction of the digits and signs after it.
static int32_t context_of(const vtext_source *s, int32_t start) {
  const vtext_paragraph *p = vtext_paragraph_at(s, start);
  const uint16_t *u = s->units;
  if (p->marked) return p->start;
  int32_t i = start, least = MAX(p->start, start - WINDOW);
  while (i > least && !vtext_is_letter(u[i - 1])) i--;
  least = MAX(p->start, i - WORD);
  while (i > least && u[i - 1] < 0x2E80 && !vtext_is_space(u[i - 1])) i--;
  // One more, as a mark may belong to it; and not between the two halves of a character.
  if (i > p->start) i--;
  while (i > p->start && u[i] >= 0xDC00 && u[i] <= 0xDFFF) i--;
  return i;
}

// Without the option CoreText leaves the kerning out of texts of some 10,000 units or more, and says nothing.
static CTTypesetterRef typeset(NSAttributedString *a) {
  NSDictionary *options = @{(id)kCTTypesetterOptionAllowUnboundedLayout : @YES};
  return CTTypesetterCreateWithAttributedStringAndOptions((CFAttributedStringRef)a, (CFDictionaryRef)options);
}

// Typesets the text around the line from `start` to `end`.
static void widen(vtext_text *t, int32_t start, int32_t end) {
  const vtext_source *s = t->source;
  const vtext_paragraph *p = vtext_paragraph_at(s, start);
  int32_t size = WINDOW;
  while (size - MARGIN < end - start && size < s->length) size *= 2;
  if (t->setter) CFRelease(t->setter);
  // A short paragraph from its start: which font CoreText takes for what the run's lacks may depend on all before it.
  bool all = p->end - p->start <= WINDOW;
  t->from = all ? p->start : context_of(s, start);
  t->asked = all ? p->start : start;
  t->to = s->length - start > size ? start + size : s->length;
  // It begins at the paragraph's start then: once whole costs less than a longer window for each few lines.
  if (p->marked && t->to < p->end) t->to = p->end;
  t->setter = typeset(text_of(t, t->from, t->to));
}

// What is typeset tells how the line from `start` to `end` looks.
static bool sees(const vtext_text *t, int32_t start, int32_t end) {
  return t->setter && start >= t->asked && end <= t->to &&
         (t->to >= vtext_paragraph_at(t->source, start)->end || end + MARGIN <= t->to);
}

// The face of the font that shows a run's glyphs.
static int32_t face_of(CFDictionaryRef look, CTFontRef font) {
  if (CTFontGetSymbolicTraits(font) & kCTFontTraitColorGlyphs) {
    // One with colours comes back with a palette chosen, as another font: it is the face asked for all the same.
    int32_t asked = [((NSDictionary *)look)[FACE] intValue];
    CGFontRef shows = CTFontCopyGraphicsFont(font, NULL);
    CGFontRef own = CTFontCopyGraphicsFont(vtext_font_at(asked, CTFontGetSize(font)), NULL);
    bool same = CFEqual(shows, own);
    CFRelease(shows);
    CFRelease(own);
    if (same) return asked;
  }
  return vtext_face_of(font);
}

// Adds a run's glyphs, of a line that begins at `origin`. The string begins at `from` in the text, and what is at `added` or after isn't in it: that is `like`'s.
static void add(CTRunRef run, int32_t from, int32_t added, int32_t like, double origin, double *pen,
                vtext_glyphs *into) {
  int32_t count = (int32_t)CTRunGetGlyphCount(run);
  if (count <= 0) return;
  CFDictionaryRef look = CTRunGetAttributes(run);
  CTFontRef font = CFDictionaryGetValue(look, kCTFontAttributeName);
  int32_t face = face_of(look, font), flags = CTRunGetStatus(run) & kCTRunStatusRightToLeft ? VTEXT_RTL : 0;
  float size = (float)CTFontGetSize(font);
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
  vtext_shaped *out = vtext_more(into, count);
  for (int32_t i = 0; i < count; i++) {
    int32_t cluster = from + (int32_t)c[i];
    bool own = cluster < added;
    // CoreText gives the places glyphs are drawn at, and how far it is from each to the next one's. So where a run begins
    // with a glyph drawn beside the pen, that is in no advance. (Less than this is what its sum and ours differ by.)
    double dx = o[i].x - origin - *pen;
    if (fabs(dx) < 0.001) dx = 0;
    out[i] = (vtext_shaped){.face = face,
                            .size = size,
                            .glyph = g[i],
                            .cluster = own ? cluster : like,
                            .advance = (float)(a[i].width + dx),
                            .dx = (float)dx,
                            .dy = o[i].y == 0 ? 0 : (float)-o[i].y,
                            .flags = flags | (own ? 0 : VTEXT_ADDED)};
    *pen += (double)out[i].advance;
  }
  free(g);
  free(o);
  free(a);
  free(c);
}

void vtext_shape(vtext_text *t, int32_t start, int32_t end, uint16_t mark, int32_t like, vtext_glyphs *into) {
  @autoreleasepool {
    CTLineRef line;
    int32_t from, added = INT32_MAX;
    if (mark) {
      from = context_of(t->source, start);
      added = end;
      NSMutableAttributedString *a = text_of(t, from, end);
      NSString *m = [NSString stringWithCharacters:&mark length:1];
      [a appendAttributedString:[[[NSAttributedString alloc] initWithString:m attributes:look_at(t, like)] autorelease]];
      CTTypesetterRef setter = typeset(a);
      line = CTTypesetterCreateLine(setter, CFRangeMake(start - from, (CFIndex)a.length - (start - from)));
      CFRelease(setter);
    } else {
      if (!sees(t, start, end)) widen(t, start, end);
      from = t->from;
      line = CTTypesetterCreateLine(t->setter, CFRangeMake(start - from, end - start));
    }
    double pen = 0;
    CFArrayRef runs = CTLineGetGlyphRuns(line);
    // CoreText lets the white space a line ends with hang over its left end, if that is where it ends.
    bool hangs = CFArrayGetCount(runs) && vtext_paragraph_at(t->source, start)->rtl;
    double origin = hangs ? -CTLineGetTrailingWhitespaceWidth(line) : 0;
    for (CFIndex i = 0; i < CFArrayGetCount(runs); i++) {
      add(CFArrayGetValueAtIndex(runs, i), from, added, like, origin, &pen, into);
    }
    CFRelease(line);
  }
}
