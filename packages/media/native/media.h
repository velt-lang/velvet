// The media layer's C API: image files as pixels. Each OS implements it with its own decoder (native/mac:
// ImageIO). Any thread may use it; one image is used by one at a time.
#ifndef VMEDIA_H
#define VMEDIA_H

#include <stdint.h>

typedef struct vmedia_image vmedia_image;

// Why there is no image.
enum {
  VMEDIA_FINE = 0,
  VMEDIA_BROKEN = 1,     // it doesn't decode, or ends too early
  VMEDIA_TOO_LARGE = 2,  // more than `VMEDIA_SIDE` pixels along a side
};

enum { VMEDIA_SIDE = 16384 };

typedef struct vmedia_info {
  int32_t width;
  int32_t height;
  int32_t state;
} vmedia_info;

// Decodes a whole PNG or JPEG; NULL, and why in `info`, when it can't. The bytes are the caller's again after.
vmedia_image *vmedia_open(const uint8_t *bytes, uint64_t length, vmedia_info *info);
// Its pixels into `into`, which has room for `width * height * 4`: RGBA with the numbers of the file, no colour
// profile applied and the alpha not multiplied in. 1 when it could.
int32_t vmedia_pixels(vmedia_image *image, uint8_t *into);
void vmedia_close(vmedia_image *image);

// For an OS's part (common.c): the state of an image that says it is so large.
int32_t vmedia_size(int64_t width, int64_t height);

#endif
