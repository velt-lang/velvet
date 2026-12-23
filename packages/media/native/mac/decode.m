// media.h on ImageIO. Compiled without ARC: every Create and Copy has its CFRelease.
#import <Accelerate/Accelerate.h>
#import <Foundation/Foundation.h>
#import <ImageIO/ImageIO.h>

#include "../media.h"

// A `vmedia_image` is a CGImage: nothing else is needed of it.
static CGImageRef image_of(vmedia_image *i) { return (CGImageRef)(void *)i; }

vmedia_image *vmedia_open(const uint8_t *bytes, uint64_t length, vmedia_info *info) {
  *info = (vmedia_info){0, 0, VMEDIA_BROKEN};
  @autoreleasepool {
    // A copy, as the image may read from it later.
    CFDataRef data = CFDataCreate(NULL, bytes, (CFIndex)length);
    if (!data) return NULL;
    CGImageSourceRef source = CGImageSourceCreateWithData(data, NULL);
    CFRelease(data);
    if (!source) return NULL;
    CGImageRef image = NULL;
    // A file that is cut short decodes too, with a grey rest, and its state is "complete" all the same: that it
    // goes on to its end is looked at in lib.velt.
    if (CGImageSourceGetCount(source) > 0) {
      // The size first, so that a small file that says it is huge takes no memory.
      NSDictionary *about = [(NSDictionary *)CGImageSourceCopyPropertiesAtIndex(source, 0, NULL) autorelease];
      long long width = [about[(NSString *)kCGImagePropertyPixelWidth] longLongValue];
      long long height = [about[(NSString *)kCGImagePropertyPixelHeight] longLongValue];
      info->state = vmedia_size(width, height, length);
      if (info->state == VMEDIA_FINE) {
        NSDictionary *now = @{(NSString *)kCGImageSourceShouldCacheImmediately : @YES};
        image = CGImageSourceCreateImageAtIndex(source, 0, (CFDictionaryRef)now);
      }
    }
    CFRelease(source);
    if (!image) {
      info->state = info->state == VMEDIA_TOO_LARGE ? VMEDIA_TOO_LARGE : VMEDIA_BROKEN;
      return NULL;
    }
    *info = (vmedia_info){(int32_t)CGImageGetWidth(image), (int32_t)CGImageGetHeight(image), VMEDIA_FINE};
    return (vmedia_image *)(void *)image;
  }
}

// The image's numbers as they are: read as in its own colour space, nothing has to be converted.
static int as_they_are(CGImageRef image, uint8_t *into, size_t width, size_t height) {
  CGColorSpaceRef space = CGImageGetColorSpace(image);
  if (!space) return 0;
  if (CGColorSpaceGetModel(space) == kCGColorSpaceModelIndexed) space = CGColorSpaceGetBaseColorSpace(space);
  int grey = CGColorSpaceGetModel(space) == kCGColorSpaceModelMonochrome;
  if (!grey && CGColorSpaceGetModel(space) != kCGColorSpaceModelRGB) return 0;
  vImage_CGImageFormat format = {
      .bitsPerComponent = 8,
      .bitsPerPixel = grey ? 16 : 32,
      .colorSpace = space,
      .bitmapInfo = (CGBitmapInfo)kCGImageAlphaLast,
      .renderingIntent = kCGRenderingIntentDefault,
  };
  vImage_Buffer buffer = {into, height, width, width * (grey ? 2 : 4)};
  if (vImageBuffer_InitWithCGImage(&buffer, &format, NULL, image, kvImageNoAllocate) != kvImageNoError) return 0;
  if (grey) {
    // From the end, as it grows in place.
    for (size_t i = width * height; i-- > 0;) {
      uint8_t v = into[i * 2], a = into[i * 2 + 1];
      into[i * 4] = into[i * 4 + 1] = into[i * 4 + 2] = v;
      into[i * 4 + 3] = a;
    }
  }
  return 1;
}

int32_t vmedia_pixels(vmedia_image *i, uint8_t *into) {
  CGImageRef image = image_of(i);
  size_t width = CGImageGetWidth(image), height = CGImageGetHeight(image);
  if (as_they_are(image, into, width, height)) return 1;
  // Ink (CMYK) and what else there may be: as sRGB.
  CGColorSpaceRef space = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
  memset(into, 0, width * height * 4);
  CGContextRef context =
      CGBitmapContextCreate(into, width, height, 8, width * 4, space, (CGBitmapInfo)kCGImageAlphaPremultipliedLast);
  CGColorSpaceRelease(space);
  if (!context) return 0;
  CGContextSetBlendMode(context, kCGBlendModeCopy);
  CGContextDrawImage(context, CGRectMake(0, 0, width, height), image);
  CGContextRelease(context);
  vImage_Buffer buffer = {into, height, width, width * 4};
  return vImageUnpremultiplyData_RGBA8888(&buffer, &buffer, kvImageNoFlags) == kvImageNoError;
}

void vmedia_close(vmedia_image *i) { CGImageRelease(image_of(i)); }
