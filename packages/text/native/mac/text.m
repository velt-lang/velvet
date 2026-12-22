// text.h on CoreText. Compiled without ARC: every Create and Copy has its CFRelease.
#import <Cocoa/Cocoa.h>
#import <CoreText/CoreText.h>

#include "../text.h"

struct vtext_layout {
  vtext_info info;
  vtext_glyph *glyphs;
};

// Fonts asked for, and those CoreText falls back to, by number; kept for the process's life.
static CTFontRef *fonts;
static int32_t font_count, font_room;

static int32_t number_of(CTFontRef font) {
  for (int32_t i = font_count - 1; i >= 0; i--) {
    if (CFEqual(fonts[i], font)) return i;
  }
  if (font_count == font_room) {
    font_room = font_room ? font_room * 2 : 16;
    fonts = realloc(fonts, (size_t)font_room * sizeof *fonts);
  }
  fonts[font_count] = (CTFontRef)CFRetain(font);
  return font_count++;
}

int32_t vtext_font(const char *family, double size, int32_t weight, int32_t italic) {
  @autoreleasepool {
    static const CGFloat weights[] = {-0.8, -0.6, -0.4, 0, 0.23, 0.3, 0.4, 0.56, 0.62};
    int32_t step = weight < 100 ? 0 : weight > 900 ? 8 : weight / 100 - 1;
    NSFont *f = nil;
    if (!family[0]) {
      f = [NSFont systemFontOfSize:size weight:weights[step]];
    } else if (!strcmp(family, "monospace")) {
      f = [NSFont monospacedSystemFontOfSize:size weight:weights[step]];
    } else {
      NSDictionary *traits = @{NSFontWeightTrait : @(weights[step])};
      NSFontDescriptor *d = [NSFontDescriptor fontDescriptorWithFontAttributes:@{
        NSFontFamilyAttribute : [NSString stringWithUTF8String:family] ?: @"",
        NSFontTraitsAttribute : traits
      }];
      f = [NSFont fontWithDescriptor:d size:size] ?: [NSFont systemFontOfSize:size weight:weights[step]];
    }
    if (italic) {
      NSFontDescriptor *d =
          [f.fontDescriptor fontDescriptorWithSymbolicTraits:NSFontDescriptorTraitItalic];
      f = [NSFont fontWithDescriptor:d size:size] ?: f;
    }
    return number_of((CTFontRef)f);
  }
}

vtext_layout *vtext_layout_new(const char *text, int64_t bytes, int32_t font, double width) {
  @autoreleasepool {
    vtext_layout *l = calloc(1, sizeof *l);
    NSString *s = [[[NSString alloc] initWithBytes:text
                                            length:(NSUInteger)bytes
                                          encoding:NSUTF8StringEncoding] autorelease];
    CTFontRef base = fonts[font];
    double ascent = CTFontGetAscent(base), descent = CTFontGetDescent(base);
    double line_height = ceil(ascent + descent + CTFontGetLeading(base));
    l->info.baseline = round(ascent + (line_height - ascent - descent) / 2);
    if (!s.length) {
      l->info.height = line_height;
      l->info.lines = 1;
      return l;
    }
    NSDictionary *attributes = @{(id)kCTFontAttributeName : (id)base};
    NSAttributedString *a = [[[NSAttributedString alloc] initWithString:s attributes:attributes] autorelease];
    CTTypesetterRef setter = CTTypesetterCreateWithAttributedString((CFAttributedStringRef)a);
    CFIndex start = 0, length = (CFIndex)s.length;
    int32_t room = 0;
    double y = 0;
    while (start < length) {
      CFIndex n = CTTypesetterSuggestLineBreak(setter, start, width > 0 ? width : 1e7);
      if (n < 1) n = 1;
      CTLineRef line = CTTypesetterCreateLine(setter, CFRangeMake(start, n));
      double line_width =
          CTLineGetTypographicBounds(line, NULL, NULL, NULL) - CTLineGetTrailingWhitespaceWidth(line);
      if (start + n == length) {
        line_width = CTLineGetTypographicBounds(line, NULL, NULL, NULL);
      }
      l->info.width = fmax(l->info.width, line_width);
      CFArrayRef runs = CTLineGetGlyphRuns(line);
      for (CFIndex r = 0; r < CFArrayGetCount(runs); r++) {
        CTRunRef run = CFArrayGetValueAtIndex(runs, r);
        CFIndex count = CTRunGetGlyphCount(run);
        CTFontRef f = CFDictionaryGetValue(CTRunGetAttributes(run), kCTFontAttributeName);
        int32_t number = number_of(f);
        CGGlyph *g = malloc((size_t)count * sizeof *g);
        CGPoint *p = malloc((size_t)count * sizeof *p);
        CFIndex *c = malloc((size_t)count * sizeof *c);
        CTRunGetGlyphs(run, CFRangeMake(0, 0), g);
        CTRunGetPositions(run, CFRangeMake(0, 0), p);
        CTRunGetStringIndices(run, CFRangeMake(0, 0), c);
        if (l->info.glyphs + count > room) {
          room = (l->info.glyphs + (int32_t)count) * 2;
          l->glyphs = realloc(l->glyphs, (size_t)room * sizeof *l->glyphs);
        }
        for (CFIndex i = 0; i < count; i++) {
          l->glyphs[l->info.glyphs++] =
              (vtext_glyph){number, g[i], (int32_t)c[i], (float)p[i].x,
                            (float)(y + l->info.baseline - p[i].y)};
        }
        free(g);
        free(p);
        free(c);
      }
      CFRelease(line);
      start += n;
      y += line_height;
      l->info.lines++;
    }
    CFRelease(setter);
    l->info.height = y;
    return l;
  }
}
vtext_info vtext_layout_info(vtext_layout *l) { return l->info; }
void vtext_layout_glyphs(vtext_layout *l, vtext_glyph *into) {
  memcpy(into, l->glyphs, (size_t)l->info.glyphs * sizeof *into);
}
void vtext_layout_free(vtext_layout *l) {
  free(l->glyphs);
  free(l);
}

static uint8_t *pixels;
static size_t pixels_room, pixels_size;

vtext_image vtext_raster(int32_t font, int32_t glyph, double scale, int32_t quarter) {
  vtext_image out = {0};
  CTFontRef f = fonts[font];
  CGGlyph g = (CGGlyph)glyph;
  CGRect box = CTFontGetBoundingRectsForGlyphs(f, kCTFontOrientationHorizontal, &g, NULL, 1);
  out.color = (CTFontGetSymbolicTraits(f) & kCTFontTraitColorGlyphs) ? 1 : 0;
  pixels_size = 0;
  if (CGRectIsEmpty(box)) return out;
  double shift = quarter * 0.25;
  // A pixel around it for the antialiasing.
  int32_t x0 = (int32_t)floor(box.origin.x * scale + shift) - 1;
  int32_t x1 = (int32_t)ceil((box.origin.x + box.size.width) * scale + shift) + 1;
  int32_t y0 = (int32_t)floor(box.origin.y * scale) - 1;
  int32_t y1 = (int32_t)ceil((box.origin.y + box.size.height) * scale) + 1;
  out.width = x1 - x0;
  out.height = y1 - y0;
  out.left = x0;
  out.top = -y1;
  size_t row = (size_t)out.width * (out.color ? 4 : 1);
  pixels_size = row * (size_t)out.height;
  if (pixels_size > pixels_room) {
    pixels_room = pixels_size * 2;
    pixels = realloc(pixels, pixels_room);
  }
  memset(pixels, 0, pixels_size);
  CGColorSpaceRef space = out.color ? CGColorSpaceCreateWithName(kCGColorSpaceSRGB) : NULL;
  CGContextRef c = CGBitmapContextCreate(
      pixels, (size_t)out.width, (size_t)out.height, 8, row, space,
      out.color ? (CGBitmapInfo)kCGImageAlphaPremultipliedLast | kCGBitmapByteOrder32Big
                : (CGBitmapInfo)kCGImageAlphaOnly);
  if (space) CGColorSpaceRelease(space);
  if (!c) {
    pixels_size = 0;
    return (vtext_image){0};
  }
  CGContextSetShouldSmoothFonts(c, false);
  CGContextSetAllowsFontSubpixelPositioning(c, true);
  CGContextSetShouldSubpixelPositionFonts(c, true);
  CGContextSetShouldSubpixelQuantizeFonts(c, false);
  CGContextTranslateCTM(c, -x0 + shift, -y0);
  CGContextScaleCTM(c, scale, scale);
  CGPoint at = CGPointZero;
  CTFontDrawGlyphs(f, &g, &at, 1, c);
  CGContextRelease(c);
  return out;
}
void vtext_raster_copy(uint8_t *into, int64_t bytes) {
  memcpy(into, pixels, (size_t)bytes < pixels_size ? (size_t)bytes : pixels_size);
}
