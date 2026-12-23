// text.h on CoreText: fonts and glyphs as pixels. Compiled without ARC: every Create and Copy has its CFRelease.
#import <Cocoa/Cocoa.h>
#import <CoreText/CoreText.h>

#include "fonts.h"

// Fonts asked for, and those CoreText falls back to, by number; kept for the process's life.
static CTFontRef *fonts;
static int32_t font_count, font_room;

int32_t vtext_number_of(CTFontRef font) {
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
    return vtext_number_of((CTFontRef)f);
  }
}

CTFontRef vtext_font_at(int32_t font) {
  if (font < 0 || font >= font_count) font = vtext_font("", 14, 400, 0);
  return fonts[font];
}

vtext_metrics vtext_font_metrics(int32_t font) {
  CTFontRef f = vtext_font_at(font);
  UniChar blank = ' ';
  CGGlyph space = 0;
  CTFontGetGlyphsForCharacters(f, &blank, &space, 1);
  double thick = fmax(1, CTFontGetUnderlineThickness(f));
  return (vtext_metrics){.ascent = CTFontGetAscent(f),
                         .descent = CTFontGetDescent(f),
                         .leading = CTFontGetLeading(f),
                         .underline = -CTFontGetUnderlinePosition(f),
                         .strike = CTFontGetXHeight(f) / 2 + thick / 2,
                         .thickness = thick,
                         .space = CTFontGetAdvancesForGlyphs(f, kCTFontOrientationHorizontal, &space, NULL, 1)};
}

static uint8_t *pixels;
static size_t pixels_room, pixels_size;
// More than this isn't kept for the next glyph.
enum { KEPT = 1 << 20 };

vtext_image vtext_raster(int32_t font, int32_t glyph, double scale, int32_t quarter, int32_t most) {
  vtext_image out = {0};
  pixels_size = 0;
  if (!isfinite(scale) || scale <= 0) return out;
  CTFontRef f = vtext_font_at(font);
  CGGlyph g = (CGGlyph)glyph;
  CGRect box = CTFontGetBoundingRectsForGlyphs(f, kCTFontOrientationHorizontal, &g, NULL, 1);
  if (CGRectIsEmpty(box)) return out;
  double shift = quarter * 0.25;
  // A pixel around it for the antialiasing.
  double left = floor(box.origin.x * scale + shift) - 1;
  double right = ceil((box.origin.x + box.size.width) * scale + shift) + 1;
  double low = floor(box.origin.y * scale) - 1;
  double high = ceil((box.origin.y + box.size.height) * scale) + 1;
  // (What isn't true of a NaN either.)
  if (!(right - left <= most && high - low <= most && fabs(left) < 1e9 && fabs(low) < 1e9)) return out;
  int32_t x0 = (int32_t)left, x1 = (int32_t)right, y0 = (int32_t)low, y1 = (int32_t)high;
  out.color = (CTFontGetSymbolicTraits(f) & kCTFontTraitColorGlyphs) ? 1 : 0;
  out.width = x1 - x0;
  out.height = y1 - y0;
  out.left = x0;
  out.top = -y1;
  size_t row = (size_t)out.width * (out.color ? 4 : 1);
  pixels_size = row * (size_t)out.height;
  if (pixels_size > pixels_room) {
    free(pixels);
    pixels_room = pixels_size < KEPT / 2 ? pixels_size * 2 : pixels_size;
    pixels = malloc(pixels_room);
    if (!pixels) {
      pixels_room = pixels_size = 0;
      return (vtext_image){0};
    }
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
  if (pixels_size) memcpy(into, pixels, (size_t)bytes < pixels_size ? (size_t)bytes : pixels_size);
  if (pixels_room <= KEPT) return;
  free(pixels);
  pixels = NULL;
  pixels_room = pixels_size = 0;
}
