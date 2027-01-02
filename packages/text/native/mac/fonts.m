// system.h on CoreText: faces, and glyphs as pixels. Compiled without ARC: every Create and Copy has its CFRelease.
#include "system_fonts.h"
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

// The fonts of files that were added, as descriptors, and the files. They aren't registered with the system: that would
// leave it to the system which of two fonts of one name is meant.
static NSMutableArray *added;
static NSMutableSet *added_paths;

int32_t vtext_add(const char *path) {
  @autoreleasepool {
    NSString *p = [[NSString stringWithUTF8String:path] stringByStandardizingPath];
    if (!p.length) return 0;
    NSURL *url = [NSURL fileURLWithPath:p];
    if ([added_paths containsObject:url.path]) return 1;
    NSArray *found = [(NSArray *)CTFontManagerCreateFontDescriptorsFromURL((CFURLRef)url) autorelease];
    if (!found.count) return 0;
    if (!added) {
      added = [[NSMutableArray alloc] init];
      added_paths = [[NSMutableSet alloc] init];
    }
    [added addObjectsFromArray:found];
    [added_paths addObject:url.path];
    return 1;
  }
}

static bool is_named(CTFontRef f, NSString *family) {
  CFStringRef names[] = {CTFontCopyFamilyName(f), CTFontCopyLocalizedName(f, kCTFontFamilyNameKey, NULL)};
  bool same = false;
  for (int i = 0; i < 2; i++) {
    if (!names[i]) continue;
    same = same || [(NSString *)names[i] caseInsensitiveCompare:family] == NSOrderedSame;
    CFRelease(names[i]);
  }
  return same;
}

enum { WEIGHT_AXIS = 'wght' };

// `f` at a weight from 1 to 1000 on its axis, or as it is when it has none.
static CTFontRef weighted(CTFontRef f, int32_t weight) {
  bool has = false;
  NSArray *axes = [(NSArray *)CTFontCopyVariationAxes(f) autorelease];
  for (NSDictionary *a in axes) has = has || [a[(id)kCTFontVariationAxisIdentifierKey] intValue] == WEIGHT_AXIS;
  if (!has) return (CTFontRef)CFRetain(f);
  NSDictionary *more = @{(id)kCTFontVariationAttribute : @{@(WEIGHT_AXIS) : @(weight)}};
  CTFontDescriptorRef d = CTFontDescriptorCreateWithAttributes((CFDictionaryRef)more);
  CTFontRef out = CTFontCreateCopyWithAttributes(f, USUAL, NULL, d);
  CFRelease(d);
  return out;
}

// The one of a family among the files' fonts: slanted or not as asked if it can be, then the nearest weight. Autoreleased.
static CTFontRef of_files(NSString *family, int32_t weight, int32_t italic) {
  CTFontRef best = NULL;
  double off = INFINITY;
  for (id d in added) {
    CTFontRef f = (CTFontRef)[(id)CTFontCreateWithFontDescriptor((CTFontDescriptorRef)d, USUAL, NULL) autorelease];
    if (!is_named(f, family)) continue;
    CTFontRef w = (CTFontRef)[(id)weighted(f, weight) autorelease];
    NSDictionary *traits = [(NSDictionary *)CTFontCopyTraits(w) autorelease];
    bool slanted = CTFontGetSymbolicTraits(w) & kCTFontTraitItalic;
    double by = fabs([traits[(id)kCTFontWeightTrait] doubleValue] - weight_of(weight)) + (slanted == (italic != 0) ? 0 : 10);
    if (by < off) {
      off = by;
      best = w;
    }
  }
  return best;
}

static NSFont *of_family(NSString *family, CGFloat weight) {
  NSFontDescriptor *d = [NSFontDescriptor fontDescriptorWithFontAttributes:@{
    NSFontFamilyAttribute : family,
    NSFontTraitsAttribute : @{NSFontWeightTrait : @(weight)}
  }];
  NSFont *f = [NSFont fontWithDescriptor:d size:USUAL];
  if (!f) return nil;
  // AppKit may give another family's rather than none.
  return is_named((CTFontRef)f, family) ? f : nil;
}

// The fonts that were opened from bytes. One descriptor for each, kept: two that are made of the same bytes are two fonts to Core Text, and each
// look would give another face.
static struct { const uint8_t *bytes; CTFontDescriptorRef font; } *opened;
static int32_t opened_count;
// Their faces, by weight: a font of bytes at a weight on its axis is another font to Core Text each time it is made, also of one descriptor.
static struct { const uint8_t *bytes; int32_t weight, face; } *weighed;
static int32_t weighed_count;

// (No bold and no slant is made up, as for the fonts of files.)
int32_t vtext_open_bytes(const vtext_font *font, int32_t weight, int32_t italic) {
  (void)italic;
  for (int32_t i = 0; i < weighed_count; i++) {
    if (weighed[i].bytes == font->bytes && weighed[i].weight == weight) return weighed[i].face;
  }
  @autoreleasepool {
    int32_t at = 0;
    while (at < opened_count && opened[at].bytes != font->bytes) at++;
    CTFontDescriptorRef d = at < opened_count ? opened[at].font : NULL;
    if (!d) {
      NSData *bytes = [NSData dataWithBytesNoCopy:(void *)font->bytes length:(NSUInteger)font->size freeWhenDone:NO];
      d = CTFontManagerCreateFontDescriptorFromData((CFDataRef)bytes);
      if (!d) return -1;
    }
    CTFontRef f = (CTFontRef)[(id)CTFontCreateWithFontDescriptor(d, USUAL, NULL) autorelease];
    if (at == opened_count) {
      // (What is no font is given back by the caller, and its place may be another's then.)
      if (!f) {
        CFRelease(d);
        return -1;
      }
      opened = realloc(opened, (size_t)(opened_count + 1) * sizeof *opened);
      opened[opened_count].bytes = font->bytes;
      opened[opened_count++].font = d;
    }
    if (!f) return -1;
    int32_t face = vtext_face_of((CTFontRef)[(id)weighted(f, weight) autorelease]);
    weighed = realloc(weighed, (size_t)(weighed_count + 1) * sizeof *weighed);
    weighed[weighed_count].bytes = font->bytes;
    weighed[weighed_count].weight = weight;
    weighed[weighed_count++].face = face;
    return face;
  }
}

int32_t vtext_find(const char *family, int32_t weight, int32_t italic) {
  @autoreleasepool {
    CGFloat w = weight_of(weight);
    NSString *name = [NSString stringWithUTF8String:family];
    if (!name) return -1;
    NSFont *f = nil;
    CTFontRef own = name.length ? of_files(name, weight, italic) : NULL;
    if (own) return vtext_face_of(own);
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
      // With what it has already: asked for the slant alone, a family gives up its weight.
      NSFontDescriptorSymbolicTraits traits = f.fontDescriptor.symbolicTraits | NSFontDescriptorTraitItalic;
      NSFontDescriptor *d = [f.fontDescriptor fontDescriptorWithSymbolicTraits:traits];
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

static bool draw(CTFontRef f, CGGlyph g, CGContextRef c, double x, double y, double scale) {
  if (!c) return false;
  CGContextSetShouldSmoothFonts(c, false);
  CGContextSetAllowsFontSubpixelPositioning(c, true);
  CGContextSetShouldSubpixelPositionFonts(c, true);
  CGContextSetShouldSubpixelQuantizeFonts(c, false);
  CGContextTranslateCTM(c, x, y);
  CGContextScaleCTM(c, scale, scale);
  CGPoint at = CGPointZero;
  CTFontDrawGlyphs(f, &g, &at, 1, c);
  CGContextRelease(c);
  return true;
}

static CGContextRef context_of(void *into, vtext_image i, int64_t row) {
  CGColorSpaceRef space = i.color ? CGColorSpaceCreateWithName(kCGColorSpaceSRGB) : NULL;
  CGContextRef c = CGBitmapContextCreate(into, (size_t)i.width, (size_t)i.height, 8, (size_t)row, space,
                                         i.color ? (CGBitmapInfo)kCGImageAlphaPremultipliedLast | kCGBitmapByteOrder32Big
                                                 : (CGBitmapInfo)kCGImageAlphaOnly);
  if (space) CGColorSpaceRelease(space);
  return c;
}

// The glyph has colours of its own. A font with some has plain glyphs too, which take the colour they are given: a small
// picture of it in pure green has something else in it, or hasn't.
static bool has_colour(CTFontRef f, CGGlyph g, CGRect box) {
  if (!(CTFontGetSymbolicTraits(f) & kCTFontTraitColorGlyphs)) return false;
  enum { SIDE = 16 };
  uint8_t p[SIDE * SIDE * 4] = {0};
  double scale = SIDE / fmax(box.size.width, box.size.height);
  CGContextRef c = context_of(p, (vtext_image){.width = SIDE, .height = SIDE, .color = 1}, SIDE * 4);
  if (c) CGContextSetRGBFillColor(c, 0, 1, 0, 1);
  draw(f, g, c, -box.origin.x * scale, -box.origin.y * scale, scale);
  for (int32_t i = 0; i < SIDE * SIDE * 4; i += 4) {
    // (sRGB's pure green, whatever space the colour above was meant in: a little of the others may come with it.)
    if (p[i] > 40 || p[i + 2] > 40 || (p[i + 3] > 80 && p[i + 1] < p[i + 3] - 40)) return true;
  }
  return false;
}

vtext_image vtext_glyph_box(int32_t face, double size, int32_t glyph, double scale, int32_t quarter) {
  vtext_image none = {0};
  CTFontRef f = vtext_font_at(face, size);
  CGGlyph g = (CGGlyph)glyph;
  CGRect box = CTFontGetBoundingRectsForGlyphs(f, kCTFontOrientationHorizontal, &g, NULL, 1);
  if (CGRectIsEmpty(box)) return none;
  bool colour = has_colour(f, g, box);
  double shift = colour ? 0 : quarter * 0.25;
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
                       .color = colour ? 1 : 0};
}

int32_t vtext_draw(int32_t face, double size, int32_t glyph, double scale, int32_t quarter, vtext_image i,
                   uint8_t *into, int64_t row) {
  double shift = i.color ? 0 : quarter * 0.25;
  return draw(vtext_font_at(face, size), (CGGlyph)glyph, context_of(into, i, row), -i.left + shift, i.top + i.height, scale);
}
