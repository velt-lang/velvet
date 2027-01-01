// parked/ios: opaque <in.png> <out.png>: an icon as an iPhone wants it, a full square of 1024 without anything to see through. The system cuts the
// corners itself, and shows black where a picture lets it through; so what is open is filled with the colour the icon has near its left edge.
// Runs on the Mac, while the app is put together.
#import <CoreGraphics/CoreGraphics.h>
#import <Foundation/Foundation.h>
#import <ImageIO/ImageIO.h>

int main(int argc, char **argv) {
  if (argc != 3) return 2;
  @autoreleasepool {
    CGImageSourceRef from = CGImageSourceCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:@(argv[1])], NULL);
    CGImageRef icon = from ? CGImageSourceCreateImageAtIndex(from, 0, NULL) : NULL;
    if (!icon || CGImageGetWidth(icon) != CGImageGetHeight(icon)) {
      fprintf(stderr, "opaque: %s is no square picture\n", argv[1]);
      return 1;
    }
    enum { SIDE = 1024 };
    CGColorSpaceRef srgb = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    uint8_t *pixels = calloc(SIDE * SIDE, 4);
    CGContextRef c = CGBitmapContextCreate(pixels, SIDE, SIDE, 8, SIDE * 4, srgb, (CGBitmapInfo)kCGImageAlphaPremultipliedLast);
    CGRect all = CGRectMake(0, 0, SIDE, SIDE);
    CGContextDrawImage(c, all, icon);
    // The first pixel of the middle row that hides what is behind it.
    const uint8_t *row = pixels + (SIDE / 2) * SIDE * 4, *p = row;
    while (p < row + SIDE * 4 && p[3] < 255) p += 4;
    if (p == row + SIDE * 4) {
      fprintf(stderr, "opaque: %s shows nothing in its middle row\n", argv[1]);
      return 1;
    }
    CGFloat ground[4] = {p[0] / 255.0, p[1] / 255.0, p[2] / 255.0, 1};
    CGContextClearRect(c, all);
    CGContextSetFillColor(c, ground);
    CGContextSetFillColorSpace(c, srgb);
    CGContextSetFillColor(c, ground);
    CGContextFillRect(c, all);
    CGContextDrawImage(c, all, icon);
    // (Without the fourth value in the file: a picture that could let something through is refused by the store.)
    CGContextRef flat = CGBitmapContextCreate(NULL, SIDE, SIDE, 8, SIDE * 4, srgb, (CGBitmapInfo)kCGImageAlphaNoneSkipLast);
    CGImageRef with = CGBitmapContextCreateImage(c);
    CGContextDrawImage(flat, all, with);
    CGImageRef out = CGBitmapContextCreateImage(flat);
    CGImageDestinationRef to = CGImageDestinationCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:@(argv[2])], CFSTR("public.png"), 1, NULL);
    if (!to) return 1;
    CGImageDestinationAddImage(to, out, NULL);
    return CGImageDestinationFinalize(to) ? 0 : 1;
  }
}
