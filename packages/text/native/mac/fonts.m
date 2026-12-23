// system.h on CoreText: faces, and glyphs as pixels. Compiled without ARC: every Create and Copy has its CFRelease.
#import <Cocoa/Cocoa.h>
#import <CoreText/CoreText.h>
#include <pthread.h>

#include "fonts.h"

static pthread_mutex_t one = PTHREAD_MUTEX_INITIALIZER;
void vtext_lock(void) { pthread_mutex_lock(&one); }
void vtext_unlock(void) { pthread_mutex_unlock(&one); }

// Faces, each a font at this size: one brought to it and back is the same in all that is drawn and measured.
static const double USUAL = 16;
static struct { CTFontRef font; CFHashCode hash; } *faces;
static int32_t face_count, face_room;

// The fonts used lately, in a ring: a text that grows step by step mustn't leave one behind for each.
enum { RECENT = 64 };
static struct { CTFontRef font; double size; int32_t face; } recent[RECENT];
static int32_t next_recent;

static void remember(CTFontRef font, double size, int32_t face) {
  if (recent[next_recent].font) CFRelease(recent[next_recent].font);
  recent[next_recent].font = (CTFontRef)CFRetain(font);
  recent[next_recent].size = size;
  recent[next_recent].face = face;
  next_recent = (next_recent + 1) % RECENT;
}

int32_t vtext_face_of(CTFontRef font) {
  for (int32_t i = 0; i < RECENT; i++) {
    if (recent[i].font == font) return recent[i].face;
  }
  double size = CTFontGetSize(font);
  for (int32_t i = 0; i < RECENT; i++) {
    if (recent[i].font && recent[i].size == size && CFEqual(recent[i].font, font)) return recent[i].face;
  }
  CTFontRef usual = CTFontCreateCopyWithAttributes(font, USUAL, NULL, NULL);
  CFHashCode hash = CFHash(usual);
  int32_t face = 0;
  while (face < face_count && !(faces[face].hash == hash && CFEqual(faces[face].font, usual))) face++;
  if (face == face_count) {
    if (face_count == face_room) {
      face_room = face_room ? face_room * 2 : 16;
      faces = realloc(faces, (size_t)face_room * sizeof *faces);
    }
    faces[face_count].font = (CTFontRef)CFRetain(usual);
    faces[face_count++].hash = hash;
  }
  CFRelease(usual);
  remember(font, size, face);
  return face;
}

CTFontRef vtext_font_at(int32_t face, double size) {
  if (face < 0 || face >= face_count) face = vtext_find("", 400, 0);
  for (int32_t i = 0; i < RECENT; i++) {
    if (recent[i].font && recent[i].face == face && recent[i].size == size) return recent[i].font;
  }
  CTFontRef font = CTFontCreateCopyWithAttributes(faces[face].font, size, NULL, NULL);
  remember(font, size, face);
  CFRelease(font);
  return font;
}

// AppKit's weight for one from 1 to 1000: its own at the hundreds, between two of them as far as it is between those.
static CGFloat weight_of(int32_t weight) {
  static const CGFloat steps[] = {-0.8, -0.6, -0.4, 0, 0.23, 0.3, 0.4, 0.56, 0.62};
  double at = MIN(MAX(weight / 100.0 - 1, 0), 8);
  int32_t low = MIN((int32_t)at, 7);
  return steps[low] + (steps[low + 1] - steps[low]) * (at - low);
}

static NSFont *of_family(NSString *family, CGFloat weight) {
  NSFontDescriptor *d = [NSFontDescriptor fontDescriptorWithFontAttributes:@{
    NSFontFamilyAttribute : family,
    NSFontTraitsAttribute : @{NSFontWeightTrait : @(weight)}
  }];
  NSFont *f = [NSFont fontWithDescriptor:d size:USUAL];
  if (!f) return nil;
  // AppKit may give another family's rather than none.
  NSString *plain = [(NSString *)CTFontCopyFamilyName((CTFontRef)f) autorelease];
  NSString *local = [(NSString *)CTFontCopyLocalizedName((CTFontRef)f, kCTFontFamilyNameKey, NULL) autorelease];
  bool same = [plain caseInsensitiveCompare:family] == NSOrderedSame ||
              (local && [local caseInsensitiveCompare:family] == NSOrderedSame);
  return same ? f : nil;
}

int32_t vtext_find(const char *family, int32_t weight, int32_t italic) {
  @autoreleasepool {
    CGFloat w = weight_of(weight);
    NSString *name = [NSString stringWithUTF8String:family];
    if (!name) return -1;
    NSFont *f = nil;
    if (!name.length) {
      f = [NSFont systemFontOfSize:USUAL weight:w];
    } else if ([name caseInsensitiveCompare:@"monospace"] == NSOrderedSame) {
      f = [NSFont monospacedSystemFontOfSize:USUAL weight:w];
    } else if ([name caseInsensitiveCompare:@"serif"] == NSOrderedSame) {
      NSFontDescriptor *d = [[NSFont systemFontOfSize:USUAL weight:w].fontDescriptor
          fontDescriptorWithDesign:NSFontDescriptorSystemDesignSerif];
      f = d ? [NSFont fontWithDescriptor:d size:USUAL] : of_family(@"Times New Roman", w);
    } else if ([name caseInsensitiveCompare:@"sans-serif"] == NSOrderedSame) {
      f = of_family(@"Helvetica Neue", w);
    } else if ([name caseInsensitiveCompare:@"emoji"] == NSOrderedSame) {
      f = of_family(@"Apple Color Emoji", w);
    } else {
      f = of_family(name, w);
    }
    if (!f) return -1;
    if (italic) {
      NSFontDescriptor *d = [f.fontDescriptor fontDescriptorWithSymbolicTraits:NSFontDescriptorTraitItalic];
      f = [NSFont fontWithDescriptor:d size:USUAL] ?: f;
    }
    return vtext_face_of((CTFontRef)f);
  }
}

vtext_metrics vtext_face_metrics(int32_t face, double size) {
  CTFontRef f = vtext_font_at(face, size);
  UniChar blank = ' ';
  CGGlyph space = 0;
  CTFontGetGlyphsForCharacters(f, &blank, &space, 1);
  double x = CTFontGetXHeight(f);
  return (vtext_metrics){.ascent = CTFontGetAscent(f),
                         .descent = CTFontGetDescent(f),
                         .leading = CTFontGetLeading(f),
                         .underline = -CTFontGetUnderlinePosition(f),
                         .thickness = CTFontGetUnderlineThickness(f),
                         .x_height = x > 0 ? x : CTFontGetAscent(f) / 2,
                         .space = CTFontGetAdvancesForGlyphs(f, kCTFontOrientationHorizontal, &space, NULL, 1)};
}

vtext_image vtext_glyph_box(int32_t face, double size, int32_t glyph, double scale, int32_t quarter) {
  vtext_image none = {0};
  CTFontRef f = vtext_font_at(face, size);
  CGGlyph g = (CGGlyph)glyph;
  CGRect box = CTFontGetBoundingRectsForGlyphs(f, kCTFontOrientationHorizontal, &g, NULL, 1);
  if (CGRectIsEmpty(box)) return none;
  double shift = quarter * 0.25;
  // A pixel around it for the antialiasing.
  double left = floor(box.origin.x * scale + shift) - 1;
  double right = ceil((box.origin.x + box.size.width) * scale + shift) + 1;
  double low = floor(box.origin.y * scale) - 1;
  double high = ceil((box.origin.y + box.size.height) * scale) + 1;
  // (What isn't true of a NaN either.)
  if (!(right - left <= VTEXT_MOST && high - low <= VTEXT_MOST && fabs(left) < 1e9 && fabs(low) < 1e9)) return none;
  return (vtext_image){.width = (int32_t)(right - left),
                       .height = (int32_t)(high - low),
                       .left = (int32_t)left,
                       .top = -(int32_t)high,
                       .color = (CTFontGetSymbolicTraits(f) & kCTFontTraitColorGlyphs) ? 1 : 0};
}

int32_t vtext_draw(int32_t face, double size, int32_t glyph, double scale, int32_t quarter, vtext_image i,
                   uint8_t *into, int64_t row) {
  CTFontRef f = vtext_font_at(face, size);
  CGGlyph g = (CGGlyph)glyph;
  CGColorSpaceRef space = i.color ? CGColorSpaceCreateWithName(kCGColorSpaceSRGB) : NULL;
  CGContextRef c = CGBitmapContextCreate(
      into, (size_t)i.width, (size_t)i.height, 8, (size_t)row, space,
      i.color ? (CGBitmapInfo)kCGImageAlphaPremultipliedLast | kCGBitmapByteOrder32Big
              : (CGBitmapInfo)kCGImageAlphaOnly);
  if (space) CGColorSpaceRelease(space);
  if (!c) return 0;
  CGContextSetShouldSmoothFonts(c, false);
  CGContextSetAllowsFontSubpixelPositioning(c, true);
  CGContextSetShouldSubpixelPositionFonts(c, true);
  CGContextSetShouldSubpixelQuantizeFonts(c, false);
  CGContextTranslateCTM(c, -i.left + quarter * 0.25, i.top + i.height);
  CGContextScaleCTM(c, scale, scale);
  CGPoint at = CGPointZero;
  CTFontDrawGlyphs(f, &g, &at, 1, c);
  CGContextRelease(c);
  return 1;
}
